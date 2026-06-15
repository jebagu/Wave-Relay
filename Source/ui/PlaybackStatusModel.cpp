#include "PlaybackStatusModel.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace wave_relay::ui
{
namespace
{
constexpr auto unityTolerance = 0.0001f;
constexpr auto sampleRateTolerance = 0.01;

bool isUnityGain (float gain) noexcept
{
    return std::isfinite (gain) && std::abs (gain - 1.0f) <= unityTolerance;
}

bool sampleRatesMatch (double sourceSampleRate, double deviceSampleRate) noexcept
{
    return sourceSampleRate > 0.0
           && deviceSampleRate > 0.0
           && std::abs (sourceSampleRate - deviceSampleRate) <= sampleRateTolerance;
}

std::string formatClock (juce::int64 samples, double sampleRate)
{
    const auto clampedSamples = std::max<juce::int64> (0, samples);
    const auto totalMilliseconds = sampleRate > 0.0
                                       ? static_cast<juce::int64> (
                                             std::llround ((static_cast<double> (clampedSamples) / sampleRate) * 1000.0))
                                       : 0;
    const auto minutes = totalMilliseconds / 60000;
    const auto seconds = (totalMilliseconds / 1000) % 60;
    const auto milliseconds = totalMilliseconds % 1000;

    std::ostringstream output;
    output << std::setfill ('0')
           << std::setw (2) << minutes
           << ":"
           << std::setw (2) << seconds
           << "."
           << std::setw (3) << milliseconds;
    return output.str();
}

std::string formatChannelLabel (int channelNumber)
{
    std::ostringstream output;
    output << "CH" << std::setfill ('0') << std::setw (3) << std::max (1, channelNumber);
    return output.str();
}

int requiredOutputChannels (const PlaybackStatusInput& input) noexcept
{
    if (input.outputMode == wave_relay::rt::PlaybackOutputMode::monoDownmix)
        return input.sourcePrepared ? 1 : 0;

    if (input.routedChannels > 0)
        return input.routedChannels;

    return std::clamp (input.sourceChannels, 0, wave_relay::rt::PlaybackEngine::maxProgramChannels);
}

int audibleOneToOneChannels (const PlaybackStatusInput& input) noexcept
{
    if (! input.sourcePrepared || input.outputMode != wave_relay::rt::PlaybackOutputMode::oneToOne)
        return 0;

    return std::min ({ requiredOutputChannels (input),
                       std::max (0, input.activeOutputChannels),
                       wave_relay::rt::PlaybackEngine::maxProgramChannels });
}

bool srcRequired (const PlaybackStatusInput& input) noexcept
{
    return input.sourcePrepared
           && input.sourceSampleRate > 0.0
           && input.deviceSampleRate > 0.0
           && ! sampleRatesMatch (input.sourceSampleRate, input.deviceSampleRate);
}

bool approvedSrcActive (const PlaybackStatusInput& input) noexcept
{
    return input.srcActive || (srcRequired (input) && input.srcAvailable);
}
} // namespace

PlaybackGraphState evaluatePlaybackGraphPolicy (const PlaybackStatusInput& input)
{
    if (! input.sourcePrepared)
        return PlaybackGraphState::NoSource;

    if (! input.hasOutputDevice)
        return PlaybackGraphState::BlockedNoOutputDevice;

    const auto requiredOutputs = requiredOutputChannels (input);
    const auto outputCapacityAllowsPlayback =
        input.outputMode == wave_relay::rt::PlaybackOutputMode::oneToOne
            ? audibleOneToOneChannels (input) > 0
            : requiredOutputs > 0 && input.activeOutputChannels >= requiredOutputs;

    if (! outputCapacityAllowsPlayback)
        return PlaybackGraphState::BlockedInsufficientOutputs;

    if (srcRequired (input) && ! approvedSrcActive (input))
        return PlaybackGraphState::BlockedSrcUnavailable;

    return PlaybackGraphState::ReadyStopped;
}

bool playbackGraphStateIsBlocked (PlaybackGraphState state) noexcept
{
    return state == PlaybackGraphState::BlockedInsufficientOutputs
           || state == PlaybackGraphState::BlockedSrcUnavailable
           || state == PlaybackGraphState::BlockedNoOutputDevice;
}

std::string playbackGraphStateName (PlaybackGraphState state)
{
    switch (state)
    {
        case PlaybackGraphState::NoSource: return "NoSource";
        case PlaybackGraphState::PreparingSource: return "PreparingSource";
        case PlaybackGraphState::ReplacingSource: return "ReplacingSource";
        case PlaybackGraphState::ReadyStopped: return "ReadyStopped";
        case PlaybackGraphState::Playing: return "Playing";
        case PlaybackGraphState::Paused: return "Paused";
        case PlaybackGraphState::Ended: return "Ended";
        case PlaybackGraphState::InvalidSource: return "InvalidSource";
        case PlaybackGraphState::BlockedInsufficientOutputs: return "BlockedInsufficientOutputs";
        case PlaybackGraphState::BlockedSrcUnavailable: return "BlockedSrcUnavailable";
        case PlaybackGraphState::BlockedNoOutputDevice: return "BlockedNoOutputDevice";
    }

    return "Unknown";
}

PlaybackStatusSummary summarizePlaybackStatus (const PlaybackStatusInput& input)
{
    PlaybackStatusSummary summary;
    summary.nativeRate = sampleRatesMatch (input.sourceSampleRate, input.deviceSampleRate);
    summary.srcRequired = srcRequired (input);
    summary.srcActive = approvedSrcActive (input);
    summary.hasOutputDevice = input.hasOutputDevice;

    const auto oneToOne = input.outputMode == wave_relay::rt::PlaybackOutputMode::oneToOne;
    const auto unityGain = isUnityGain (input.masterGain);
    const auto requiredOutputs = requiredOutputChannels (input);
    summary.audibleOneToOneChannels = audibleOneToOneChannels (input);
    summary.fullWidthOneToOneAvailable = oneToOne
                                         && input.sourcePrepared
                                         && requiredOutputs > 0
                                         && input.activeOutputChannels >= requiredOutputs;
    summary.outputCapacitySufficient = ! input.sourcePrepared
                                       || (summary.hasOutputDevice
                                           && (oneToOne
                                                   ? summary.audibleOneToOneChannels > 0
                                                   : (requiredOutputs <= 0
                                                      || input.activeOutputChannels >= requiredOutputs)));

    summary.bitPerfect = input.sourcePrepared
                         && oneToOne
                         && unityGain
                         && summary.nativeRate
                         && summary.hasOutputDevice
                         && summary.fullWidthOneToOneAvailable
                         && ! summary.srcActive;
    summary.notBitPerfect = ! summary.bitPerfect;

    if (! input.sourcePrepared)
    {
        summary.headline = "No prepared source";
        summary.detail = "Bit-perfect status is unavailable until a source is prepared.";
        summary.warnings.push_back ("No source is prepared; playback and bit-perfect proof are unavailable.");
        return summary;
    }

    if (! summary.hasOutputDevice)
    {
        summary.headline = "No output device - playback blocked";
        summary.detail = "No current Core Audio output device is available.";
        summary.warnings.push_back ("Playback is blocked because no output device is available.");
        return summary;
    }

    if (summary.bitPerfect)
    {
        summary.headline = "Bit-perfect";
        summary.detail = "1:1 native-rate unity playback with no SRC or monitor processing.";
        return summary;
    }

    if (! summary.outputCapacitySufficient)
    {
        summary.headline = oneToOne
                               ? "1:1 output unavailable - not bit-perfect"
                               : "Monitor output blocked - not bit-perfect";
        summary.detail = "Current output has "
                         + std::to_string (input.activeOutputChannels)
                         + " active channel(s); this mode needs "
                         + std::to_string (oneToOne ? 1 : requiredOutputs)
                         + " active channel(s).";
        summary.warnings.push_back ("Playback is blocked because no active output channel can carry the selected mode.");
        return summary;
    }

    if (oneToOne && ! summary.fullWidthOneToOneAvailable)
    {
        const auto inaudibleChannels = std::max (0, requiredOutputs - summary.audibleOneToOneChannels);
        summary.headline = "1:1 partial output - not bit-perfect";
        summary.detail = "Playing CH001-"
                         + formatChannelLabel (summary.audibleOneToOneChannels)
                         + " one-to-one; "
                         + std::to_string (inaudibleChannels)
                         + " routed source channel(s) have no active output on this device.";
        summary.warnings.push_back ("1:1 playback is partial because this output device exposes fewer active channels than the source.");
        return summary;
    }

    if (summary.srcActive)
    {
        summary.headline = "SRC ON - not bit-perfect";
        summary.detail = "Source and device sample rates differ; playback is marked not bit-perfect.";
        summary.warnings.push_back ("SRC/not-bit-perfect state is active.");
        return summary;
    }

    if (summary.srcRequired)
    {
        summary.headline = "SRC unavailable - not bit-perfect";
        summary.detail = "Source and device sample rates differ, but no approved SRC path is active.";
        summary.warnings.push_back ("SRC is required but no approved SRC path is active.");
        return summary;
    }

    if (! oneToOne)
    {
        summary.headline = "Monitor mode - not bit-perfect";
        summary.detail = "Mono downmix sums finite source channels to output 1 only; no stereo output, normalization, or speaker proof.";
        summary.warnings.push_back ("Mono downmix is monitor-only and not bit-perfect.");
        return summary;
    }

    if (! unityGain)
    {
        summary.headline = "Volume changed - not bit-perfect";
        summary.detail = "Master volume is not unity.";
        summary.warnings.push_back ("Non-unity master volume is not bit-perfect.");
        return summary;
    }

    summary.headline = "Not bit-perfect";
    summary.detail = "Playback is modified or status inputs are incomplete.";
    summary.warnings.push_back ("Playback is not bit-perfect.");
    return summary;
}

std::string formatPlaybackStatus (const PlaybackStatusSummary& summary)
{
    std::ostringstream output;
    output << summary.headline << "\n" << summary.detail;
    return output.str();
}

std::string formatPlaybackPosition (juce::int64 nextReadPosition,
                                    juce::int64 sourceLengthSamples,
                                    double sampleRate)
{
    const auto length = std::max<juce::int64> (0, sourceLengthSamples);
    const auto upperBound = length > 0 ? length : std::max<juce::int64> (0, nextReadPosition);
    const auto position = std::clamp<juce::int64> (nextReadPosition, 0, upperBound);

    if (sampleRate > 0.0)
        return formatClock (position, sampleRate) + " / " + formatClock (length, sampleRate);

    return "sample " + std::to_string (position) + " / " + std::to_string (length);
}
} // namespace wave_relay::ui
