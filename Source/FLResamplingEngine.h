#pragma once
#include <array>
#include <cstdint>
#include <immintrin.h>
// DSP kernels adapted from papielguapo's FLResamplingQuality project.
// This is an optional rational 8->7->8 stage, not oversampling of Console Link.
class FLResamplingEngine
{
public:
    enum QualityMode { Linear2Point, Hermite6Point, Sinc16Point, Sinc24Point, Sinc32Point,
                       Sinc64Point, Sinc128Point, Sinc256Point, Sinc512Point, NumQualityModes };
    static constexpr int latency = 553;
    FLResamplingEngine() noexcept;
    void reset() noexcept;
    float process(int channel, float input, int quality) noexcept;
private:
    static constexpr int ringSize = 4096, mask = ringSize - 1;
    struct FLSincKernelConfig { int halfTaps = 256; double deltaW = 0, deltaS = 0, twoCosDeltaS = -2, twoCosDeltaW = 0; };
    struct RationalResamplerState
    {
        std::array<float, ringSize> history {};
        int writePos = 0;
        int64_t stepIndex = 0, totalWritten = 0;
        void reset(int lead) noexcept { history.fill(0); writePos = lead & mask; stepIndex = 0; totalWritten = lead; }
        void pushSample(float x) noexcept { history[static_cast<size_t>(writePos)] = x; writePos = (writePos + 1) & mask; ++totalWritten; }
        float readAt(int64_t index) const noexcept { return history[static_cast<size_t>(index & mask)]; }
    };
    struct Pipeline { RationalResamplerState downStage, upStage; };
    float evaluateSample(const RationalResamplerState&, int64_t, double, QualityMode, bool) const noexcept;
    float evaluateLinear2(const RationalResamplerState&, int64_t, double) const noexcept;
    float evaluateHermite6(const RationalResamplerState&, int64_t, double) const noexcept;
    float evaluateFLSincSSE(const RationalResamplerState&, int64_t, double, const FLSincKernelConfig&) const noexcept;
    std::array<FLSincKernelConfig, NumQualityModes> downSincConfigs, upSincConfigs;
    std::array<Pipeline, 2> channels;
};
