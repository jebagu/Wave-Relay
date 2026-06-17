#include "../../Source/rt/PlaybackEngine.h"
#include "../../Source/ui/PlaybackPreparation.h"
#include "../../Source/ui/PlaybackStatusModel.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace
{
constexpr int blockSize = 16;
constexpr double defaultDeviceSampleRate = 48000.0;

std::string engineStatusName (wave_relay::rt::OneToOnePlaybackStatus status)
{
    switch (status)
    {
        case wave_relay::rt::OneToOnePlaybackStatus::stopped: return "stopped";
        case wave_relay::rt::OneToOnePlaybackStatus::noPreparedSource: return "noPreparedSource";
        case wave_relay::rt::OneToOnePlaybackStatus::blockedInsufficientOutputs: return "blockedInsufficientOutputs";
        case wave_relay::rt::OneToOnePlaybackStatus::blockTooLarge: return "blockTooLarge";
        case wave_relay::rt::OneToOnePlaybackStatus::playing: return "playing";
        case wave_relay::rt::OneToOnePlaybackStatus::ended: return "ended";
    }

    return "unknown";
}

std::string outputModeName (wave_relay::rt::PlaybackOutputMode mode)
{
    switch (mode)
    {
        case wave_relay::rt::PlaybackOutputMode::oneToOne: return "1:1";
        case wave_relay::rt::PlaybackOutputMode::monoDownmix: return "mono";
    }

    return "unknown";
}

std::vector<float*> channelPointers (std::vector<std::vector<float>>& buffers)
{
    std::vector<float*> pointers;
    pointers.reserve (buffers.size());

    for (auto& channel : buffers)
        pointers.push_back (channel.data());

    return pointers;
}

float peakAbs (const std::vector<std::vector<float>>& buffers)
{
    auto peak = 0.0f;

    for (const auto& channel : buffers)
        for (const auto sample : channel)
            peak = std::max (peak, std::abs (sample));

    return peak;
}

float peakAbsChannel (const std::vector<float>& channel)
{
    auto peak = 0.0f;

    for (const auto sample : channel)
        peak = std::max (peak, std::abs (sample));

    return peak;
}

bool near (float actual, float expected, float tolerance = 0.01f)
{
    return std::abs (actual - expected) <= tolerance;
}

struct TraceEntry final
{
    std::string action;
    wave_relay::ui::PlaybackGraphState beforeGraph = wave_relay::ui::PlaybackGraphState::NoSource;
    wave_relay::ui::PlaybackGraphState afterGraph = wave_relay::ui::PlaybackGraphState::NoSource;
    wave_relay::rt::OneToOnePlaybackStatus engineStatus = wave_relay::rt::OneToOnePlaybackStatus::stopped;
    bool playIntent = false;
    juce::int64 position = 0;
    juce::int64 length = 0;
    wave_relay::rt::PlaybackOutputMode outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
    int routedChannels = 0;
    int activeOutputs = 0;
    float renderedPeak = 0.0f;
};

class WorkflowHarness final
{
public:
    explicit WorkflowHarness (juce::File root)
        : projectRoot (std::move (root))
    {
        playbackEngine.prepare (blockSize, defaultDeviceSampleRate);
    }

    bool openSource (wave_relay::ui::SourceKind kind,
                     const juce::File& path,
                     int activeOutputChannels,
                     wave_relay::rt::PlaybackOutputMode initialMode = wave_relay::rt::PlaybackOutputMode::oneToOne,
                     double deviceRate = defaultDeviceSampleRate)
    {
        const auto before = graphState;
        activeOutputs = activeOutputChannels;
        deviceSampleRate = deviceRate;
        outputMode = initialMode;
        graphState = wave_relay::ui::PlaybackGraphState::ReplacingSource;
        playbackEngine.stopOutsideCallback();
        playbackEngine.clearPreparedSource();
        runtimeSource.reset();
        decodedBuffer.reset();
        sourceConnected = false;
        sourceLength = 0;

        const auto snapshot = wave_relay::ui::prepareSelectedSourceNow (++requestId,
                                                                        kind,
                                                                        path.getFullPathName().toStdString());

        if (snapshot.stage != wave_relay::ui::SourcePreparationStage::completed
            || ! snapshot.decodedMemory.isDecoded())
        {
            graphState = wave_relay::ui::PlaybackGraphState::InvalidSource;
            record ("open failed: " + path.getFileName().toStdString(), before, 0.0f);
            return false;
        }

        decodedBuffer = snapshot.decodedMemory.audio;
        runtimeSource = std::make_unique<juce::MemoryAudioSource> (*decodedBuffer, false, false);
        sourceLength = snapshot.decodedMemory.sampleFrames;

        playbackEngine.prepare (blockSize, snapshot.decodedMemory.sampleRate);
        playbackEngine.setOutputModeOutsideCallback (outputMode);
        playbackEngine.setPreparedSource (runtimeSource.get(),
                                          snapshot.decodedMemory.sourceChannels,
                                          activeOutputs,
                                          snapshot.decodedMemory.sampleRate);
        playbackEngine.setOutputModeOutsideCallback (outputMode);
        playbackEngine.stopOutsideCallback();
        sourceConnected = true;
        graphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
        applyPolicy (false);
        record ("open: " + path.getFileName().toStdString(), before, 0.0f);
        return true;
    }

    void play()
    {
        const auto before = graphState;

        if (! transportAvailable())
        {
            if (graphState != wave_relay::ui::PlaybackGraphState::InvalidSource)
                graphState = wave_relay::ui::PlaybackGraphState::NoSource;

            record ("play rejected", before, 0.0f);
            return;
        }

        const auto policy = evaluatePolicy();
        if (wave_relay::ui::playbackGraphStateIsBlocked (policy))
        {
            playbackEngine.stopOutsideCallback();
            graphState = policy;
            record ("play blocked", before, 0.0f);
            return;
        }

        const auto state = playbackEngine.getState();
        if (graphState == wave_relay::ui::PlaybackGraphState::Ended
            || state.status == wave_relay::rt::OneToOnePlaybackStatus::ended
            || (state.sourceLengthSamples > 0 && state.nextReadPosition >= state.sourceLengthSamples))
        {
            seek (0, "seek restart");
        }

        const auto afterSeek = graphState;
        playbackEngine.startOutsideCallback();
        graphState = wave_relay::ui::PlaybackGraphState::Playing;
        record ("play", afterSeek, 0.0f);
    }

    void pause()
    {
        const auto before = graphState;

        if (! transportAvailable())
        {
            record ("pause rejected", before, 0.0f);
            return;
        }

        playbackEngine.stopOutsideCallback();
        graphState = wave_relay::ui::PlaybackGraphState::Paused;
        record ("pause", before, 0.0f);
    }

    void stop()
    {
        const auto before = graphState;

        if (! transportAvailable())
        {
            record ("stop rejected", before, 0.0f);
            return;
        }

        playbackEngine.releaseAudioDeviceResources();
        playbackEngine.stopOutsideCallback();
        playbackEngine.requestSeekOutsideCallback (0);
        playbackEngine.prepare (blockSize, deviceSampleRate);
        graphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
        record ("stop", before, 0.0f);
    }

    bool seek (juce::int64 targetSample, const std::string& label = "seek")
    {
        const auto before = graphState;

        if (! transportAvailable() || wave_relay::ui::playbackGraphStateIsBlocked (graphState))
        {
            record (label + " rejected", before, 0.0f);
            return false;
        }

        const auto clampedTarget = std::clamp<juce::int64> (targetSample, 0, sourceLength);
        const auto returnState = graphState;
        const auto wasPlaying = returnState == wave_relay::ui::PlaybackGraphState::Playing
                                && playbackEngine.isPlayRequested();

        playbackEngine.releaseAudioDeviceResources();
        const auto accepted = playbackEngine.requestSeekOutsideCallback (clampedTarget);
        playbackEngine.prepare (blockSize, deviceSampleRate);
        if (! accepted)
        {
            playbackEngine.stopOutsideCallback();
            graphState = wave_relay::ui::PlaybackGraphState::InvalidSource;
            record (label + " failed", before, 0.0f);
            return false;
        }

        const auto policy = evaluatePolicy();
        if (wave_relay::ui::playbackGraphStateIsBlocked (policy))
        {
            playbackEngine.stopOutsideCallback();
            graphState = policy;
        }
        else if (sourceLength > 0 && clampedTarget >= sourceLength)
        {
            playbackEngine.stopOutsideCallback();
            graphState = wave_relay::ui::PlaybackGraphState::Ended;
        }
        else if (wasPlaying)
        {
            playbackEngine.startOutsideCallback();
            graphState = wave_relay::ui::PlaybackGraphState::Playing;
        }
        else if (returnState == wave_relay::ui::PlaybackGraphState::Paused)
        {
            graphState = wave_relay::ui::PlaybackGraphState::Paused;
        }
        else
        {
            graphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
        }

        record (label + " " + std::to_string (clampedTarget), before, 0.0f);
        return true;
    }

    void setOutputMode (wave_relay::rt::PlaybackOutputMode mode)
    {
        const auto before = graphState;
        const auto prior = graphState;
        const auto wasPlaying = prior == wave_relay::ui::PlaybackGraphState::Playing
                                && playbackEngine.isPlayRequested();
        outputMode = mode;
        playbackEngine.setOutputModeOutsideCallback (mode);

        const auto policy = evaluatePolicy();
        if (policy == wave_relay::ui::PlaybackGraphState::NoSource)
        {
            graphState = wave_relay::ui::PlaybackGraphState::NoSource;
        }
        else if (wave_relay::ui::playbackGraphStateIsBlocked (policy))
        {
            playbackEngine.stopOutsideCallback();
            graphState = policy;
        }
        else if (wasPlaying)
        {
            playbackEngine.startOutsideCallback();
            graphState = wave_relay::ui::PlaybackGraphState::Playing;
        }
        else if (prior == wave_relay::ui::PlaybackGraphState::Paused)
        {
            graphState = wave_relay::ui::PlaybackGraphState::Paused;
        }
        else
        {
            graphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
        }

        record ("mode " + outputModeName (mode), before, 0.0f);
    }

    void switchOutputDevice (bool newHasOutputDevice,
                             int newActiveOutputChannels,
                             double newDeviceRate = defaultDeviceSampleRate)
    {
        const auto before = graphState;
        const auto wasPlaying = graphState == wave_relay::ui::PlaybackGraphState::Playing
                                && playbackEngine.isPlayRequested();
        const auto wasPaused = graphState == wave_relay::ui::PlaybackGraphState::Paused;

        playbackEngine.releaseAudioDeviceResources();
        playbackEngine.stopOutsideCallback();
        hasOutputDevice = newHasOutputDevice;
        activeOutputs = newActiveOutputChannels;
        deviceSampleRate = newDeviceRate;
        playbackEngine.setActiveOutputChannelsOutsideCallback (activeOutputs);

        const auto policy = evaluatePolicy();
        if (wave_relay::ui::playbackGraphStateIsBlocked (policy))
        {
            playbackEngine.stopOutsideCallback();
            graphState = policy;
        }
        else if (wasPlaying)
        {
            playbackEngine.startOutsideCallback();
            graphState = wave_relay::ui::PlaybackGraphState::Playing;
        }
        else if (wasPaused)
        {
            graphState = wave_relay::ui::PlaybackGraphState::Paused;
        }
        else if (policy == wave_relay::ui::PlaybackGraphState::NoSource)
        {
            graphState = wave_relay::ui::PlaybackGraphState::NoSource;
        }
        else
        {
            graphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
        }

        playbackEngine.prepare (blockSize, deviceSampleRate);
        record ("device active outputs " + std::to_string (activeOutputs), before, 0.0f);
    }

    void simulateAudioDeviceReleaseAndReprepare()
    {
        const auto before = graphState;
        playbackEngine.releaseAudioDeviceResources();
        playbackEngine.prepare (blockSize, deviceSampleRate);
        applyPolicy (true);
        record ("device release/reprepare", before, 0.0f);
    }

    std::vector<std::vector<float>> render (int outputChannels)
    {
        std::vector<std::vector<float>> outputs (static_cast<std::size_t> (outputChannels),
                                                 std::vector<float> (blockSize, -1.0f));
        auto pointers = channelPointers (outputs);
        playbackEngine.renderOneToOne (pointers.data(), outputChannels, 0, blockSize);
        syncGraphAfterRender();
        record ("render", graphState, peakAbs (outputs));
        return outputs;
    }

    wave_relay::ui::PlaybackGraphState graph() const noexcept { return graphState; }
    bool playIntent() const noexcept { return playbackEngine.isPlayRequested(); }
    juce::int64 position() const noexcept { return playbackEngine.getNextReadPosition(); }
    juce::int64 length() const noexcept { return playbackEngine.getSourceLengthSamples(); }
    wave_relay::rt::OneToOnePlaybackStatus engineStatus() const noexcept { return playbackEngine.getState().status; }

    void dumpTrace (std::ostream& output) const
    {
        for (const auto& entry : trace)
        {
            output << entry.action
                   << " | " << wave_relay::ui::playbackGraphStateName (entry.beforeGraph)
                   << " -> " << wave_relay::ui::playbackGraphStateName (entry.afterGraph)
                   << " | engine=" << engineStatusName (entry.engineStatus)
                   << " | play=" << (entry.playIntent ? "true" : "false")
                   << " | pos=" << entry.position << "/" << entry.length
                   << " | mode=" << outputModeName (entry.outputMode)
                   << " | routed=" << entry.routedChannels
                   << " | active=" << entry.activeOutputs
                   << " | peak=" << entry.renderedPeak
                   << '\n';
        }
    }

    juce::File fixture (const std::string& relativePath) const
    {
        return projectRoot.getChildFile ("tests/fixtures/generated").getChildFile (relativePath);
    }

private:
    bool transportAvailable() const noexcept
    {
        const auto state = playbackEngine.getState();
        return sourceConnected
               && runtimeSource != nullptr
               && sourceLength > 0
               && playbackEngine.hasPreparedSource()
               && state.sourceChannels > 0
               && state.sourceLengthSamples > 0;
    }

    wave_relay::ui::PlaybackStatusInput collectInput() const
    {
        wave_relay::ui::PlaybackStatusInput input;
        const auto state = playbackEngine.getState();

        input.sourcePrepared = sourceConnected && state.sourceChannels > 0;
        input.hasOutputDevice = hasOutputDevice;
        input.outputMode = outputMode;
        input.masterGain = playbackEngine.getMasterGainTarget();
        input.sourceChannels = state.sourceChannels;
        input.routedChannels = state.routedChannels;
        input.activeOutputChannels = activeOutputs;
        input.sourceSampleRate = state.sourceSampleRate;
        input.deviceSampleRate = deviceSampleRate;
        input.srcActive = false;
        input.srcAvailable = false;
        return input;
    }

    wave_relay::ui::PlaybackGraphState evaluatePolicy() const
    {
        return wave_relay::ui::evaluatePlaybackGraphPolicy (collectInput());
    }

    void applyPolicy (bool preserveActiveTransport)
    {
        const auto policy = evaluatePolicy();

        if (policy == wave_relay::ui::PlaybackGraphState::NoSource)
        {
            graphState = wave_relay::ui::PlaybackGraphState::NoSource;
            return;
        }

        if (wave_relay::ui::playbackGraphStateIsBlocked (policy))
        {
            playbackEngine.stopOutsideCallback();
            graphState = policy;
            return;
        }

        if (preserveActiveTransport
            && graphState == wave_relay::ui::PlaybackGraphState::Playing
            && playbackEngine.isPlayRequested())
            return;

        if (graphState == wave_relay::ui::PlaybackGraphState::ReadyStopped
            || graphState == wave_relay::ui::PlaybackGraphState::Playing
            || graphState == wave_relay::ui::PlaybackGraphState::Paused
            || graphState == wave_relay::ui::PlaybackGraphState::Ended)
            return;

        graphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
    }

    void syncGraphAfterRender()
    {
        const auto state = playbackEngine.getState();

        if (! transportAvailable())
            return;

        if (state.status == wave_relay::rt::OneToOnePlaybackStatus::ended)
        {
            graphState = wave_relay::ui::PlaybackGraphState::Ended;
        }
        else if (state.status == wave_relay::rt::OneToOnePlaybackStatus::blockedInsufficientOutputs)
        {
            playbackEngine.stopOutsideCallback();
            graphState = wave_relay::ui::PlaybackGraphState::BlockedInsufficientOutputs;
        }
        else
        {
            applyPolicy (true);
        }
    }

    void record (const std::string& action,
                 wave_relay::ui::PlaybackGraphState before,
                 float renderedPeak)
    {
        const auto state = playbackEngine.getState();
        trace.push_back ({ action,
                           before,
                           graphState,
                           state.status,
                           playbackEngine.isPlayRequested(),
                           state.nextReadPosition,
                           state.sourceLengthSamples,
                           state.outputMode,
                           state.routedChannels,
                           activeOutputs,
                           renderedPeak });
    }

    juce::File projectRoot;
    wave_relay::rt::PlaybackEngine playbackEngine;
    std::shared_ptr<juce::AudioBuffer<float>> decodedBuffer;
    std::unique_ptr<juce::MemoryAudioSource> runtimeSource;
    std::vector<TraceEntry> trace;
    wave_relay::ui::PlaybackGraphState graphState = wave_relay::ui::PlaybackGraphState::NoSource;
    wave_relay::rt::PlaybackOutputMode outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
    bool sourceConnected = false;
    bool hasOutputDevice = true;
    int activeOutputs = 0;
    double deviceSampleRate = defaultDeviceSampleRate;
    juce::int64 sourceLength = 0;
    std::uint64_t requestId = 0;
};

bool expect (bool condition, const char* message, const WorkflowHarness& harness)
{
    if (condition)
        return true;

    std::cerr << "FAIL: " << message << "\nTrace:\n";
    harness.dumpTrace (std::cerr);
    return false;
}

bool expectState (const WorkflowHarness& harness,
                  wave_relay::ui::PlaybackGraphState expected,
                  const char* message)
{
    return expect (harness.graph() == expected, message, harness);
}

bool runNoSourceCase (const juce::File& projectRoot)
{
    WorkflowHarness harness (projectRoot);
    harness.play();
    const auto seekAccepted = harness.seek (10);

    auto ok = true;
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::NoSource, "no-source play/seek should stay NoSource") && ok;
    ok = expect (! seekAccepted, "no-source seek should be rejected", harness) && ok;
    ok = expect (! harness.playIntent(), "no-source workflow should not set play intent", harness) && ok;
    return ok;
}

