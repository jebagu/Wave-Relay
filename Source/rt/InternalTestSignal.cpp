#include "InternalTestSignal.h"

#include <cstddef>

namespace wave_relay::rt
{
namespace
{
constexpr double minimumSampleRate = 1.0;
constexpr double phaseWrap = 1.0;
constexpr double squareWaveHalfCycle = 0.5;
} // namespace

void InternalTestSignal::prepare (double sampleRate, const ChannelWalkConfig& config) noexcept
{
    channelCount = clampChannelCount (config.channelCount);
    samplesPerChannel = clampSamplesPerChannel (config.samplesPerChannel);
    amplitude = clampAmplitude (config.amplitude);

    const auto safeSampleRate = sampleRate > minimumSampleRate ? sampleRate : minimumSampleRate;

    for (int channel = 0; channel < maxChannelWalkOutputs; ++channel)
    {
        const auto frequency = config.startFrequencyHz + (config.frequencyStepHz * static_cast<double> (channel));
        phaseIncrement[static_cast<std::size_t> (channel)] = frequency > 0.0 ? frequency / safeSampleRate : 0.0;
    }

    reset();
}

void InternalTestSignal::reset() noexcept
{
    phase.fill (0.0);
    samplesInCurrentChannel = 0;
    currentChannel = 0;
}

void InternalTestSignal::renderChannelWalk (float* const* outputChannels,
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

    for (int sample = 0; sample < numSamples; ++sample)
    {
        if (currentChannel < numOutputChannels && outputChannels[currentChannel] != nullptr)
        {
            auto& activePhase = phase[static_cast<std::size_t> (currentChannel)];
            outputChannels[currentChannel][startSample + sample] = activePhase < squareWaveHalfCycle ? amplitude : -amplitude;

            activePhase += phaseIncrement[static_cast<std::size_t> (currentChannel)];

            while (activePhase >= phaseWrap)
                activePhase -= phaseWrap;
        }

        ++samplesInCurrentChannel;

        if (samplesInCurrentChannel >= samplesPerChannel)
        {
            samplesInCurrentChannel = 0;
            currentChannel = (currentChannel + 1) % channelCount;
        }
    }
}

int InternalTestSignal::getCurrentChannelIndex() const noexcept
{
    return currentChannel;
}

int InternalTestSignal::clampChannelCount (int requested) noexcept
{
    if (requested <= 0)
        return 1;

    return requested > maxChannelWalkOutputs ? maxChannelWalkOutputs : requested;
}

int InternalTestSignal::clampSamplesPerChannel (int requested) noexcept
{
    return requested > 0 ? requested : 1;
}

float InternalTestSignal::clampAmplitude (float requested) noexcept
{
    if (requested < 0.0f)
        return 0.0f;

    return requested > 1.0f ? 1.0f : requested;
}
} // namespace wave_relay::rt
