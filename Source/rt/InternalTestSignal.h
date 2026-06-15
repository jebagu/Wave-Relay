#pragma once

#include <array>

namespace wave_relay::rt
{
constexpr int maxChannelWalkOutputs = 32;

struct ChannelWalkConfig final
{
    int channelCount = maxChannelWalkOutputs;
    int samplesPerChannel = 4800;
    float amplitude = 0.125f;
    double startFrequencyHz = 220.0;
    double frequencyStepHz = 11.0;
};

class InternalTestSignal final
{
public:
    void prepare (double sampleRate, const ChannelWalkConfig& config = {}) noexcept;
    void reset() noexcept;

    void renderChannelWalk (float* const* outputChannels,
                            int numOutputChannels,
                            int startSample,
                            int numSamples) noexcept;

    int getChannelCount() const noexcept { return channelCount; }
    int getSamplesPerChannel() const noexcept { return samplesPerChannel; }
    int getCurrentChannelIndex() const noexcept;

private:
    static int clampChannelCount (int requested) noexcept;
    static int clampSamplesPerChannel (int requested) noexcept;
    static float clampAmplitude (float requested) noexcept;

    std::array<double, maxChannelWalkOutputs> phase {};
    std::array<double, maxChannelWalkOutputs> phaseIncrement {};
    int channelCount = maxChannelWalkOutputs;
    int samplesPerChannel = 4800;
    int samplesInCurrentChannel = 0;
    int currentChannel = 0;
    float amplitude = 0.125f;
};
} // namespace wave_relay::rt