bool runUnsupportedSourceCase (const juce::File& projectRoot)
{
    WorkflowHarness harness (projectRoot);
    auto ok = true;

    const auto unsupportedFile = harness.openSource (wave_relay::ui::SourceKind::singleFile,
                                                     harness.fixture ("sidecars/invalid_metadata.json"),
                                                     2);
    ok = expect (! unsupportedFile, "unsupported single-file source should fail preparation", harness) && ok;
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::InvalidSource,
                      "unsupported single-file source should enter InvalidSource") && ok;
    ok = expect (! harness.playIntent(), "unsupported source should not set play intent", harness) && ok;
    ok = expect (harness.position() == 0, "unsupported source should keep transport position at zero", harness) && ok;
    ok = expect (harness.length() == 0, "unsupported source should not publish a source length", harness) && ok;

    harness.play();
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::InvalidSource,
                      "Play after unsupported source should stay InvalidSource") && ok;
    ok = expect (! harness.playIntent(), "Play after unsupported source should not arm playback", harness) && ok;

    const auto unsupportedSeek = harness.seek (10, "seek unsupported");
    ok = expect (! unsupportedSeek, "Seek after unsupported source should be rejected", harness) && ok;
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::InvalidSource,
                      "Seek after unsupported source should stay InvalidSource") && ok;

    const auto mismatchedFolder = harness.openSource (wave_relay::ui::SourceKind::multiMonoFolder,
                                                      harness.fixture ("multi_mono/mismatched_sample_count"),
                                                      2);
    ok = expect (! mismatchedFolder, "mismatched multi-mono folder should fail preparation", harness) && ok;
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::InvalidSource,
                      "mismatched multi-mono folder should enter InvalidSource") && ok;
    ok = expect (! harness.playIntent(), "mismatched multi-mono folder should not arm playback", harness) && ok;

    std::cout << "Unsupported source workflow trace:\n";
    harness.dumpTrace (std::cout);
    return ok;
}

