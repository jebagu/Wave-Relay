#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include "MeterHandoff.h"

#include <atomic>

namespace wave_relay::rt
{
enum class OneToOnePlaybackStatus
{
    stopped,
    noPreparedSource,
    blockedInsufficientOutputs,
    blockTooLarge,
    playing,
    ended
};

enum class PlaybackOutputMode
{
    oneToOne,
    monoDownmix
};

struct OneToOnePlaybackState final
{
    int sourceChannels = 0;
    int routedChannels = 0;
    int activeOutputChannels = 0;
    juce::int64 sourceLengthSamples = 0;
    juce::int64 nextReadPosition = 0;
    double sourceSampleRate = 0.0;
    PlaybackOutputMode outputMode = PlaybackOutputMode::oneToOne;
    OneToOnePlaybackStatus status = OneToOnePlaybackStatus::stopped;
};

class PlaybackEngine final
{
public:
    static constexpr int maxProgramChannels = 31;

    void prepare (int samplesPerBlockExpected, double sampleRate);
    void release();
    void releaseAudioDeviceResources() noexcept;

    // Call these from UI/background setup code only, never from the audio callback.
    void setPreparedSource (juce::PositionableAudioSource* source,
                            int sourceChannels,
                            int activeOutputChannels,
                            double sourceSampleRate = 0.0);
    void clearPreparedSource() noexcept;
    void setOutputModeOutsideCallback (PlaybackOutputMode mode) noexcept;
    void setActiveOutputChannelsOutsideCallback (int activeOutputChannels) noexcept;
    void setMasterGainOutsideCallback (float linearGain) noexcept;
    bool requestSeekOutsideCallback (juce::int64 targetSample) noexcept;
    void startOutsideCallback() noexcept;
    void stopOutsideCallback() noexcept;

    void renderOneToOne (float* const* outputChannels,
                         int numOutputChannels,
                         int startSample,
                         int numSamples) noexcept;

    OneToOnePlaybackState getState() const noexcept
    {
        auto snapshot = state;
        snapshot.status = callbackStatus.load (std::memory_order_relaxed);
        snapshot.nextReadPosition = nextReadPosition.load (std::memory_order_relaxed);
        snapshot.sourceLengthSamples = sourceLengthSamples.load (std::memory_order_relaxed);
        return snapshot;
    }
    bool isPlayRequested() const noexcept { return shouldPlay.load (std::memory_order_relaxed); }
    bool hasPreparedSource() const noexcept { return preparedSource != nullptr; }
    juce::int64 getNextReadPosition() const noexcept { return nextReadPosition.load (std::memory_order_relaxed); }
    juce::int64 getSourceLengthSamples() const noexcept { return sourceLengthSamples.load (std::memory_order_relaxed); }
    int getPreparedBlockSize() const noexcept { return preparedBlockSize; }
    double getPreparedSampleRate() const noexcept { return preparedSampleRate; }
    float getMasterGainTarget() const noexcept { return masterGainTarget.load (std::memory_order_relaxed); }
    MeterSnapshot readMeterSnapshot() const noexcept { return meterHandoff.readSnapshot(); }

private:
    static void clearOutputs (float* const* outputChannels,
                              int numOutputChannels,
                              int startSample,
                              int numSamples) noexcept;

    bool outputCapacityIsSufficient (int numOutputChannels) const noexcept;
    int oneToOneOutputChannelsToRender (int numOutputChannels) const noexcept;
    int requiredOutputChannels() const noexcept;
    void renderPreparedSourceToOutputs (float* const* outputChannels,
                                        int numOutputChannels,
                                        int startSample,
                                        int numSamples) noexcept;
    void renderOneToOneFromScratch (float* const* outputChannels,
                                    int numOutputChannels,
                                    int startSample,
                                    int numSamples) noexcept;
    void renderMonoDownmixFromScratch (float* const* outputChannels,
                                       int startSample,
                                       int numSamples) noexcept;
    void applyMasterGainToRenderedOutputs (float* const* outputChannels,
                                           int numOutputChannels,
                                           int startSample,
                                           int numSamples) noexcept;

    juce::PositionableAudioSource* preparedSource = nullptr;
    juce::AudioBuffer<float> sourceScratch;
    MeterHandoff meterHandoff;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGain;
    std::atomic<float> masterGainTarget { 1.0f };
    std::atomic<bool> shouldPlay { false };
    std::atomic<OneToOnePlaybackStatus> callbackStatus { OneToOnePlaybackStatus::stopped };
    std::atomic<juce::int64> nextReadPosition { 0 };
    std::atomic<juce::int64> sourceLengthSamples { 0 };
    OneToOnePlaybackState state;
    int preparedBlockSize = 0;
    double preparedSampleRate = 0.0;
};
} // namespace wave_relay::rt
