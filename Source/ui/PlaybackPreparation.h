#pragma once

#include "MetadataSidecar.h"
#include "SourceValidation.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace wave_relay::ui
{
enum class PreparedPlaybackStatus
{
    invalid,
    prepared,
    seekPending,
    resetPending,
    underrunSilence
};

struct PlaybackBusLayout final
{
    int programBusChannels = 31;
    int monoBusChannels = 1;
    int maxOneToOneSourceChannels = 31;
};

struct PlaybackArchitectureChoice final
{
    bool useMemoryAudioSource = true;
    bool useAudioFormatReaderSource = false;
    bool useAudioTransportSource = false;
    bool useBufferingAudioSource = false;
    bool useTimeSliceThread = false;
    bool useCustomTransport = false;
    bool useCustomRingBuffer = false;
    bool callbackPullApproved = true;
    bool requiresQuiescedHandoff = true;
    bool rejectsFileBackedCallbackPull = true;
    int readAheadBufferSamples = 32768;
    std::string summary;
};

struct SourceHandoffAuditResult final
{
    bool evaluatedAudioFormatReaderSource = true;
    bool evaluatedAudioTransportSource = true;
    bool evaluatedBufferingAudioSource = true;
    bool evaluatedTimeSliceThread = true;
    bool evaluatedMemoryAudioSource = true;
    bool directFileBackedCallbackPullApproved = false;
    bool memoryAudioSourceCallbackPullApproved = true;
    bool sourceReplacementRequiresQuiescedCallback = true;
    bool seekRequiresQuiescedCallback = true;
    bool runtimePlaybackCanUseCurrentAppHandoff = false;
    std::vector<std::string> rejectedHazards;
    std::vector<std::string> acceptedConditions;
    std::vector<std::string> nextImplementationRequirements;

    bool allowsRuntimePlaybackConnection() const noexcept;
};

struct DecodedMemorySourceResult final
{
    bool decoded = false;
    SourceKind sourceKind = SourceKind::singleFile;
    int sourceChannels = 0;
    std::int64_t sampleFrames = 0;
    double sampleRate = 0.0;
    std::shared_ptr<juce::AudioBuffer<float>> audio;
    std::string statusText;
    std::vector<std::string> warnings;

    bool isDecoded() const noexcept;
};

struct PreparedPlaybackState final
{
    PreparedPlaybackStatus status = PreparedPlaybackStatus::invalid;
    SourceKind sourceKind = SourceKind::singleFile;
    PlaybackBusLayout busLayout;
    PlaybackArchitectureChoice architecture;
    int sourceChannels = 0;
    int routedOneToOneChannels = 0;
    int ignoredOneToOneChannels = 0;
    int monoDownmixInputChannels = 0;
    std::int64_t sampleFrames = 0;
    std::int64_t nextReadPosition = 0;
    double sampleRate = 0.0;
    int bitsPerSample = 0;
    bool readerCreatedOutsideCallback = true;
    bool seekResetMustRunOutsideCallback = true;
    bool outputSilenceOnUnderrun = true;
    std::vector<std::string> warnings;

    bool isPrepared() const noexcept;
    bool shouldRenderSilence() const noexcept;
};

enum class SourcePreparationStage
{
    idle,
    preparing,
    completed,
    failed,
    cancelled,
    stale
};

struct SourcePreparationSnapshot final
{
    std::uint64_t requestId = 0;
    SourcePreparationStage stage = SourcePreparationStage::idle;
    SourceKind sourceKind = SourceKind::singleFile;
    std::string sourcePath;
    SourceValidationResult validation;
    PreparedPlaybackState prepared;
    DecodedMemorySourceResult decodedMemory;
    MetadataSidecarResult metadata;
    int progressCompleted = 0;
    int progressTotal = 1;
    std::string statusText;
    std::vector<std::string> warnings;

    bool hasTerminalResult() const noexcept;
    bool isCurrent (std::uint64_t currentRequestId) const noexcept;
};

PreparedPlaybackState preparePlaybackState (const SourceValidationResult& validation);
SourceHandoffAuditResult auditPreparedSourceHandoff();
DecodedMemorySourceResult decodePreparedSourceToMemory (const SourcePreparationSnapshot& snapshot);
bool requestPreparedSeek (PreparedPlaybackState& state, std::int64_t targetSample);
void requestPreparedReset (PreparedPlaybackState& state);
void markPreparedUnderrunToSilence (PreparedPlaybackState& state);
SourcePreparationSnapshot makePreparingSnapshot (std::uint64_t requestId,
                                                 SourceKind sourceKind,
                                                 const std::string& sourcePath);
SourcePreparationSnapshot prepareSelectedSourceNow (std::uint64_t requestId,
                                                    SourceKind sourceKind,
                                                    const std::string& sourcePath);
SourcePreparationSnapshot makeCancelledSnapshot (std::uint64_t requestId,
                                                 SourceKind sourceKind,
                                                 const std::string& sourcePath);
std::string sourcePreparationStageName (SourcePreparationStage stage);
std::string formatSourcePreparationStatus (const SourcePreparationSnapshot& snapshot);

class BackgroundSourcePreparationCoordinator final
{
public:
    using CompletionCallback = std::function<void (SourcePreparationSnapshot)>;

    BackgroundSourcePreparationCoordinator();
    ~BackgroundSourcePreparationCoordinator();

    SourcePreparationSnapshot beginSingleFilePreparation (const std::string& sourcePath,
                                                          CompletionCallback callback);
    SourcePreparationSnapshot beginMultiMonoFolderPreparation (const std::string& sourcePath,
                                                               CompletionCallback callback);
    SourcePreparationSnapshot cancelCurrent();
    std::uint64_t currentRequestId() const noexcept;

private:
    SourcePreparationSnapshot beginPreparation (SourceKind sourceKind,
                                                const std::string& sourcePath,
                                                CompletionCallback callback);

    std::shared_ptr<std::atomic<std::uint64_t>> latestRequestId;
};
} // namespace wave_relay::ui