bool runSingleWavCase (const juce::File& projectRoot)
{
    WorkflowHarness harness (projectRoot);
    auto ok = true;

    ok = expect (harness.openSource (wave_relay::ui::SourceKind::singleFile,
                                     harness.fixture ("single/stereo_amplitude_48k_16bit.wav"),
                                     2),
                 "single WAV should prepare decoded memory source",
                 harness) && ok;
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::ReadyStopped, "single WAV should start ReadyStopped") && ok;
    ok = expect (! harness.playIntent(), "prepared single WAV should not auto-play", harness) && ok;
    ok = expect (harness.position() == 0, "prepared single WAV should start at position 0", harness) && ok;

    harness.play();
    auto outputs = harness.render (2);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "Play should enter Playing") && ok;
    ok = expect (harness.position() == blockSize, "render should advance position after Play", harness) && ok;
    ok = expect (peakAbs (outputs) > 0.01f, "single WAV render should produce nonzero audio", harness) && ok;

    const auto pausedAt = harness.position();
    harness.pause();
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Paused, "Pause should enter Paused") && ok;
    ok = expect (! harness.playIntent(), "Pause should clear play intent", harness) && ok;
    ok = expect (harness.position() == pausedAt, "Pause should preserve source position", harness) && ok;

    harness.play();
    outputs = harness.render (2);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "Play after Pause should resume Playing") && ok;
    ok = expect (harness.position() == pausedAt + blockSize, "resume render should advance from paused position", harness) && ok;
    ok = expect (peakAbs (outputs) > 0.01f, "resume render should still produce audio", harness) && ok;

    harness.stop();
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::ReadyStopped, "Stop should enter ReadyStopped") && ok;
    ok = expect (! harness.playIntent(), "Stop should clear play intent", harness) && ok;
    ok = expect (harness.position() == 0, "Stop should reset position to zero", harness) && ok;

    harness.play();
    outputs = harness.render (2);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "Play after Stop should enter Playing") && ok;
    ok = expect (near (outputs[0][0], 0.25f), "Play after Stop should restart from frame 0", harness) && ok;

    harness.simulateAudioDeviceReleaseAndReprepare();
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::Playing,
                      "Audio device release/reprepare while Playing should stay Playing") && ok;
    ok = expect (harness.playIntent(),
                 "Audio device release/reprepare while Playing should preserve play intent",
                 harness) && ok;

    ok = expect (harness.seek (64, "seek while playing"), "seek while playing should be accepted", harness) && ok;
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "Seek while Playing should return to Playing") && ok;
    ok = expect (harness.playIntent(), "Seek while Playing should preserve play intent", harness) && ok;
    outputs = harness.render (2);
    ok = expect (near (outputs[0][0], 0.25f), "Render after playing seek should start at seek target", harness) && ok;
    ok = expect (harness.position() == 64 + blockSize, "Render after playing seek should advance from target", harness) && ok;

    harness.pause();
    ok = expect (harness.seek (96, "seek while paused"), "seek while paused should be accepted", harness) && ok;
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Paused, "Seek while Paused should return to Paused") && ok;
    ok = expect (! harness.playIntent(), "Seek while Paused should keep play intent cleared", harness) && ok;
    ok = expect (harness.position() == 96, "Seek while Paused should publish target position", harness) && ok;
    harness.play();
    outputs = harness.render (2);
    ok = expect (near (outputs[0][0], 0.25f), "Play after paused seek should resume at seek target", harness) && ok;

    harness.pause();
    harness.setOutputMode (wave_relay::rt::PlaybackOutputMode::monoDownmix);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Paused, "Output-mode change while Paused should stay Paused") && ok;
    ok = expect (! harness.playIntent(), "Output-mode change while Paused should not start playback", harness) && ok;
    harness.setOutputMode (wave_relay::rt::PlaybackOutputMode::oneToOne);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Paused, "Returning to 1:1 while Paused should stay Paused") && ok;

    harness.play();
    ok = expect (harness.seek (harness.length(), "seek to end"), "seek to end should be accepted", harness) && ok;
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Ended, "Seek to end should enter Ended") && ok;
    ok = expect (! harness.playIntent(), "Ended state should clear play intent", harness) && ok;
    harness.play();
    outputs = harness.render (2);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "Play from Ended should restart Playing") && ok;
    ok = expect (near (outputs[0][0], 0.25f), "Play from Ended should restart at frame 0", harness) && ok;

    std::cout << "Single WAV workflow trace:\n";
    harness.dumpTrace (std::cout);
    return ok;
}

