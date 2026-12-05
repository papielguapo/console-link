#include "FLResamplingEngine.h"
#include <cmath>
#include <cstring>
#if defined(_MSC_VER)
 #pragma float_control(precise, on)
#endif
namespace FLEngineConstants
{
    inline float bitCastFloat (uint32_t bits) noexcept
    {
        float f = 0.0f;
        std::memcpy (&f, &bits, sizeof (float));
        return f;
    }

    inline double bitCastDouble (uint64_t bits) noexcept
    {
        double d = 0.0;
        std::memcpy (&d, &bits, sizeof (double));
        return d;
    }

    // Exact double constants from FLEngine_x64.dll @ VA 0x013E9F00..0x013E9F58 & VA 0x0067CB10
    static const double kPi          = bitCastDouble (0x400921FB54442D18ULL); // 3.1415926535897931
    static const double kHalfPi      = bitCastDouble (0x3FF921FB54442D18ULL); // 1.5707963267948966
    static const double kMinSincFrac = bitCastDouble (0x3ABEF2D0F5DA7DD9ULL); // 1.0e-25 (ippsThreshold_LT_64f_I)

    // Exact halfTaps lookup table from FLEngine_x64.dll @ VA 0x013EB80C ([0x015E20C0])
    static constexpr int kHalfTapsTable[9] = { 1, 3, 8, 12, 16, 32, 64, 128, 256 };

    // Exact 18 IEEE-754 float constants for 6-point Hermite from FLEngine_x64.dll @ VA 0x013E9EB4..0x013E9EF8
    static const float kHermite_13E9EB4 = bitCastFloat (0xbd2aaaabU); // -1/24
    static const float kHermite_13E9EB8 = bitCastFloat (0x3e555555U); // +5/24
    static const float kHermite_13E9EBC = bitCastFloat (0xbed55555U); // -5/12

    static const float kHermite_13E9EC0 = bitCastFloat (0x3caaaaabU); // +1/48
    static const float kHermite_13E9EC4 = bitCastFloat (0xbd800000U); // -1/16
    static const float kHermite_13E9EC8 = bitCastFloat (0x3d2aaaabU); // +1/24

    static const float kHermite_13E9ECC = bitCastFloat (0x3dd55555U); // +5/48
    static const float kHermite_13E9ED0 = bitCastFloat (0xbf300000U); // -11/16
    static const float kHermite_13E9ED4 = bitCastFloat (0x3fc55555U); // +37/24

    static const float kHermite_13E9ED8 = bitCastFloat (0xbd555555U); // -5/96
    static const float kHermite_13E9EDC = bitCastFloat (0x3ed00000U); // +13/32
    static const float kHermite_13E9EE0 = bitCastFloat (0xbeb55555U); // -17/48

    static const float kHermite_13E9EE4 = bitCastFloat (0xbcc00000U); // -3/128
    static const float kHermite_13E9EE8 = bitCastFloat (0x3e22aaabU); // +61/384
    static const float kHermite_13E9EEC = bitCastFloat (0xbfae0000U); // -87/64

    static const float kHermite_13E9EF0 = bitCastFloat (0x3c400000U); // +3/256
    static const float kHermite_13E9EF4 = bitCastFloat (0xbdc80000U); // -25/256
    static const float kHermite_13E9EF8 = bitCastFloat (0x3f160000U); // +75/128

    // Exact Sinc SSE constants from FLEngine_x64.dll @ VA 0x0067C9EC..0x0067CA50
    static const float kMinusTwoPiF = bitCastFloat (0xC0C90FDBU); // -6.2831855f
    static const float kPlusTwoPiF  = bitCastFloat (0x40C90FDBU); // +6.2831855f
    static const float kWinC0       = bitCastFloat (0x3EB851ECU); //  0.36f
    static const float kWinC2       = bitCastFloat (0x3F23D70AU); //  0.64f
    static const float kHalfF       = bitCastFloat (0x3F000000U); //  0.50f
}

float FLResamplingEngine::evaluateLinear2 (const RationalResamplerState& state,
                                                          int64_t baseIndex,
                                                          double frac) const noexcept
{
    // Exact 1:1 with FLEngine_x64.dll @ VA 0x0067A964:
    // cvtss2sd xmm1, [rax]; movsd xmm2, 1.0; subsd xmm2, xmm0; mulsd xmm1, xmm2;
    // cvtss2sd xmm2, [rax+4]; mulsd xmm2, xmm0; addsd xmm1, xmm2; cvtsd2ss xmm0, xmm1
    const double y0 = static_cast<double> (state.readAt (baseIndex));
    const double y1 = static_cast<double> (state.readAt (baseIndex + 1));
    return static_cast<float> (y0 * (1.0 - frac) + y1 * frac);
}

