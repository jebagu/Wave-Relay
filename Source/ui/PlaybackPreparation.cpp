#include "PlaybackPreparation.h"

#include <algorithm>
#include <limits>
#include <memory>
#include <sstream>
#include <thread>

#if JUCE_MODULE_AVAILABLE_juce_events
#include <juce_events/juce_events.h>
#endif

namespace wave_relay::ui
{
namespace
{
constexpr int maxOneToOneChannels = 31;

std::unique_ptr<juce::AudioFormatManager> createFormatManager()
{
    auto manager = std::make_unique<juce::AudioFormatManager>();
    manager->registerBasicFormats();
    return manager;
}

PlaybackArchitectureChoice futureJucePlaybackArchitecture()
{
    PlaybackArchitectureChoice choice;
    choice.summary = "Accepted callback chain is a fully decoded JUCE MemoryAudioSource handed to PlaybackEngine while the callback is quiesced; file-backed JUCE reader/transport/buffering sources remain preparation-only.";
    return choice;
}
} // namespace

bool SourcePreparationSnapshot::hasTerminalResult() const noexcept
{
    return stage == SourcePreparationStage::completed
           || stage == SourcePreparationStage::failed
           || stage == SourcePreparationStage::cancelled
           || stage == SourcePreparationStage::stale;
}

bool SourcePreparationSnapshot::isCurrent (std::uint64_t currentRequestId) const noexcept
{
    return requestId != 0 && requestId == currentRequestId && stage != SourcePreparationStage::stale;
}

bool PreparedPlaybackState::isPrepared() const noexcept
{
    return status == PreparedPlaybackStatus::prepared
           || status == PreparedPlaybackStatus::seekPending
           || status == PreparedPlaybackStatus::resetPending
           || status == PreparedPlaybackStatus::underrunSilence;
}

bool PreparedPlaybackState::shouldRenderSilence() const noexcept
{
    return status == PreparedPlaybackStatus::invalid || status == PreparedPlaybackStatus::underrunSilence;
}

bool DecodedMemorySourceResult::isDecoded() const noexcept
{
    return decoded
           && audio != nullptr
           && sourceChannels > 0
           && sampleFrames > 0
           && audio->getNumChannels() >= sourceChannels;
}

bool SourceHandoffAuditResult::allowsRuntimePlaybackConnection() const noexcept
{
    return memoryAudioSourceCallbackPullApproved
           && ! directFileBackedCallbackPullApproved
           && sourceReplacementRequiresQuiescedCallback
           && seekRequiresQuiescedCallback;
}

SourceHandoffAuditResult auditPreparedSourceHandoff()
{
    SourceHandoffAuditResult audit;

    audit.rejectedHazards = {
        "AudioFormatReaderSource performs AudioFormatReader::read from its audio-block pull, so a file-backed reader can perform file I/O on the callback path.",
        "AudioTransportSource takes callbackLock from its audio-block pull and can send change messages after stream-finished checks.",
        "BufferingAudioSource queries buffer ranges under bufferRangeLock and copies under callbackLock from its audio-block pull.",
        "TimeSliceThread is suitable for non-realtime read-ahead work, but it does not make the callback side lock-free by itself.",
        "PlaybackEngine owns a raw PositionableAudioSource pointer, so source replacement and seek must not occur concurrently with renderOneToOne."
    };

    audit.acceptedConditions = {
        "Decode the selected source into a JUCE AudioBuffer outside the audio callback.",
        "Expose only a juce::MemoryAudioSource to PlaybackEngine on the callback path.",
        "Do not wrap the callback-reachable source in AudioTransportSource, BufferingAudioSource, ResamplingAudioSource, or AudioFormatReaderSource.",
        "Quiesce the audio callback before source replacement, source destruction, reset, or seek position changes.",
        "Treat sample-rate mismatch as visible not-bit-perfect status; do not add hidden SRC in this path.",
        "Render silence for missing, invalid, stopped, blocked, oversized, underrun, or end-of-source states."
    };

    audit.nextImplementationRequirements = {
        "U4 must build the decoded buffer and MemoryAudioSource lifetime owner outside the callback.",
        "U4 must add an explicit quiesced handoff around PlaybackEngine::setPreparedSource and clearPreparedSource before runtime playback is connected.",
        "U5 seek must either quiesce before setNextReadPosition or prepare a replacement source position outside the callback.",
        "Tests must prove no file-backed JUCE source is passed to PlaybackEngine."
    };

    return audit;
}

DecodedMemorySourceResult decodePreparedSourceToMemory (const SourcePreparationSnapshot& snapshot)
{
    DecodedMemorySourceResult result;
    result.sourceKind = snapshot.sourceKind;

    if (snapshot.stage != SourcePreparationStage::completed
        || ! snapshot.validation.isValid()
        || ! snapshot.prepared.isPrepared())
    {
        result.statusText = "Source must complete validation and preparation before decoded-memory handoff.";
        result.warnings.push_back ("Runtime playback handoff refused because source preparation is incomplete.");
        return result;
    }

    if (snapshot.validation.sourceChannels <= 0 || snapshot.validation.sampleFrames <= 0)
    {
        result.statusText = "Prepared source has no readable decoded shape.";
        result.warnings.push_back ("Runtime playback handoff refused because channel or frame count is invalid.");
        return result;
    }

    if (snapshot.validation.sampleFrames > static_cast<std::int64_t> (std::numeric_limits<int>::max()))
    {
        result.statusText = "Prepared source is too long for the current decoded-memory handoff.";
        result.warnings.push_back ("Runtime playback handoff refused because decoded sample count exceeds JUCE AudioBuffer limits.");
        return result;
    }

    const auto sourceChannels = snapshot.validation.sourceChannels;
    const auto sampleFrames = static_cast<int> (snapshot.validation.sampleFrames);
    result.audio = std::make_shared<juce::AudioBuffer<float>>();
    result.audio->setSize (sourceChannels, sampleFrames, false, true, true);
    result.audio->clear();

    auto manager = createFormatManager();

    if (snapshot.sourceKind == SourceKind::singleFile)
    {
        const auto reader = std::unique_ptr<juce::AudioFormatReader> (
            manager->createReaderFor (juce::File { snapshot.sourcePath }));

        if (reader == nullptr)
        {
            result.statusText = "JUCE could not reopen the source file for decoded-memory handoff.";
            result.warnings.push_back ("Runtime playback handoff refused because the selected source could not be decoded.");
            return result;
        }

        if (static_cast<int> (reader->numChannels) != sourceChannels
            || reader->lengthInSamples != snapshot.validation.sampleFrames)
        {
            result.statusText = "Decoded source facts changed between validation and handoff.";
            result.warnings.push_back ("Runtime playback handoff refused because source facts changed before decode.");
            return result;
        }

        if (! reader->read (result.audio.get(), 0, sampleFrames, 0, true, true))
        {
            result.statusText = "JUCE failed while decoding the selected source into memory.";
            result.warnings.push_back ("Runtime playback handoff refused because source decode failed.");
            return result;
        }
    }
    else
    {
        if (static_cast<int> (snapshot.validation.channelFiles.size()) != sourceChannels)
        {
            result.statusText = "Multi-mono source file list does not match validated channel count.";
            result.warnings.push_back ("Runtime playback handoff refused because multi-mono channel ownership is incomplete.");
            return result;
        }

        for (const auto& channelFile : snapshot.validation.channelFiles)
        {
            const auto channelIndex = channelFile.channelNumber - 1;

            if (channelIndex < 0 || channelIndex >= sourceChannels)
            {
                result.statusText = "Multi-mono source contains an out-of-range channel file.";
                result.warnings.push_back ("Runtime playback handoff refused because multi-mono channel order is invalid.");
                return result;
            }

            const auto reader = std::unique_ptr<juce::AudioFormatReader> (
                manager->createReaderFor (juce::File { channelFile.path }));

            if (reader == nullptr)
            {
                result.statusText = "JUCE could not reopen a multi-mono channel file for decoded-memory handoff.";
                result.warnings.push_back ("Runtime playback handoff refused because a channel file could not be decoded.");
                return result;
            }

            if (reader->numChannels != 1 || reader->lengthInSamples != snapshot.validation.sampleFrames)
            {
                result.statusText = "Multi-mono source facts changed between validation and handoff.";
                result.warnings.push_back ("Runtime playback handoff refused because multi-mono facts changed before decode.");
                return result;
            }

            float* channelData[] = { result.audio->getWritePointer (channelIndex) };

            if (! reader->read (channelData, 1, 0, sampleFrames))
            {
                result.statusText = "JUCE failed while decoding a multi-mono channel file into memory.";
                result.warnings.push_back ("Runtime playback handoff refused because a channel decode failed.");
                return result;
            }
        }
    }

    result.decoded = true;
    result.sourceChannels = sourceChannels;
    result.sampleFrames = snapshot.validation.sampleFrames;
    result.sampleRate = snapshot.validation.sampleRate;
    result.statusText = "Decoded source into memory for U3-approved runtime handoff.";
    return result;
}

PreparedPlaybackState preparePlaybackState (const SourceValidationResult& validation)
{
    PreparedPlaybackState state;
    state.sourceKind = validation.kind;
    state.architecture = futureJucePlaybackArchitecture();

    if (! validation.isValid())
    {
        state.warnings.push_back ("Source validation must pass before playback preparation.");
        return state;
    }

    state.status = PreparedPlaybackStatus::prepared;
    state.sourceChannels = validation.sourceChannels;
    state.routedOneToOneChannels = std::min (validation.sourceChannels, maxOneToOneChannels);
    state.ignoredOneToOneChannels = std::max (0, validation.sourceChannels - maxOneToOneChannels);
    state.monoDownmixInputChannels = validation.sourceChannels;
    state.sampleFrames = validation.sampleFrames;
    state.sampleRate = validation.sampleRate;
    state.bitsPerSample = validation.bitsPerSample;
    state.warnings = validation.warnings;

    if (state.ignoredOneToOneChannels > 0 && state.warnings.empty())
        state.warnings.push_back ("1:1 mode will ignore source channels above CH031.");

    return state;
}

bool requestPreparedSeek (PreparedPlaybackState& state, std::int64_t targetSample)
{
    if (! state.isPrepared() || state.sampleFrames <= 0)
        return false;

    const auto clampedTarget = std::clamp<std::int64_t> (targetSample, 0, state.sampleFrames - 1);
    state.nextReadPosition = clampedTarget;
    state.status = PreparedPlaybackStatus::seekPending;
    return true;
}

void requestPreparedReset (PreparedPlaybackState& state)
{
    if (! state.isPrepared())
        return;

    state.nextReadPosition = 0;
    state.status = PreparedPlaybackStatus::resetPending;
}

void markPreparedUnderrunToSilence (PreparedPlaybackState& state)
{
    if (! state.isPrepared())
        return;

    state.status = PreparedPlaybackStatus::underrunSilence;
}

SourcePreparationSnapshot makePreparingSnapshot (std::uint64_t requestId,
                                                 SourceKind sourceKind,
                                                 const std::string& sourcePath)
{
    SourcePreparationSnapshot snapshot;
    snapshot.requestId = requestId;
    snapshot.stage = SourcePreparationStage::preparing;
    snapshot.sourceKind = sourceKind;
    snapshot.sourcePath = sourcePath;
    snapshot.validation.status = SourceValidationStatus::pending;
    snapshot.validation.kind = sourceKind;
    snapshot.validation.summary = sourceKind == SourceKind::multiMonoFolder
                                      ? "Multi-mono folder validation is running on the background preparation path."
                                      : "Single-file validation is running on the background preparation path.";
    snapshot.metadata.status = MetadataSidecarStatus::missing;
    snapshot.metadata.format = MetadataSidecarFormat::none;
    snapshot.metadata.warnings.push_back ("Metadata sidecar discovery is pending on the background preparation path.");
    snapshot.progressCompleted = 0;
    snapshot.progressTotal = sourceKind == SourceKind::multiMonoFolder ? 2 : 1;
    snapshot.statusText = "Preparing source outside the audio callback.";
    snapshot.warnings.push_back ("Runtime source will remain stopped until Play is pressed after preparation completes.");
    return snapshot;
}

SourcePreparationSnapshot prepareSelectedSourceNow (std::uint64_t requestId,
                                                    SourceKind sourceKind,
                                                    const std::string& sourcePath)
{
    auto snapshot = makePreparingSnapshot (requestId, sourceKind, sourcePath);

    snapshot.validation = sourceKind == SourceKind::multiMonoFolder
                              ? validateMultiMonoFolder (juce::File { sourcePath })
                              : validateSingleAudioFilePath (sourcePath);
    snapshot.metadata = discoverAndReadMetadataSidecarPath (sourcePath);
    snapshot.prepared = preparePlaybackState (snapshot.validation);
    snapshot.stage = snapshot.validation.isValid() && snapshot.prepared.isPrepared()
                         ? SourcePreparationStage::completed
                         : SourcePreparationStage::failed;
    if (snapshot.stage == SourcePreparationStage::completed)
    {
        snapshot.decodedMemory = decodePreparedSourceToMemory (snapshot);

        if (! snapshot.decodedMemory.isDecoded())
        {
            snapshot.stage = SourcePreparationStage::failed;
            snapshot.statusText = snapshot.decodedMemory.statusText;
        }
    }
    snapshot.progressCompleted = snapshot.progressTotal;
    if (snapshot.statusText.empty())
    {
        snapshot.statusText = snapshot.stage == SourcePreparationStage::completed
                                  ? "Source validation, decode, and runtime-source preparation completed outside the audio callback."
                                  : "Source validation failed outside the audio callback.";
    }
    snapshot.warnings = snapshot.validation.warnings;

    if (! snapshot.prepared.warnings.empty())
        snapshot.warnings.insert (snapshot.warnings.end(), snapshot.prepared.warnings.begin(), snapshot.prepared.warnings.end());

    if (! snapshot.decodedMemory.warnings.empty())
        snapshot.warnings.insert (snapshot.warnings.end(),
                                  snapshot.decodedMemory.warnings.begin(),
                                  snapshot.decodedMemory.warnings.end());

    return snapshot;
}

SourcePreparationSnapshot makeCancelledSnapshot (std::uint64_t requestId,
                                                 SourceKind sourceKind,
                                                 const std::string& sourcePath)
{
    auto snapshot = makePreparingSnapshot (requestId, sourceKind, sourcePath);
    snapshot.stage = SourcePreparationStage::cancelled;
    snapshot.statusText = "Preparation was cancelled or replaced before completion.";
    snapshot.validation.status = SourceValidationStatus::pending;
    snapshot.validation.summary = snapshot.statusText;
    snapshot.warnings.clear();
    snapshot.warnings.push_back ("A newer source selection replaced this preparation result.");
    return snapshot;
}

std::string sourcePreparationStageName (SourcePreparationStage stage)
{
    switch (stage)
    {
        case SourcePreparationStage::idle: return "idle";
        case SourcePreparationStage::preparing: return "preparing";
        case SourcePreparationStage::completed: return "completed";
        case SourcePreparationStage::failed: return "failed";
        case SourcePreparationStage::cancelled: return "cancelled";
        case SourcePreparationStage::stale: return "stale";
    }

    return "unknown";
}

std::string formatSourcePreparationStatus (const SourcePreparationSnapshot& snapshot)
{
    std::ostringstream output;
    output << "Preparation: " << sourcePreparationStageName (snapshot.stage);
    output << "\nRequest: " << snapshot.requestId;
    output << "\nProgress: " << snapshot.progressCompleted << "/" << snapshot.progressTotal;
    output << "\nStatus: " << snapshot.statusText;
    output << "\nPlayback handoff: "
           << (snapshot.decodedMemory.isDecoded() ? "decoded-memory source ready, stopped" : "disconnected");
    return output.str();
}

BackgroundSourcePreparationCoordinator::BackgroundSourcePreparationCoordinator()
    : latestRequestId (std::make_shared<std::atomic<std::uint64_t>> (0))
{
}

BackgroundSourcePreparationCoordinator::~BackgroundSourcePreparationCoordinator()
{
    latestRequestId->fetch_add (1, std::memory_order_relaxed);
}

SourcePreparationSnapshot BackgroundSourcePreparationCoordinator::beginSingleFilePreparation (const std::string& sourcePath,
                                                                                              CompletionCallback callback)
{
    return beginPreparation (SourceKind::singleFile, sourcePath, std::move (callback));
}

SourcePreparationSnapshot BackgroundSourcePreparationCoordinator::beginMultiMonoFolderPreparation (const std::string& sourcePath,
                                                                                                   CompletionCallback callback)
{
    return beginPreparation (SourceKind::multiMonoFolder, sourcePath, std::move (callback));
}

SourcePreparationSnapshot BackgroundSourcePreparationCoordinator::cancelCurrent()
{
    const auto requestId = latestRequestId->fetch_add (1, std::memory_order_relaxed) + 1;
    return makeCancelledSnapshot (requestId, SourceKind::singleFile, {});
}

std::uint64_t BackgroundSourcePreparationCoordinator::currentRequestId() const noexcept
{
    return latestRequestId->load (std::memory_order_relaxed);
}

SourcePreparationSnapshot BackgroundSourcePreparationCoordinator::beginPreparation (SourceKind sourceKind,
                                                                                   const std::string& sourcePath,
                                                                                   CompletionCallback callback)
{
    const auto requestId = latestRequestId->fetch_add (1, std::memory_order_relaxed) + 1;
    auto preparing = makePreparingSnapshot (requestId, sourceKind, sourcePath);
    const auto requestState = latestRequestId;

    auto startWorker = [requestState, requestId, sourceKind, sourcePath, initialCallback = std::move (callback)]() mutable
    {
        std::thread ([requestState, requestId, sourceKind, sourcePath, workerCallback = std::move (initialCallback)]() mutable
                     {
                         auto completed = prepareSelectedSourceNow (requestId, sourceKind, sourcePath);

                         if (requestState->load (std::memory_order_relaxed) != requestId)
                         {
                             completed.stage = SourcePreparationStage::stale;
                             completed.statusText = "A newer source selection replaced this result before UI publication.";
                         }

                         if (! completed.isCurrent (requestState->load (std::memory_order_relaxed)))
                             return;

                         #if JUCE_MODULE_AVAILABLE_juce_events
                         juce::MessageManager::callAsync ([uiCallback = std::move (workerCallback), completed]() mutable
                                                          {
                                                              uiCallback (completed);
                                                          });
                         #else
                         workerCallback (completed);
                         #endif
                     }).detach();
    };

    #if JUCE_MODULE_AVAILABLE_juce_events
    juce::MessageManager::callAsync (std::move (startWorker));
    #else
    startWorker();
    #endif

    return preparing;
}
} // namespace wave_relay::ui