bool runMultichannelCase (const juce::File& projectRoot,
                          wave_relay::ui::SourceKind kind,
                          const std::string& fixturePath,
                          const char* label)
{
    WorkflowHarness harness (projectRoot);
    auto ok = true;

    ok = expect (harness.openSource (kind, harness.fixture (fixturePath), 2),
                 "multichannel source should prepare decoded memory source",
                 harness) && ok;
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::ReadyStopped,
                      "multichannel 1:1 source on stereo output should be ready for partial playback") && ok;
    harness.play();
    auto outputs = harness.render (2);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "Partial 1:1 Play should enter Playing") && ok;
    ok = expect (harness.playIntent(), "partial 1:1 Play should set play intent", harness) && ok;
    ok = expect (peakAbs (outputs) > 0.01f, "partial 1:1 render should produce nonzero output", harness) && ok;
    ok = expect (peakAbsChannel (outputs[0]) > 0.01f, "partial 1:1 should render CH001 to output channel 1", harness) && ok;

    ok = expect (harness.seek (16, "seek multichannel while playing"),
                 "seek while playing multichannel source should be accepted",
                 harness) && ok;
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::Playing,
                      "Seek while Playing multichannel source should return to Playing") && ok;
    ok = expect (harness.playIntent(), "multichannel seek while Playing should preserve play intent", harness) && ok;
    outputs = harness.render (2);
    ok = expect (peakAbs (outputs) > 0.01f, "render after multichannel seek should still produce audio", harness) && ok;

    harness.stop();
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::ReadyStopped, "Stop after multichannel playback should reset ready") && ok;
    ok = expect (harness.position() == 0, "Stop after multichannel playback should reset position", harness) && ok;
    harness.play();
    outputs = harness.render (2);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "Replay after multichannel Stop should play") && ok;
    ok = expect (peakAbs (outputs) > 0.01f, "Replay after multichannel Stop should produce audio", harness) && ok;

    harness.pause();
    harness.setOutputMode (wave_relay::rt::PlaybackOutputMode::monoDownmix);
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::Paused,
                      "Explicit mono downmix while Paused should stay Paused") && ok;
    harness.play();
    outputs = harness.render (2);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "Mono monitor Play should enter Playing") && ok;
    ok = expect (peakAbs (outputs) > 0.01f, "mono downmix render should produce nonzero output", harness) && ok;
    ok = expect (peakAbsChannel (outputs[1]) < 0.001f, "mono downmix should keep output channel 2 silent", harness) && ok;

    std::cout << label << " workflow trace:\n";
    harness.dumpTrace (std::cout);
    return ok;
}

