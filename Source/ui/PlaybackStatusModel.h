#pragma once

#include "../rt/PlaybackEngine.h"

#include <string>
#include <vector>

namespace wave_relay::ui
{
struct PlaybackStatusInput final
{
    bool sourcePrepared = false;
    wave_relay::rt::PlaybackOutputMode outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
    float masterGain = 1.0f;
    int sourceChannels = 0;
    int routedChannels = 0;
    int activeOutputChannels = 0;
    double sourceSampleRate = 0.0;
    double deviceSampleRate = 0.0;
    bool srcActive = false;
    bool srcAvailable = false;
};

struct PlaybackStatusSummary final
{
    bool bitPerfect = false;
    bool nativeRate = false;
    bool srcRequired = false;
    bool srcActive = false;
    bool outputCapacitySufficient = false;
    bool notBitPerfect = true;
    std::string headline;
    std::string detail;
    std::vector<std::string> warnings;
};

PlaybackStatusSummary summarizePlaybackStatus (const PlaybackStatusInput& input);
std::string formatPlaybackStatus (const PlaybackStatusSummary& summary);
std::string formatPlaybackPosition (juce::int64 nextReadPosition,
                                    juce::int64 sourceLengthSamples,
                                    double sampleRate);
} // namespace wave_relay::ui
