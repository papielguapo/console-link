#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "OcelotLUT.h"
#include <cmath>

// Native 1x core adapted from the user's FL-Heat-Nueva-Version/Source/HeatDSP.h.
// No oversamplers, dynamic buffers, latency, or per-channel parameter copies.
namespace flheat {
struct OcelotCoefPacket
{
    int   tableOffset  = 0;          // +0x00: 0 (Negative Drive Bank 0) or 16384 (Positive Drive Bank 1)
    float preCoef1     = 0.625f;     // +0x04: High-frequency harmonic excitation feed
    float preDiffCoef  = 0.7011719f; // +0x08: Differentiator feedback coefficient (1 - c08)
    float preScaleCoef = 1.453125f;  // +0x0C: Differentiator input scale
    float normScale    = 0.0f;       // +0x10: Sample-rate shift normalization
    float postMix1     = 0.0f;       // +0x14: Post-filter feedback coefficient
    float driveDepth   = 0.0f;       // +0x18: Nonlinear harmonic injection depth
    float dryMakeUp    = 1.0f;       // +0x1C: Output level makeup scalar
    float postB0       = 0.0f;       // +0x20: Tone post-filter b0
    float postA1       = 1.0f;       // +0x24: Tone post-filter a1 (1 - c24)
    float postG        = 0.0f;       // +0x28: Tone shelf recombination gain
    int   bypassFlag   = 0;          // +0x2C: 1 if bypassed or Drive == 0
};

class NativeHeat final
{
public:
    void prepare(double rate) noexcept
    {
        sr = rate;
        drive.reset(sr, 0.020); tone.reset(sr, 0.020); mix.reset(sr, 0.005);
        drive.setCurrentAndTargetValue(0); tone.setCurrentAndTargetValue(0);
        mix.setCurrentAndTargetValue(0);
        autoMix.reset(sr, 0.005); autoMix.setCurrentAndTargetValue(0);
        energyPole = std::exp(-1.0 / (0.400 * sr));
        gainPole = static_cast<float>(std::exp(-1.0 / (0.350 * sr)));
        meanStep = 1.0 - std::exp(-juce::MathConstants<double>::twoPi / sr);
        detectorIn = detectorOut = frameIn = frameOut = 0;
        inputMean[0] = inputMean[1] = outputMean[0] = outputMean[1] = 0;
        frameCount = controlCounter = 0;
        correction = targetCorrection = appliedCorrection = 1;
        for (auto& v : stateZ0) v = 0;
        for (auto& v : stateZ1) v = 0;
    }
    void beginBlock(float d, float t, bool bypassed, bool autoGain = false) noexcept
    {
        inputEnergy = outputEnergy = crossEnergy = inputSum = outputSum = 0; activitySamples = 0;
        drive.setTargetValue(d); tone.setTargetValue(t);
        mix.setTargetValue(bypassed ? 0.0f : 1.0f);
        autoRequested = autoGain;
        // HEAT bypass withdraws the whole compensated branch with mix's single ramp.
        autoMix.setTargetValue(autoGain && std::abs(d) > 0.0001f ? 1.0f : 0.0f);
        coef = computeOcelotCoefficients(drive.getCurrentValue(), tone.getCurrentValue(), sr, false);
    }
    void beginSample() noexcept
    {
        // Consume the preceding complete stereo frame, including across block boundaries.
        // Feed-forward measurement is before compensation; there is no gain feedback loop.
        if (frameCount > 0)
        {
            detectorIn = energyPole * detectorIn + (1 - energyPole) * frameIn / frameCount;
            detectorOut = energyPole * detectorOut + (1 - energyPole) * frameOut / frameCount;
            if (++controlCounter == 64)
            {
                controlCounter = 0;
                // Freeze in silence (-70 dBFS RMS); never amplify a vanishing denominator.
                if (detectorIn > 1.0e-7 && detectorOut > 1.0e-12)
                    targetCorrection = static_cast<float>(std::sqrt(juce::jlimit(
                        0.063095734448, 15.8489319246, detectorIn / detectorOut))); // +/-12 dB
            }
        }
        frameIn = frameOut = 0; frameCount = 0;
        correction = targetCorrection + gainPole * (correction - targetCorrection);
        appliedCorrection = 1 + autoMix.getNextValue() * (correction - 1);
        if (drive.isSmoothing() || tone.isSmoothing())
            coef = computeOcelotCoefficients(drive.getNextValue(), tone.getNextValue(), sr, false);
        wet = mix.getNextValue();
    }
    float tick(int channel, float input) noexcept
    {
        if (!std::isfinite(input)) return 0;
        if (wet == 0) return input;
        if (coef.bypassFlag != 0) return input + wet * (appliedCorrection - 1) * input;
        const float output = processOcelotSample(channel, input, coef);
        if (!std::isfinite(output)) { stateZ0[channel] = stateZ1[channel] = 0; return input; }
        if (autoRequested)
        {
            inputMean[channel] += meanStep * (input - inputMean[channel]);
            outputMean[channel] += meanStep * (output - outputMean[channel]);
            const double x = input - inputMean[channel], y = output - outputMean[channel];
            frameIn += x * x; frameOut += y * y; ++frameCount;
        }
        inputEnergy += static_cast<double>(input) * input;
        const float result = input + wet * (output - input);
        outputEnergy += static_cast<double>(result) * result;
        crossEnergy += static_cast<double>(input) * result;
        inputSum += input; outputSum += result; ++activitySamples;
        return input + wet * (output * appliedCorrection - input);
    }
    float autoGainDb() const noexcept
    {
        return juce::Decibels::gainToDecibels(1 + wet * (appliedCorrection - 1));
    }
    float activity() const noexcept
    {
        if (activitySamples == 0) return 0;
        const double count = static_cast<double>(activitySamples);
        const double in = juce::jmax(0.0, inputEnergy - inputSum * inputSum / count);
        const double out = juce::jmax(0.0, outputEnergy - outputSum * outputSum / count);
        const double cross = crossEnergy - inputSum * outputSum / count;
        if (in < count * 1.0e-9) return 0; // Gate input below -90 dBFS RMS.
        // Remove the best-fit clean gain and DC before measuring residual.
        // Tone/phase changes can contribute too: this is activity, never THD.
        const double residual = juce::jmax(0.0, out - cross * cross / in);
        if (residual <= in * 1.0e-12) return 0;
        const float residualDb = static_cast<float>(10 * std::log10(residual / in));
        const float gate = juce::jlimit(0.0f, 1.0f, static_cast<float>((10 * std::log10(in / count) + 90) / 30));
        return gate * juce::jlimit(0.0f, 1.0f, (residualDb + 72) / 72);
    }
    static inline OcelotCoefPacket computeOcelotCoefficients (float driveUI,
                                                              float toneUI,
                                                              double effectiveSampleRate,
                                                              bool bypassed) noexcept
    {
        OcelotCoefPacket c;

        // Map UI Drive [-10..+10] to Pro Tools internal Ocelot range [-1.0..+1.0]
        double xmm9 = static_cast<double> (driveUI) * 0.1;

        // Map UI Tone [-10..+10] to Pro Tools internal Ocelot Tone [0.0..6.0] (center = 3.0)
        double xmm8 = (static_cast<double> (toneUI) + 10.0) * 0.3;

        // Note: In 0x5000033E6..0x500003460, Pro Tools clamps the internal Ocelot sample-rate ratio
        // to [48000, 96000, 192000] (0xBB80, 0x17700, 0x2EE00) so the differentiator corner frequency
        // remains stable even at high oversampled rates!
        const double clampedRate = juce::jlimit (44100.0, 192000.0, effectiveSampleRate);
        double xmm10 = 44100.0 / clampedRate;

        // Exact Tone piecewise scaling from 0x500003462..0x500003517
        if (xmm8 >= 1.5 && xmm8 < 2.5)
            xmm8 *= 1.06;
        else if (xmm8 >= 2.5 && xmm8 < 3.5)
            xmm8 *= 1.12;
        else if (xmm8 >= 3.5 && xmm8 < 4.5)
            xmm8 *= 1.06;

        float sp128 = 0.0f;
        float sp20  = 0.0f;
        float sp130 = 0.0f;
        float sp24  = 0.0f;
        float sp138 = 0.0f;
        float xmm11 = 0.0f;
        float xmm13 = 0.0f;
        float xmm14 = 0.0f;

        if (xmm9 > 1.0e-5)
        {
            // Positive Drive branch (0x500003499: Triode / Tape Asymmetric Bank 1)
            c.tableOffset = 0x4000; // 16384
            sp128 = 0.099609375f;   // [0x50003B3C8]
            sp20  = 0.359375f;      // [0x50003B3E0]
            xmm11 = 0.625f;         // [0x50003B3E8]
            xmm13 = 0.35058594f;    // [0x50003B3DC]
            xmm14 = 0.453125f;      // [0x50003B3E4]
            sp130 = 0.734375f;      // [0x50003B3EC]
            sp24  = 0.9375f;        // [0x50003B3F0]
            sp138 = 0.9921875f;     // [0x50003B3F4]
        }
        else if (xmm9 < -1.0e-5)
        {
            // Negative Drive branch (0x50000352B: Solid-State / Console Symmetric Bank 0)
            c.tableOffset = 0;
            xmm9  = -xmm9;          // abs(drive) in (0, 1]
            sp128 = 0.10546875f;    // [0x50003B3CC]
            xmm11 = 1.0f;           // [0x50003B3F8]
            xmm13 = 0.31152344f;    // [0x50003B3D8]
            xmm14 = 0.171875f;      // [0x50003B3D0]
            sp130 = 0.9921875f;     // [0x50003B3F4]
            sp24  = -0.25f;         // [0x50003B470]
            sp138 = 0.9375f;        // [0x50003B3F0]
            sp20  = 0.2421875f;     // [0x50003B3D4]
        }
        else
        {
            xmm9  = 0.0;
            xmm11 = 0.0f;
        }

        c.bypassFlag = (bypassed || xmm9 == 0.0) ? 1 : 0;
        if (c.bypassFlag != 0)
        {
            xmm9  = 0.0;
            xmm11 = 0.0f;
        }

        // 0x500003600..0x5000037A6: Exact polynomial & sqrt Ocelot parameter synthesis
        xmm8 = xmm8 * 0.125 + 0.25;
        const double xmm7 = 0.5;
        double xmm6 = (xmm9 * xmm9 + xmm9) * xmm7; // 0.5 * (d^2 + d)

        c.normScale = 1.0f / static_cast<float> (2 << 13);

        const double sqrtDrive = std::sqrt (xmm9);
        const double xmm2_d    = static_cast<double> (sp138) * xmm6;

        // c.driveDepth (+0x18): (sqrt(d) + (d - xmm6)*2.0) * sp128
        const double depthD = (sqrtDrive + (xmm9 - xmm6) * 2.0) * static_cast<double> (sp128);
        c.driveDepth = static_cast<float> (depthD);

        // c.postG (+0x28): sp130 * xmm6
        c.postG = static_cast<float> (static_cast<double> (sp130) * xmm6);

        // c.postB0 (+0x20): sp138 * xmm6
        c.postB0 = static_cast<float> (xmm2_d);

        // c.postA1 (+0x24): 1.0 - (((xmm6 + d)*0.6 + d) * 0.5 * sp20)
        const double a1Term = (((xmm6 + xmm9) * 0.6 + xmm9) * xmm7) * static_cast<double> (sp20);
        c.postA1 = 1.0f - static_cast<float> (a1Term);

        // c.postMix1 (+0x14): sp24
        c.postMix1 = sp24;

        // c.dryMakeUp (+0x1C): 1.0 + (d * 0.5 + 0.5) * 0.9375
        c.dryMakeUp = static_cast<float> ((xmm9 * xmm7 + xmm7) * 0.9375 + 1.0);

        if (xmm9 == 0.0)
        {
            c.tableOffset  = 0x4000;
            c.preCoef1     = 0.625f;
            c.preDiffCoef  = 0.7011719f;
            c.preScaleCoef = 1.453125f;
        }
        else
        {
            // Tone-dependent pre-emphasis filter coefficients (+0x04, +0x08, +0x0C)
            c.preCoef1 = static_cast<float> (static_cast<double> (xmm11) * xmm8);
            const double scaledSr = xmm10 * 2.0 * xmm8;
            c.preDiffCoef  = static_cast<float> (static_cast<double> (xmm13) * scaledSr) * 2.0f;
            c.preScaleCoef = static_cast<float> (static_cast<double> (xmm14) * scaledSr) + 1.0f;
        }

        return c;
    }