bool runReplacementCase (const juce::File& projectRoot)
{
    WorkflowHarness harness (projectRoot);
    auto ok = true;

    ok = expect (harness.openSource (wave_relay::ui::SourceKind::singleFile,
                                     harness.fixture ("single/stereo_amplitude_48k_16bit.wav"),
                                     2),
                 "first replacement source should prepare",
                 harness) && ok;
    harness.play();
    auto outputs = harness.render (2);
    ok = expect (peakAbs (outputs) > 0.01f, "first source should render before replacement", harness) && ok;
    ok = expect (harness.openSource (wave_relay::ui::SourceKind::singleFile,
                                     harness.fixture ("single/mono_tone_1k_48k_16bit.wav"),
                                     1),
                 "replacement source should prepare",
                 harness) && ok;
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::ReadyStopped,
                      "Replacement while Playing should install stopped source") && ok;
    ok = expect (! harness.playIntent(), "Replacement while Playing should clear play intent", harness) && ok;
    ok = expect (harness.position() == 0, "Replacement source should start at position 0", harness) && ok;
    harness.play();
    outputs = harness.render (2);
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::Playing,
                      "Play after replacement should start the new source") && ok;
    ok = expect (peakAbs (outputs) > 0.01f, "replacement source should render after Play", harness) && ok;

    std::cout << "Replacement workflow trace:\n";
    harness.dumpTrace (std::cout);
    return ok;
}

