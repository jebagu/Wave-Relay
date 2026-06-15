#pragma once

#include "InternalTestSignal.h"

namespace wave_relay::rt
{
class AudioKernel final
{
public:
    void prepare (int samplesPerBlockExpected, double sampleRate) noexcept;
    void release() noexcept;

    void renderSilence (float* const* outputChannels,
                        int numOutputChannels,
                        int startSample,
                        int numSamples) noexcept;

    void prepareChannelWalkTestSignal (const ChannelWalkConfig& config = {}) noexcept;
    void renderChannelWalkTestSignal (float* const* outputChannels,
                                      int numOutputChannels,
                                      int startSample,
                                      int numSamples) noexcept;

    int getPreparedBlockSize() const noexcept { return preparedBlockSize; }
    double getPreparedSampleRate() const noexcept { return preparedSampleRate; }
    int getChannelWalkCurrentChannelIndex() const noexcept;

private:
    int preparedBlockSize = 0;
    double preparedSampleRate = 0.0;
    InternalTestSignal channelWalk;
};
} // namespace wave_relay::rt