float FLResamplingEngine::evaluateHermite6 (const RationalResamplerState& state,
                                                           int64_t baseIndex,
                                                           double frac) const noexcept
{
    // Exact 1:1 with FLEngine_x64.dll @ VA 0x0067B220 + constants @ VA 0x013E9EB4..0x013E9EF8:
    // Centered fractional offset: xmm0 = frac - 0.5 (VA 0x0067B478 = 0x3FE0000000000000)
    const double xmm0 = frac - 0.5;

    const float ym2 = state.readAt (baseIndex - 2); // [rax+00h]
    const float ym1 = state.readAt (baseIndex - 1); // [rax+04h]
    const float y0  = state.readAt (baseIndex);     // [rax+08h]
    const float y1  = state.readAt (baseIndex + 1); // [rax+0Ch]
    const float y2  = state.readAt (baseIndex + 2); // [rax+10h]
    const float y3  = state.readAt (baseIndex + 3); // [rax+14h]

    // Symmetric / anti-symmetric pairs around t = 0.5 (VA 0x0067B280..0x0067B2B5)
    const float xmm1 = ym2 + y3;
    const float xmm2 = ym2 - y3;
    const float xmm3 = ym1 + y2;
    const float xmm4 = ym1 - y2;
    const float xmm5 = y0  + y1;
    const float xmm6 = y0  - y1;

    using namespace FLEngineConstants;

    // Degree 5 -> 4 (VA 0x0067B2BA..0x0067B2F5)
    float xmm7 = (kHermite_13E9EB4 * xmm2 + kHermite_13E9EB8 * xmm4) + kHermite_13E9EBC * xmm6;
    xmm7 = static_cast<float> (static_cast<double> (xmm7) * xmm0);

    // Degree 4 -> 3 (VA 0x0067B2FA..0x0067B33C)
    float xmm8 = ((kHermite_13E9EC0 * xmm1 + kHermite_13E9EC4 * xmm3) + kHermite_13E9EC8 * xmm5) + xmm7;
    xmm7 = static_cast<float> (static_cast<double> (xmm8) * xmm0);

    // Degree 3 -> 2 (VA 0x0067B341..0x0067B383)
    xmm8 = ((kHermite_13E9ECC * xmm2 + kHermite_13E9ED0 * xmm4) + kHermite_13E9ED4 * xmm6) + xmm7;
    xmm7 = static_cast<float> (static_cast<double> (xmm8) * xmm0);

    // Degree 2 -> 1 (VA 0x0067B388..0x0067B3CA)
    xmm8 = ((kHermite_13E9ED8 * xmm1 + kHermite_13E9EDC * xmm3) + kHermite_13E9EE0 * xmm5) + xmm7;
    xmm7 = static_cast<float> (static_cast<double> (xmm8) * xmm0);

    // Degree 1 -> 0 (VA 0x0067B3CF..0x0067B40D)
    xmm8 = ((kHermite_13E9EE4 * xmm2 + kHermite_13E9EE8 * xmm4) + kHermite_13E9EEC * xmm6) + xmm7;
    const float tail = static_cast<float> (static_cast<double> (xmm8) * xmm0);

    // Degree 0 constant term (VA 0x0067B412..0x0067B442)
    return ((kHermite_13E9EF0 * xmm1 + kHermite_13E9EF4 * xmm3) + kHermite_13E9EF8 * xmm5) + tail;
}

