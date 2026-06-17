#include "../../Source/ui/PlaybackPreparation.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
bool expect (bool condition, const char* message)
{
    if (condition)
        return true;

    std::cerr << "FAIL: " << message << '\n';
    return false;
}

wave_relay::ui::SourceValidationResult validSource (int sourceChannels)
{
    wave_relay::ui::SourceValidationResult source;
    source.status = wave_relay::ui::SourceValidationStatus::valid;
    source.kind = wave_relay::ui::SourceKind::singleFile;
    source.sourceChannels = sourceChannels;
    source.routedOneToOneChannels = std::min (sourceChannels, 31);
    source.ignoredOneToOneChannels = std::max (0, sourceChannels - 31);
    source.sampleFrames = 512;
    source.sampleRate = 48000.0;
    source.bitsPerSample = 16;
    return source;
}

juce::File fixtureRoot()
{
    return juce::File::getCurrentWorkingDirectory().getChildFile ("tests/fixtures/generated");
}

bool near (float actual, float expected)
{
    return std::abs (actual - expected) < 0.01f;
}
} // namespace

int main()
{
    auto ok = true;

    {
        const auto state = wave_relay::ui::preparePlaybackState (validSource (32));

        ok = expect (state.isPrepared(), "valid source should prepare playback state") && ok;
        ok = expect (state.busLayout.programBusChannels == 31, "program bus should be 31 channels") && ok;
        ok = expect (state.busLayout.monoBusChannels == 1, "mono bus should be explicit") && ok;
        ok = expect (state.routedOneToOneChannels == 31, "32-channel source should route first 31 channels") && ok;
        ok = expect (state.monoDownmixInputChannels == 32, "mono downmix should see all source channels") && ok;
        ok = expect (state.readerCreatedOutsideCallback, "reader creation should be outside callback") && ok;
        ok = expect (state.seekResetMustRunOutsideCallback, "seek/reset should be outside callback") && ok;
        ok = expect (state.architecture.useMemoryAudioSource, "architecture should choose MemoryAudioSource for callback pull") && ok;
        ok = expect (! state.architecture.useAudioFormatReaderSource, "architecture should reject callback AudioFormatReaderSource") && ok;
        ok = expect (! state.architecture.useAudioTransportSource, "architecture should reject callback AudioTransportSource") && ok;
        ok = expect (! state.architecture.useBufferingAudioSource, "architecture should reject callback BufferingAudioSource") && ok;
        ok = expect (! state.architecture.useTimeSliceThread, "architecture should not treat TimeSliceThread as callback approval") && ok;
        ok = expect (! state.architecture.useCustomTransport, "architecture should not choose custom transport") && ok;
        ok = expect (! state.architecture.useCustomRingBuffer, "architecture should not choose custom ring buffer") && ok;
        ok = expect (state.architecture.callbackPullApproved, "MemoryAudioSource callback pull should be approved after U3 audit") && ok;
        ok = expect (state.architecture.requiresQuiescedHandoff, "source handoff should require a quiesced callback") && ok;
        ok = expect (state.architecture.rejectsFileBackedCallbackPull, "file-backed callback pull should stay rejected") && ok;
        ok = expect (state.architecture.summary.find ("MemoryAudioSource") != std::string::npos,
                     "architecture summary should name MemoryAudioSource") && ok;
    }

    {
        const auto audit = wave_relay::ui::auditPreparedSourceHandoff();

        ok = expect (audit.evaluatedAudioFormatReaderSource, "U3 audit should evaluate AudioFormatReaderSource") && ok;
        ok = expect (audit.evaluatedAudioTransportSource, "U3 audit should evaluate AudioTransportSource") && ok;
        ok = expect (audit.evaluatedBufferingAudioSource, "U3 audit should evaluate BufferingAudioSource") && ok;
        ok = expect (audit.evaluatedTimeSliceThread, "U3 audit should evaluate TimeSliceThread") && ok;
        ok = expect (audit.evaluatedMemoryAudioSource, "U3 audit should evaluate MemoryAudioSource") && ok;
        ok = expect (! audit.directFileBackedCallbackPullApproved,
                     "direct file-backed JUCE source callback pull should be rejected") && ok;
        ok = expect (audit.memoryAudioSourceCallbackPullApproved,
                     "decoded MemoryAudioSource callback pull should be approved") && ok;
        ok = expect (audit.sourceReplacementRequiresQuiescedCallback,
                     "source replacement should require a quiesced callback") && ok;
        ok = expect (audit.seekRequiresQuiescedCallback,
                     "seek should require a quiesced callback") && ok;
        ok = expect (! audit.runtimePlaybackCanUseCurrentAppHandoff,
                     "current app should not yet have runtime playback handoff wired") && ok;
        ok = expect (audit.allowsRuntimePlaybackConnection(),
                     "audit should allow U4 to implement the accepted MemoryAudioSource handoff") && ok;
        ok = expect (audit.rejectedHazards.size() >= 5,
                     "audit should record file-backed and lifetime hazards") && ok;
        ok = expect (audit.acceptedConditions.size() >= 6,
                     "audit should record accepted callback conditions") && ok;
    }

    {
        const auto state = wave_relay::ui::preparePlaybackState (validSource (33));

        ok = expect (state.isPrepared(), "33-channel source should prepare playback state") && ok;
        ok = expect (state.routedOneToOneChannels == 31, "33-channel source should route only first 31 in 1:1") && ok;
        ok = expect (state.ignoredOneToOneChannels == 2, "33-channel source should track two ignored 1:1 channels") && ok;
        ok = expect (state.monoDownmixInputChannels == 33, "mono bus should include all readable channels") && ok;
        ok = expect (! state.warnings.empty(), "33-channel source should carry warning") && ok;
    }

    {
        auto state = wave_relay::ui::preparePlaybackState (validSource (2));

        ok = expect (wave_relay::ui::requestPreparedSeek (state, 120), "valid seek should be accepted") && ok;
        ok = expect (state.status == wave_relay::ui::PreparedPlaybackStatus::seekPending, "seek should mark pending state") && ok;
        ok = expect (state.nextReadPosition == 120, "seek should store target sample") && ok;

        ok = expect (wave_relay::ui::requestPreparedSeek (state, 9999), "seek past end should be accepted and clamped") && ok;
        ok = expect (state.nextReadPosition == 511, "seek past end should clamp to last frame") && ok;

        wave_relay::ui::requestPreparedReset (state);
        ok = expect (state.status == wave_relay::ui::PreparedPlaybackStatus::resetPending, "reset should mark pending state") && ok;
        ok = expect (state.nextReadPosition == 0, "reset should seek back to start") && ok;
    }

    {
        auto state = wave_relay::ui::preparePlaybackState (validSource (2));
        ok = expect (! state.shouldRenderSilence(), "prepared state should not request silence by default") && ok;

        wave_relay::ui::markPreparedUnderrunToSilence (state);
        ok = expect (state.status == wave_relay::ui::PreparedPlaybackStatus::underrunSilence, "underrun should mark silence state") && ok;
        ok = expect (state.shouldRenderSilence(), "underrun state should request silence") && ok;
        ok = expect (state.outputSilenceOnUnderrun, "underrun policy should prefer silence") && ok;
    }

    {
        wave_relay::ui::SourceValidationResult invalid;
        const auto state = wave_relay::ui::preparePlaybackState (invalid);

        ok = expect (! state.isPrepared(), "invalid source should not prepare playback state") && ok;
        ok = expect (state.shouldRenderSilence(), "invalid state should render silence") && ok;
    }

    {
        const auto preparing = wave_relay::ui::makePreparingSnapshot (
            1,
            wave_relay::ui::SourceKind::multiMonoFolder,
            "/tmp/ch-folder");

        ok = expect (preparing.stage == wave_relay::ui::SourcePreparationStage::preparing,
                     "new source selection should create preparing state") && ok;
        ok = expect (preparing.validation.status == wave_relay::ui::SourceValidationStatus::pending,
                     "preparing state should expose pending validation") && ok;
        ok = expect (! preparing.hasTerminalResult(), "preparing state should not be terminal") && ok;
        ok = expect (preparing.isCurrent (1), "matching request id should be current") && ok;
        ok = expect (! preparing.isCurrent (2), "older request id should be stale after replacement") && ok;
        ok = expect (wave_relay::ui::formatSourcePreparationStatus (preparing).find ("Playback handoff: disconnected") != std::string::npos,
                     "preparation status should state playback is disconnected") && ok;
        ok = expect (! preparing.metadata.warnings.empty()
                         && preparing.metadata.warnings.front().find ("pending") != std::string::npos,
                     "preparing snapshot should mark metadata discovery as pending") && ok;
    }

    {
        const auto completed = wave_relay::ui::prepareSelectedSourceNow (
            2,
            wave_relay::ui::SourceKind::singleFile,
            fixtureRoot().getChildFile ("single/stereo_amplitude_48k_16bit.wav").getFullPathName().toStdString());

        ok = expect (completed.stage == wave_relay::ui::SourcePreparationStage::completed,
                     "valid selected source should complete preparation") && ok;
        ok = expect (completed.validation.isValid(), "completed preparation should contain valid source facts") && ok;
        ok = expect (completed.prepared.isPrepared(), "completed preparation should include prepared value-state") && ok;
        ok = expect (completed.decodedMemory.isDecoded(), "completed preparation should include decoded memory source") && ok;
        ok = expect (completed.decodedMemory.audio != nullptr, "decoded memory source should own an audio buffer") && ok;
        ok = expect (completed.decodedMemory.audio->getNumChannels() == 2, "decoded stereo source should keep source channels") && ok;
        ok = expect (completed.metadata.status == wave_relay::ui::MetadataSidecarStatus::missing,
                     "completed preparation should carry metadata discovery result") && ok;
        ok = expect (near (completed.decodedMemory.audio->getSample (0, 0), 0.25f),
                     "decoded stereo source should preserve channel 1 sample data") && ok;
        ok = expect (near (completed.decodedMemory.audio->getSample (1, 0), 0.125f),
                     "decoded stereo source should preserve channel 2 sample data") && ok;
        ok = expect (wave_relay::ui::formatSourcePreparationStatus (completed).find ("decoded-memory source ready, stopped") != std::string::npos,
                     "completed preparation status should expose stopped runtime handoff") && ok;
        ok = expect (completed.progressCompleted == completed.progressTotal,
                     "completed preparation should finish bounded progress") && ok;
    }

    {
        const auto tempRoot = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                  .getChildFile ("wave-relay-prep-metadata-test");
        tempRoot.deleteRecursively();
        tempRoot.createDirectory();

        const auto source = fixtureRoot().getChildFile ("single/stereo_amplitude_48k_16bit.wav");
        const auto copiedSource = tempRoot.getChildFile ("sidecar_source.wav");
        source.copyFileTo (copiedSource);
        tempRoot.getChildFile ("sidecar_source.json")
            .replaceWithText ("{\"title\":\"Prepared Metadata\",\"artist\":\"Sonic Sphere\",\"album\":\"Prepared Album\"}");

        const auto completed = wave_relay::ui::prepareSelectedSourceNow (
            6,
            wave_relay::ui::SourceKind::singleFile,
            copiedSource.getFullPathName().toStdString());

        ok = expect (completed.stage == wave_relay::ui::SourcePreparationStage::completed,
                     "valid source with sidecar should complete preparation") && ok;
        ok = expect (completed.metadata.isValid(), "completed preparation should carry valid sidecar metadata") && ok;
        ok = expect (completed.metadata.title == "Prepared Metadata",
                     "prepared snapshot should carry sidecar title") && ok;
        ok = expect (completed.metadata.album == "Prepared Album",
                     "prepared snapshot should carry sidecar album") && ok;

        tempRoot.deleteRecursively();
    }

    {
        const auto completed = wave_relay::ui::prepareSelectedSourceNow (
            5,
            wave_relay::ui::SourceKind::multiMonoFolder,
            fixtureRoot().getChildFile ("multi_mono/valid_32").getFullPathName().toStdString());

        ok = expect (completed.stage == wave_relay::ui::SourcePreparationStage::completed,
                     "valid multi-mono source should complete preparation") && ok;
        ok = expect (completed.decodedMemory.isDecoded(), "multi-mono preparation should include decoded memory source") && ok;
        ok = expect (completed.decodedMemory.audio->getNumChannels() == 32,
                     "multi-mono decoded source should preserve 32 channels") && ok;
        ok = expect (near (completed.decodedMemory.audio->getSample (0, 0), 0.05f),
                     "multi-mono decoded source should preserve CH001 data") && ok;
        ok = expect (near (completed.decodedMemory.audio->getSample (31, 0), 0.112f),
                     "multi-mono decoded source should preserve CH032 data") && ok;
    }

    {
        const auto failed = wave_relay::ui::prepareSelectedSourceNow (
            3,
            wave_relay::ui::SourceKind::singleFile,
            "/tmp/wave-relay-missing-source.wav");

        ok = expect (failed.stage == wave_relay::ui::SourcePreparationStage::failed,
                     "missing selected source should fail preparation") && ok;
        ok = expect (! failed.validation.isValid(), "failed preparation should keep invalid validation") && ok;
        ok = expect (! failed.prepared.isPrepared(), "failed preparation should not produce prepared value-state") && ok;
    }

    {
        const auto cancelled = wave_relay::ui::makeCancelledSnapshot (
            4,
            wave_relay::ui::SourceKind::singleFile,
            "/tmp/replaced.wav");

        ok = expect (cancelled.stage == wave_relay::ui::SourcePreparationStage::cancelled,
                     "cancelled snapshot should record cancellation") && ok;
        ok = expect (cancelled.hasTerminalResult(), "cancelled snapshot should be terminal") && ok;
        ok = expect (! cancelled.isCurrent (5), "cancelled old request should be ignored after replacement") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "PlaybackPreparation tests passed.\n";
    return 0;
}