bool runDeviceSwitchPolicyCase (const juce::File& projectRoot)
{
    WorkflowHarness harness (projectRoot);
    auto ok = true;

    ok = expect (harness.openSource (wave_relay::ui::SourceKind::singleFile,
                                     harness.fixture ("single/stereo_amplitude_48k_16bit.wav"),
                                     2),
                 "device-switch source should prepare",
                 harness) && ok;

    harness.play();
    auto outputs = harness.render (2);
    ok = expectState (harness, wave_relay::ui::PlaybackGraphState::Playing, "device-switch setup should be Playing") && ok;
    ok = expect (peakAbs (outputs) > 0.01f, "device-switch setup should render nonzero audio", harness) && ok;

    harness.switchOutputDevice (true, 2);
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::Playing,
                      "valid device switch while Playing should resume Playing") && ok;
    ok = expect (harness.playIntent(), "valid device switch should preserve play intent", harness) && ok;

    harness.switchOutputDevice (true, 1);
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::Playing,
                      "dropping to one active output should keep partial 1:1 playback running") && ok;
    ok = expect (harness.playIntent(), "partial output device switch should preserve play intent", harness) && ok;
    outputs = harness.render (2);
    ok = expect (peakAbsChannel (outputs[0]) > 0.01f, "one-output partial playback should keep CH001 audible", harness) && ok;
    ok = expect (peakAbsChannel (outputs[1]) < 0.001f, "one-output partial playback should silence output channel 2", harness) && ok;

    harness.switchOutputDevice (false, 0);
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::BlockedNoOutputDevice,
                      "missing-output-device switch should enter no-device block") && ok;
    ok = expect (! harness.playIntent(), "missing-output-device switch should clear play intent", harness) && ok;
    harness.switchOutputDevice (true, 2);
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::ReadyStopped,
                      "repaired output device should return to ready stopped") && ok;
    harness.play();
    outputs = harness.render (2);
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::Playing,
                      "Play after output-device repair should recover playback") && ok;
    ok = expect (peakAbs (outputs) > 0.01f, "output-device repair playback should render audio", harness) && ok;

    std::cout << "Device switch workflow trace:\n";
    harness.dumpTrace (std::cout);
    return ok;
}