float FLResamplingEngine::evaluateFLSincSSE (const RationalResamplerState& state,
                                                            int64_t baseIndex,
                                                            double frac,
                                                            const FLSincKernelConfig& cfg) const noexcept
{
    using namespace FLEngineConstants;

    // 1. ippsThreshold_LT_64f_I clamp @ VA 0x0067CA78 (0x3ABEF2D0F5DA7DD9 = 1.0e-25)
    if (frac < kMinSincFrac)
        frac = kMinSincFrac;

    // 2. Angle preparation @ VA 0x0067C53E..0x0067C5CE + ippsSin_64f_A50 @ VA 0x0067CAC4
    const double a0 = kHalfPi - frac * cfg.deltaW;
    const double a1 = a0 - cfg.deltaW;
    const double a2 = frac * cfg.deltaS;
    const double a3 = a2 + cfg.deltaS;

    const double r0 = std::sin (a0);
    const double r1 = std::sin (a1);
    const double r2 = std::sin (a2);
    const double r3 = std::sin (a3);

    // 3. Two-step Chebyshev recurrence seed @ VA 0x0067C804..0x0067C89E
    const double w_p1_d = cfg.twoCosDeltaW * r0 - r1;
    const double w_p2_d = cfg.twoCosDeltaW * w_p1_d - r0;
    const double s_p1_d = cfg.twoCosDeltaS * r2 - r3;
    const double s_p2_d = cfg.twoCosDeltaS * s_p1_d - r2;

    // [rbx+00h..0Ch] = xmm5, [rbx+10h..1Ch] = xmm6
    __m128 xmm5 = _mm_set_ps (static_cast<float> (r1),
                              static_cast<float> (w_p2_d),
                              static_cast<float> (r3),
                              static_cast<float> (s_p2_d));

    __m128 xmm6 = _mm_set_ps (static_cast<float> (r0),
                              static_cast<float> (w_p1_d),
                              static_cast<float> (r2),
                              static_cast<float> (s_p1_d));

    // [rbx+20h..2Ch] = xmm8 = [2*cos(deltaS), 2*cos(deltaS), 2*cos(deltaW), 2*cos(deltaW)]
    const float twoCosSF = static_cast<float> (cfg.twoCosDeltaS);
    const float twoCosWF = static_cast<float> (cfg.twoCosDeltaW);
    const __m128 xmm8 = _mm_set_ps (twoCosWF, twoCosWF, twoCosSF, twoCosSF);

    // [rbx+30h..3Ch] = xmm4 = [frac*PI - PI, frac*PI, frac*PI - 2*PI, frac*PI + PI] @ VA 0x0067C8A2..0x0067C8ED
    const double fp = frac * kPi;
    __m128 xmm4 = _mm_set_ps (static_cast<float> (fp + kPi),
                              static_cast<float> (fp - 2.0 * kPi),
                              static_cast<float> (fp),
                              static_cast<float> (fp - kPi));

    // Constant SSE registers @ VA 0x0067C9EC..0x0067CA50
    const __m128 xmm9  = _mm_set_ps (0.0f, 0.0f, kWinC0, kWinC0);
    const __m128 xmm10 = _mm_set_ps (1.0f, 1.0f, kWinC2, kWinC2);
    const __m128 xmm11 = _mm_set_ps (kPlusTwoPiF, kMinusTwoPiF, kPlusTwoPiF, kMinusTwoPiF);
    __m128 xmm3 = _mm_setzero_ps();

    // 4. Inner SSE loop @ VA 0x0067C6C0..0x0067C780 (processes 4 taps per iteration: 2 right, 2 left)
    const int numLoops = cfg.halfTaps >> 1;
    for (int k = 0; k < numLoops; ++k)
    {
        __m128 xmm7 = _mm_rcp_ps (xmm4);
        __m128 xmm1 = _mm_mul_ps (xmm4, xmm7);
        xmm1 = _mm_mul_ps (xmm1, xmm7);
        __m128 xmm0 = xmm6;
        xmm6 = xmm5;
        xmm5 = _mm_sub_ps (_mm_mul_ps (xmm5, xmm8), xmm0);
        xmm7 = _mm_sub_ps (_mm_add_ps (xmm7, xmm7), xmm1);

        __m128 xmm13 = _mm_movehl_ps (xmm0, xmm0);
        __m128 xmm12 = _mm_add_ps (_mm_add_ps (_mm_mul_ps (_mm_mul_ps (xmm10, xmm13), xmm13), xmm13), xmm9);
        xmm4 = _mm_add_ps (xmm4, xmm11);
        xmm0 = _mm_mul_ps (_mm_mul_ps (xmm0, xmm7), xmm12);
        xmm7 = _mm_movehl_ps (xmm7, xmm7);

        const int64_t twoK = static_cast<int64_t> (k * 2);
        const float sPos1 = state.readAt (baseIndex + twoK + 1);
        const float sPos2 = state.readAt (baseIndex + twoK + 2);
        const float sNeg1 = state.readAt (baseIndex - twoK - 1);
        const float sNeg0 = state.readAt (baseIndex - twoK);

        xmm1 = _mm_set_ps (sNeg0, sNeg0, sPos1, sPos1);
        const __m128 xmm14 = _mm_set_ps (sNeg1, sNeg1, sPos2, sPos2);

        xmm0 = _mm_shuffle_ps (xmm0, xmm0, 0x50);
        xmm3 = _mm_add_ps (xmm3, _mm_mul_ps (xmm0, xmm1));

        xmm0 = xmm6;
        xmm13 = _mm_movehl_ps (xmm6, xmm6);
        xmm12 = _mm_add_ps (_mm_add_ps (_mm_mul_ps (_mm_mul_ps (xmm10, xmm13), xmm13), xmm13), xmm9);
        xmm6 = xmm5;
        xmm5 = _mm_sub_ps (_mm_mul_ps (xmm5, xmm8), xmm0);
        xmm0 = _mm_mul_ps (_mm_mul_ps (xmm0, xmm7), xmm12);
        xmm0 = _mm_shuffle_ps (xmm0, xmm0, 0x50);
        xmm3 = _mm_add_ps (xmm3, _mm_mul_ps (xmm0, xmm14));
    }

    // Horizontal reduction + * 0.5f @ VA 0x0067C774..0x0067C780
    __m128 xmm0 = _mm_add_ps (_mm_movehl_ps (xmm3, xmm3), xmm3);
    return _mm_cvtss_f32 (xmm0) * kHalfF;
}