    inline float processOcelotSample (int ch, float rawIn, const OcelotCoefPacket& c) noexcept
    {
        if (c.bypassFlag != 0)
            return rawIn;

        const float* tableBase = kOcelotWaveshaperLUT + c.tableOffset;

        // Pre-gain input scaling (0x500001CC9: 1.0 - c.driveDepth)
        const float inGain = 1.0f - c.driveDepth;
        const float x3 = rawIn * inGain;

        // Stage 1: Pre-emphasis differentiator + First LUT lookup (0x500001E51..0x500001EE9)
        // Note: At 0x500001E6C, `mulss xmm2, xmm11` multiplies by `[rcx+1Ch]` (`c.dryMakeUp`)
        float u1 = (x3 * c.preScaleCoef - stateZ0[ch]) * c.dryMakeUp - (-1.0f);
        float idx1 = juce::jlimit (0.0f, 16383.0f, u1 * 8191.5f);

        const int i1 = static_cast<int> (idx1);
        const float frac1 = idx1 - static_cast<float> (i1);
        const float lut1 = (1.0f - frac1) * tableBase[i1] + frac1 * tableBase[juce::jmin(i1 + 1, 16383)];

        const float w1 = lut1 * c.driveDepth;
        const float buf1F30 = w1 * c.preCoef1;

        // Stage 2: Second LUT lookup with harmonic feedback (0x500001ED5..0x500001F4C)
        float u2 = (x3 + w1) - (-1.0f);
        float idx2 = juce::jlimit (0.0f, 16383.0f, u2 * 8191.5f);

        const int i2 = static_cast<int> (idx2);
        const float frac2 = idx2 - static_cast<float> (i2);
        const float buf2F2C = (1.0f - frac2) * tableBase[i2] + frac2 * tableBase[juce::jmin(i2 + 1, 16383)];

        stateZ0[ch] = x3;

        // Stage 3: Post-emphasis 1-pole state filter (0x500001F80..0x5000020C5)
        const float fbCoeff = 1.0f - c.preDiffCoef;
        stateZ1[ch] = stateZ1[ch] * fbCoeff + (buf1F30 + buf2F2C) * c.preDiffCoef;
        const float buf0F2C = buf1F30 * c.postMix1 + stateZ1[ch] * c.postG;

        // Stage 4: Final harmonic recombination & output scaling (0x50000213E..0x500002163)
        // In HEAT.aaxplugin @ 0x500002157..0x50000215B: yOut = (x3 + (buf0F2C - x3 * postG * postB0)) * postA1
        const float postSub = c.postG * c.postB0;
        const float wetHarmonic = buf0F2C - x3 * postSub;
        const float yOut = (x3 + wetHarmonic) * c.postA1;

        return yOut;
    }
private:
    // One detector and correction for both lanes preserves the stereo balance.
    double detectorIn = 0, detectorOut = 0, frameIn = 0, frameOut = 0;
    double inputMean[2] {}, outputMean[2] {}, energyPole = 0, meanStep = 0;
    int frameCount = 0, controlCounter = 0;
    float correction = 1, targetCorrection = 1, appliedCorrection = 1, gainPole = 0;
    bool autoRequested = false;
    juce::SmoothedValue<float> autoMix;
    double inputEnergy = 0, outputEnergy = 0, crossEnergy = 0, inputSum = 0, outputSum = 0;
    int activitySamples = 0;
    double sr = 44100;
    float stateZ0[2] {}, stateZ1[2] {}, wet = 0;
    juce::SmoothedValue<float> drive, tone, mix;
    OcelotCoefPacket coef;
};
}
