#include "MeterHandoff.h"

#include <algorithm>
#include <cmath>

namespace wave_relay::rt
{
namespace
{
constexpr float clipThreshold = 1.0f;

float finiteMagnitude (float sample, int& nonFiniteSamples) noexcept
{
    if (! std::isfinite (sample))
    {
        ++nonFiniteSamples;
        return 0.0f;
    }

    return std::abs (sample);
}
} // namespace

MeterHandoff::MeterHandoff()
{
    reset();
}

void MeterHandoff::prepare (int maxBlockSize, double sampleRate)
{
    const juce::dsp::ProcessSpec spec {
        sampleRate > 0.0 ? sampleRate : 48000.0,
        static_cast<juce::uint32> (std::max (1, maxBlockSize)),
        static_cast<juce::uint32> (maxSourceMeterChannels)
    };

    sourceRmsFilter.prepare (spec);
    sourceRmsFilter.setLevelCalculationType (juce::dsp::BallisticsFilterLevelCalculationType::RMS);
    sourceRmsFilter.setAttackTime (rmsAttackReleaseMs);
    sourceRmsFilter.setReleaseTime (rmsAttackReleaseMs);

    juce::dsp::ProcessSpec monoSpec { spec.sampleRate, spec.maximumBlockSize, 1 };
    monoRmsFilter.prepare (monoSpec);
    monoRmsFilter.setLevelCalculationType (juce::dsp::BallisticsFilterLevelCalculationType::RMS);
    monoRmsFilter.setAttackTime (rmsAttackReleaseMs);
    monoRmsFilter.setReleaseTime (rmsAttackReleaseMs);

    isPrepared = true;
    reset();
}

void MeterHandoff::reset() noexcept
{
    sourceMeterChannelCount.store (maxSourceMeterChannels, std::memory_order_relaxed);

    for (auto& peak : sourcePeaks)
        peak.store (0.0f, std::memory_order_relaxed);

    for (auto& rms : sourceRms)
        rms.store (0.0f, std::memory_order_relaxed);

    for (auto& clips : sourceClipCounts)
        clips.store (0, std::memory_order_relaxed);

    for (auto& hasSignal : sourceHasSignal)
        hasSignal.store (false, std::memory_order_relaxed);

    monoPeak.store (0.0f, std::memory_order_relaxed);
    monoRms.store (0.0f, std::memory_order_relaxed);
    monoClipCount.store (0, std::memory_order_relaxed);
    monoHasSignal.store (false, std::memory_order_relaxed);
    nonFiniteCount.store (0, std::memory_order_relaxed);
    sequence.store (0, std::memory_order_relaxed);

    if (isPrepared)
    {
        sourceRmsFilter.reset();
        monoRmsFilter.reset();
    }
}

void MeterHandoff::publishSilence() noexcept
{
    sourceMeterChannelCount.store (maxSourceMeterChannels, std::memory_order_relaxed);

    for (auto& peak : sourcePeaks)
        peak.store (0.0f, std::memory_order_relaxed);

    for (auto& rms : sourceRms)
        rms.store (0.0f, std::memory_order_relaxed);

    for (auto& clips : sourceClipCounts)
        clips.store (0, std::memory_order_relaxed);

    for (auto& hasSignal : sourceHasSignal)
        hasSignal.store (false, std::memory_order_relaxed);

    monoPeak.store (0.0f, std::memory_order_relaxed);
    monoRms.store (0.0f, std::memory_order_relaxed);
    monoClipCount.store (0, std::memory_order_relaxed);
    monoHasSignal.store (false, std::memory_order_relaxed);
    nonFiniteCount.store (0, std::memory_order_relaxed);
    if (isPrepared)
    {
        sourceRmsFilter.reset();
        monoRmsFilter.reset();
    }
    sequence.fetch_add (1, std::memory_order_relaxed);
}

void MeterHandoff::publishLatest (const juce::AudioBuffer<float>& sourceBuffer,
                                  int readableSourceChannels,
                                  int numSamples) noexcept
{
    if (numSamples <= 0)
    {
        publishSilence();
        return;
    }

    auto nonFiniteSamples = 0;
    const auto sourceChannels = std::min (std::max (0, readableSourceChannels), sourceBuffer.getNumChannels());
    const auto sourceSamples = std::min (numSamples, sourceBuffer.getNumSamples());
    sourceMeterChannelCount.store (maxSourceMeterChannels, std::memory_order_relaxed);

    for (int channel = 0; channel < maxSourceMeterChannels; ++channel)
    {
        auto peak = 0.0f;
        auto rms = 0.0f;
        auto clips = 0;

        if (channel < sourceChannels)
        {
            const auto* const samples = sourceBuffer.getReadPointer (channel);

            for (int sample = 0; sample < sourceSamples; ++sample)
            {
                const auto magnitude = finiteMagnitude (samples[sample], nonFiniteSamples);
                peak = std::max (peak, magnitude);
                rms = isPrepared ? sourceRmsFilter.processSample (channel, magnitude) : magnitude;

                if (magnitude >= clipThreshold)
                    ++clips;
            }
        }

        sourcePeaks[static_cast<size_t> (channel)].store (peak, std::memory_order_relaxed);
        sourceRms[static_cast<size_t> (channel)].store (rms, std::memory_order_relaxed);
        sourceClipCounts[static_cast<size_t> (channel)].store (clips, std::memory_order_relaxed);
        sourceHasSignal[static_cast<size_t> (channel)].store (rms >= activityGateLinear, std::memory_order_relaxed);
    }

    auto mono = 0.0f;
    auto monoRmsValue = 0.0f;
    auto monoClips = 0;

    for (int sample = 0; sample < sourceSamples; ++sample)
    {
        auto monoSample = 0.0f;

        for (int channel = 0; channel < sourceChannels; ++channel)
        {
            const auto value = sourceBuffer.getSample (channel, sample);

            if (std::isfinite (value))
                monoSample += value;
            else if (channel >= maxSourceMeterChannels)
                ++nonFiniteSamples;
        }

        const auto magnitude = std::abs (monoSample);
        mono = std::max (mono, magnitude);
        monoRmsValue = isPrepared ? monoRmsFilter.processSample (0, magnitude) : magnitude;

        if (magnitude >= clipThreshold)
            ++monoClips;
    }

    monoPeak.store (mono, std::memory_order_relaxed);
    monoRms.store (monoRmsValue, std::memory_order_relaxed);
    monoClipCount.store (monoClips, std::memory_order_relaxed);
    monoHasSignal.store (monoRmsValue >= activityGateLinear, std::memory_order_relaxed);
    nonFiniteCount.store (nonFiniteSamples, std::memory_order_relaxed);
    sequence.fetch_add (1, std::memory_order_relaxed);
}

MeterSnapshot MeterHandoff::readSnapshot() const noexcept
{
    MeterSnapshot snapshot;
    snapshot.sourceMeterChannelCount = sourceMeterChannelCount.load (std::memory_order_relaxed);

    for (int channel = 0; channel < MeterSnapshot::maxSourceMeterChannels; ++channel)
    {
        snapshot.sourcePeaks[static_cast<size_t> (channel)] =
            sourcePeaks[static_cast<size_t> (channel)].load (std::memory_order_relaxed);
        snapshot.sourceRms[static_cast<size_t> (channel)] =
            sourceRms[static_cast<size_t> (channel)].load (std::memory_order_relaxed);
        snapshot.sourceClipCounts[static_cast<size_t> (channel)] =
            sourceClipCounts[static_cast<size_t> (channel)].load (std::memory_order_relaxed);
        snapshot.sourceHasSignal[static_cast<size_t> (channel)] =
            sourceHasSignal[static_cast<size_t> (channel)].load (std::memory_order_relaxed);
    }

    snapshot.monoPeak = monoPeak.load (std::memory_order_relaxed);
    snapshot.monoRms = monoRms.load (std::memory_order_relaxed);
    snapshot.monoClipCount = monoClipCount.load (std::memory_order_relaxed);
    snapshot.monoHasSignal = monoHasSignal.load (std::memory_order_relaxed);
    snapshot.nonFiniteCount = nonFiniteCount.load (std::memory_order_relaxed);
    snapshot.sequence = sequence.load (std::memory_order_relaxed);
    return snapshot;
}
} // namespace wave_relay::rt
