#include "PlaybackEngine.h"

#include <algorithm>
#include <cmath>

namespace wave_relay::rt
{
namespace
{
constexpr auto masterGainRampSeconds = 0.02;
constexpr auto maxMasterGain = 2.0f;

int routedChannelCount (int sourceChannels) noexcept
{
    return std::clamp (sourceChannels, 0, PlaybackEngine::maxProgramChannels);
}

float finiteOrSilence (float sample) noexcept
{
    return std::isfinite (sample) ? sample : 0.0f;
}

float clampMasterGain (float linearGain) noexcept
{
    if (! std::isfinite (linearGain))
        return 1.0f;

    return std::clamp (linearGain, 0.0f, maxMasterGain);
}
} // namespace

void PlaybackEngine::prepare (int samplesPerBlockExpected, double sampleRate)
{
    preparedBlockSize = std::max (0, samplesPerBlockExpected);
    preparedSampleRate = sampleRate;

    const auto scratchSamples = std::max (1, preparedBlockSize);
    const auto scratchChannels = std::max (maxProgramChannels, state.sourceChannels);
    sourceScratch.setSize (scratchChannels, scratchSamples, false, false, true);
    sourceScratch.clear();
    masterGain.reset (preparedSampleRate > 0.0 ? preparedSampleRate : 48000.0, masterGainRampSeconds);
    masterGain.setCurrentAndTargetValue (masterGainTarget.load (std::memory_order_relaxed));
    meterHandoff.reset();
}

void PlaybackEngine::release()
{
    stopOutsideCallback();
    preparedSource = nullptr;
    state = {};
    nextReadPosition.store (0, std::memory_order_relaxed);
    sourceLengthSamples.store (0, std::memory_order_relaxed);
    preparedBlockSize = 0;
    preparedSampleRate = 0.0;
    sourceScratch.clear();
    meterHandoff.publishSilence();
}

void PlaybackEngine::releaseAudioDeviceResources() noexcept
{
    preparedBlockSize = 0;
    preparedSampleRate = 0.0;
    sourceScratch.setSize (0, 0);
    meterHandoff.publishSilence();
}

void PlaybackEngine::setPreparedSource (juce::PositionableAudioSource* source,
                                        int sourceChannels,
                                        int activeOutputChannels,
                                        double sourceSampleRate)
{
    preparedSource = source;
    state.sourceChannels = std::max (0, sourceChannels);
    state.routedChannels = requiredOutputChannels();
    state.activeOutputChannels = std::max (0, activeOutputChannels);
    state.sourceLengthSamples = source != nullptr ? std::max<juce::int64> (0, source->getTotalLength()) : 0;
    state.nextReadPosition = source != nullptr ? std::max<juce::int64> (0, source->getNextReadPosition()) : 0;
    state.sourceSampleRate = std::max (0.0, sourceSampleRate);
    state.status = shouldPlay.load (std::memory_order_relaxed)
                       ? OneToOnePlaybackStatus::playing
                       : OneToOnePlaybackStatus::stopped;
    callbackStatus.store (state.status, std::memory_order_relaxed);
    sourceLengthSamples.store (state.sourceLengthSamples, std::memory_order_relaxed);
    nextReadPosition.store (state.nextReadPosition, std::memory_order_relaxed);

    const auto scratchChannels = std::max (maxProgramChannels, state.sourceChannels);
    const auto scratchSamples = std::max (1, preparedBlockSize);
    sourceScratch.setSize (scratchChannels, scratchSamples, false, false, true);
    sourceScratch.clear();
    meterHandoff.publishSilence();
}

void PlaybackEngine::clearPreparedSource() noexcept
{
    stopOutsideCallback();
    preparedSource = nullptr;
    state = {};
    callbackStatus.store (OneToOnePlaybackStatus::stopped, std::memory_order_relaxed);
    nextReadPosition.store (0, std::memory_order_relaxed);
    sourceLengthSamples.store (0, std::memory_order_relaxed);
    meterHandoff.publishSilence();
}

void PlaybackEngine::setOutputModeOutsideCallback (PlaybackOutputMode mode) noexcept
{
    state.outputMode = mode;
    state.routedChannels = requiredOutputChannels();
    state.nextReadPosition = nextReadPosition.load (std::memory_order_relaxed);
    state.sourceLengthSamples = sourceLengthSamples.load (std::memory_order_relaxed);
    meterHandoff.publishSilence();
}

void PlaybackEngine::setActiveOutputChannelsOutsideCallback (int activeOutputChannels) noexcept
{
    state.activeOutputChannels = std::max (0, activeOutputChannels);
}

void PlaybackEngine::setMasterGainOutsideCallback (float linearGain) noexcept
{
    masterGainTarget.store (clampMasterGain (linearGain), std::memory_order_relaxed);
}

bool PlaybackEngine::requestSeekOutsideCallback (juce::int64 targetSample) noexcept
{
    if (preparedSource == nullptr)
        return false;

    const auto sourceLength = sourceLengthSamples.load (std::memory_order_relaxed);
    const auto clampedTarget = sourceLength > 0
                                   ? std::clamp<juce::int64> (targetSample, 0, sourceLength)
                                   : std::max<juce::int64> (0, targetSample);
    preparedSource->setNextReadPosition (clampedTarget);
    state.nextReadPosition = clampedTarget;
    nextReadPosition.store (clampedTarget, std::memory_order_relaxed);
    if (callbackStatus.load (std::memory_order_relaxed) == OneToOnePlaybackStatus::ended
        && clampedTarget < sourceLength)
    {
        callbackStatus.store (OneToOnePlaybackStatus::stopped, std::memory_order_relaxed);
    }
    return true;
}

void PlaybackEngine::startOutsideCallback() noexcept
{
    shouldPlay.store (true, std::memory_order_relaxed);
    state.status = OneToOnePlaybackStatus::playing;
    callbackStatus.store (OneToOnePlaybackStatus::playing, std::memory_order_relaxed);
}

void PlaybackEngine::stopOutsideCallback() noexcept
{
    shouldPlay.store (false, std::memory_order_relaxed);
    state.status = OneToOnePlaybackStatus::stopped;
    callbackStatus.store (OneToOnePlaybackStatus::stopped, std::memory_order_relaxed);
    meterHandoff.publishSilence();
}

void PlaybackEngine::renderOneToOne (float* const* outputChannels,
                                     int numOutputChannels,
                                     int startSample,
                                     int numSamples) noexcept
{
    clearOutputs (outputChannels, numOutputChannels, startSample, numSamples);

    if (outputChannels == nullptr || numOutputChannels <= 0 || startSample < 0 || numSamples <= 0)
    {
        meterHandoff.publishSilence();
        return;
    }

    if (! shouldPlay.load (std::memory_order_relaxed))
    {
        if (callbackStatus.load (std::memory_order_relaxed) != OneToOnePlaybackStatus::ended)
            callbackStatus.store (OneToOnePlaybackStatus::stopped, std::memory_order_relaxed);

        meterHandoff.publishSilence();
        return;
    }

    if (preparedSource == nullptr || state.routedChannels <= 0)
    {
        callbackStatus.store (OneToOnePlaybackStatus::noPreparedSource, std::memory_order_relaxed);
        meterHandoff.publishSilence();
        return;
    }

    if (! outputCapacityIsSufficient (numOutputChannels))
    {
        callbackStatus.store (OneToOnePlaybackStatus::blockedInsufficientOutputs, std::memory_order_relaxed);
        meterHandoff.publishSilence();
        return;
    }

    if (numSamples > sourceScratch.getNumSamples())
    {
        callbackStatus.store (OneToOnePlaybackStatus::blockTooLarge, std::memory_order_relaxed);
        meterHandoff.publishSilence();
        return;
    }

    const auto sourceLength = sourceLengthSamples.load (std::memory_order_relaxed);
    const auto blockStartPosition = nextReadPosition.load (std::memory_order_relaxed);

    if (sourceLength > 0 && blockStartPosition >= sourceLength)
    {
        shouldPlay.store (false, std::memory_order_relaxed);
        callbackStatus.store (OneToOnePlaybackStatus::ended, std::memory_order_relaxed);
        meterHandoff.publishSilence();
        return;
    }

    sourceScratch.clear (0, numSamples);

    juce::AudioSourceChannelInfo sourceInfo (&sourceScratch, 0, numSamples);
    preparedSource->getNextAudioBlock (sourceInfo);

    renderPreparedSourceToOutputs (outputChannels, numOutputChannels, startSample, numSamples);
    applyMasterGainToRenderedOutputs (outputChannels, numOutputChannels, startSample, numSamples);

    const auto blockEndPosition = sourceLength > 0
                                      ? std::min<juce::int64> (sourceLength, blockStartPosition + numSamples)
                                      : blockStartPosition + numSamples;
    nextReadPosition.store (blockEndPosition, std::memory_order_relaxed);

    if (sourceLength > 0 && blockEndPosition >= sourceLength)
    {
        shouldPlay.store (false, std::memory_order_relaxed);
        callbackStatus.store (OneToOnePlaybackStatus::ended, std::memory_order_relaxed);
    }
    else
    {
        callbackStatus.store (OneToOnePlaybackStatus::playing, std::memory_order_relaxed);
    }

    meterHandoff.publishLatest (outputChannels,
                                numOutputChannels,
                                startSample,
                                sourceScratch,
                                state.sourceChannels,
                                numSamples);
}

void PlaybackEngine::clearOutputs (float* const* outputChannels,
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

bool PlaybackEngine::outputCapacityIsSufficient (int numOutputChannels) const noexcept
{
    if (state.outputMode == PlaybackOutputMode::monoDownmix)
        return state.activeOutputChannels >= 1 && numOutputChannels >= 1;

    return oneToOneOutputChannelsToRender (numOutputChannels) > 0;
}

int PlaybackEngine::oneToOneOutputChannelsToRender (int numOutputChannels) const noexcept
{
    return std::min ({ state.routedChannels,
                       std::max (0, state.activeOutputChannels),
                       std::max (0, numOutputChannels) });
}

int PlaybackEngine::requiredOutputChannels() const noexcept
{
    if (state.sourceChannels <= 0)
        return 0;

    if (state.outputMode == PlaybackOutputMode::monoDownmix)
        return 1;

    return routedChannelCount (state.sourceChannels);
}

void PlaybackEngine::renderPreparedSourceToOutputs (float* const* outputChannels,
                                                    int numOutputChannels,
                                                    int startSample,
                                                    int numSamples) noexcept
{
    if (state.outputMode == PlaybackOutputMode::monoDownmix)
    {
        renderMonoDownmixFromScratch (outputChannels, startSample, numSamples);
        return;
    }

    renderOneToOneFromScratch (outputChannels, numOutputChannels, startSample, numSamples);
}

void PlaybackEngine::renderOneToOneFromScratch (float* const* outputChannels,
                                                int numOutputChannels,
                                                int startSample,
                                                int numSamples) noexcept
{
    const auto channelsToRender = oneToOneOutputChannelsToRender (numOutputChannels);

    for (int channel = 0; channel < channelsToRender; ++channel)
    {
        auto* const destination = outputChannels[channel];

        if (destination == nullptr)
            continue;

        const auto* const source = sourceScratch.getReadPointer (channel);

        for (int sample = 0; sample < numSamples; ++sample)
            destination[startSample + sample] = finiteOrSilence (source[sample]);
    }
}

void PlaybackEngine::renderMonoDownmixFromScratch (float* const* outputChannels,
                                                   int startSample,
                                                   int numSamples) noexcept
{
    auto* const monoOutput = outputChannels[0];

    if (monoOutput == nullptr)
        return;

    const auto readableChannels = std::min (state.sourceChannels, sourceScratch.getNumChannels());

    for (int sample = 0; sample < numSamples; ++sample)
    {
        auto monoSample = 0.0f;

        for (int channel = 0; channel < readableChannels; ++channel)
            monoSample += finiteOrSilence (sourceScratch.getSample (channel, sample));

        monoOutput[startSample + sample] = monoSample;
    }
}

void PlaybackEngine::applyMasterGainToRenderedOutputs (float* const* outputChannels,
                                                       int numOutputChannels,
                                                       int startSample,
                                                       int numSamples) noexcept
{
    masterGain.setTargetValue (masterGainTarget.load (std::memory_order_relaxed));
    const auto channelsToGain = state.outputMode == PlaybackOutputMode::monoDownmix
                                    ? std::min ({ state.routedChannels, std::max (0, state.activeOutputChannels), std::max (0, numOutputChannels), 1 })
                                    : oneToOneOutputChannelsToRender (numOutputChannels);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto gain = masterGain.getNextValue();

        if (gain == 1.0f)
            continue;

        for (int channel = 0; channel < channelsToGain; ++channel)
        {
            auto* const output = outputChannels[channel];

            if (output == nullptr)
                continue;

            output[startSample + sample] *= gain;
        }
    }
}
} // namespace wave_relay::rt