float FLResamplingEngine::evaluateSample (const RationalResamplerState& state,
                                                         int64_t baseIndex,
                                                         double frac,
                                                         QualityMode mode,
                                                         bool isDownStage) const noexcept
{
    switch (mode)
    {
        case Linear2Point:
            return evaluateLinear2 (state, baseIndex, frac);

        case Hermite6Point:
            return evaluateHermite6 (state, baseIndex, frac);

        case Sinc16Point:
        case Sinc24Point:
        case Sinc32Point:
        case Sinc64Point:
        case Sinc128Point:
        case Sinc256Point:
        case Sinc512Point:
        default:
        {
            const auto& cfg = isDownStage
                ? downSincConfigs[static_cast<size_t> (mode)]
                : upSincConfigs[static_cast<size_t> (mode)];
            return evaluateFLSincSSE (state, baseIndex, frac, cfg);
        }
    }
}

FLResamplingEngine::FLResamplingEngine() noexcept
{
    constexpr int halfTaps[] { 1, 3, 8, 12, 16, 32, 64, 128, 256 };
    for (size_t i = 0; i < downSincConfigs.size(); ++i)
    {
        auto& down = downSincConfigs[i]; auto& up = upSincConfigs[i];
        down.halfTaps = up.halfTaps = halfTaps[i];
        down.deltaW = up.deltaW = FLEngineConstants::kPi / halfTaps[i];
        down.deltaS = FLEngineConstants::kPi / (8.0 / 7.0); up.deltaS = FLEngineConstants::kPi;
        down.twoCosDeltaS = 2 * std::cos(down.deltaS); up.twoCosDeltaS = -2;
        down.twoCosDeltaW = up.twoCosDeltaW = 2 * std::cos(down.deltaW);
    }
    reset();
}
void FLResamplingEngine::reset() noexcept
{
    for (auto& ch : channels) { ch.downStage.reset(257); ch.upStage.reset(259); }
}
float FLResamplingEngine::process(int channel, float input, int quality) noexcept
{
    auto& pipe = channels[static_cast<size_t>(channel)];
    const auto mode = static_cast<QualityMode>(quality);
    pipe.downStage.pushSample(std::isfinite(input) ? input : 0.0f);
    while ((pipe.downStage.stepIndex * 8) / 7 + 256 < pipe.downStage.totalWritten)
    {
        const int64_t pos = pipe.downStage.stepIndex * 8;
        const float mid = evaluateSample(pipe.downStage, pos / 7, static_cast<double>(pos % 7) * (1.0 / 7.0), mode, true);
        ++pipe.downStage.stepIndex; pipe.upStage.pushSample(std::isfinite(mid) ? mid : 0.0f);
    }
    const int64_t pos = pipe.upStage.stepIndex * 7;
    const float out = evaluateSample(pipe.upStage, pos / 8, static_cast<double>(pos % 8) * (1.0 / 8.0), mode, false);
    ++pipe.upStage.stepIndex;
    return std::isfinite(out) ? out : 0.0f;
}
