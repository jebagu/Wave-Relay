#include "AudioKernel.h"

namespace wave_relay::rt
{
void AudioKernel::prepare (int samplesPerBlockExpected, double sampleRate) noexcept
{
    preparedBlockSize = samplesPerBlockExpected;
    preparedSampleRate = sampleRate;
    channelWalk.prepare (sampleRate);
}

void AudioKernel::release() noexcept
{
    preparedBlockSize = 0;
    preparedSampleRate = 0.0;
}

void AudioKernel::renderSilence (float* const* outputChannels,
                                 int numOutputChannels,
                                 int startSample,
                                 int numSamples) noexcept
{
    if (outputChannels == nullptr || numOutputChannels <= 0 || startSample < 0 || numSamples <= 0)
        return;

    for (int channel = 0; channel < numOutputChannels; ++channel)
    {
        auto* const samples = outputChannels[channel];

        if (samples == nullptr)
            continue;

        for (int sample = 0; sample < numSamples; ++sample)
            samples[startSample + sample] = 0.0f;
    }
}

void AudioKernel::prepareChannelWalkTestSignal (const ChannelWalkConfig& config) noexcept
{
    channelWalk.prepare (preparedSampleRate, config);
}

void AudioKernel::renderChannelWalkTestSignal (float* const* outputChannels,
                                               int numOutputChannels,
                                               int startSample,
                                               int numSamples) noexcept
{
    channelWalk.renderChannelWalk (outputChannels, numOutputChannels, startSample, numSamples);
}

int AudioKernel::getChannelWalkCurrentChannelIndex() const noexcept
{
    return channelWalk.getCurrentChannelIndex();
}
} // namespace wave_relay::rt