bool runSrcUnavailableCase (const juce::File& projectRoot)
{
    WorkflowHarness harness (projectRoot);
    auto ok = true;

    ok = expect (harness.openSource (wave_relay::ui::SourceKind::singleFile,
                                     harness.fixture ("single/mono_tone_1k_44k1_16bit.wav"),
                                     1,
                                     wave_relay::rt::PlaybackOutputMode::oneToOne,
                                     defaultDeviceSampleRate),
                 "44.1 kHz single WAV should prepare for SRC policy test",
                 harness) && ok;
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::BlockedSrcUnavailable,
                      "sample-rate mismatch without approved SRC should block") && ok;
    harness.play();
    ok = expectState (harness,
                      wave_relay::ui::PlaybackGraphState::BlockedSrcUnavailable,
                      "Play in SRC-unavailable state should stay blocked") && ok;
    ok = expect (! harness.playIntent(), "SRC-unavailable Play should not set play intent", harness) && ok;

    std::cout << "SRC-unavailable workflow trace:\n";
    harness.dumpTrace (std::cout);
    return ok;
}
} // namespace

int main (int argc, char* argv[])
{
    const auto projectRoot = argc > 1
                                 ? juce::File { argv[1] }
                                 : juce::File::getCurrentWorkingDirectory();

    auto ok = true;
    ok = runNoSourceCase (projectRoot) && ok;
    ok = runUnsupportedSourceCase (projectRoot) && ok;
    ok = runSingleWavCase (projectRoot) && ok;
    ok = runMultichannelCase (projectRoot,
                              wave_relay::ui::SourceKind::singleFile,
                              "single/interleaved_32ch_channel_walk_48k_16bit.wav",
                              "Interleaved 32-channel WAV") && ok;
    ok = runMultichannelCase (projectRoot,
                              wave_relay::ui::SourceKind::multiMonoFolder,
                              "multi_mono/valid_32",
                              "Multi-mono 32-channel folder") && ok;
    ok = runReplacementCase (projectRoot) && ok;
    ok = runDeviceSwitchPolicyCase (projectRoot) && ok;
    ok = runSrcUnavailableCase (projectRoot) && ok;

    if (! ok)
        return 1;

    std::cout << "Playback workflow state-machine tests passed.\n";
    return 0;
}
