#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#if JUCE_MODULE_AVAILABLE_juce_gui_basics
#include <juce_gui_basics/juce_gui_basics.h>
#endif

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace wave_relay::ui
{
enum class SourceValidationStatus
{
    pending,
    valid,
    invalid
};

enum class SourceKind
{
    singleFile,
    multiMonoFolder
};

struct SourceChannelFile final
{
    int channelNumber = 0;
    std::string path;
};

struct SourceValidationResult final
{
    SourceValidationStatus status = SourceValidationStatus::invalid;
    SourceKind kind = SourceKind::singleFile;
    int sourceChannels = 0;
    int routedOneToOneChannels = 0;
    int ignoredOneToOneChannels = 0;
    std::int64_t sampleFrames = 0;
    double sampleRate = 0.0;
    int bitsPerSample = 0;
    std::string summary;
    std::vector<std::string> warnings;
    std::vector<SourceChannelFile> channelFiles;

    bool isValid() const noexcept { return status == SourceValidationStatus::valid; }
};

SourceValidationResult validateSingleAudioFile (const juce::File& file);
SourceValidationResult validateMultiMonoFolder (const juce::File& folder);
SourceValidationResult makeDeferredMultiMonoFolderSelection (const juce::File& folder);
SourceValidationResult validateSingleAudioFilePath (const std::string& path);
SourceValidationResult makeDeferredMultiMonoFolderSelectionPath (const std::string& path);
std::string sourceKindName (SourceKind kind);
std::string sourceValidationStatusName (SourceValidationStatus status);
std::string sourceFormatCategory (int bitsPerSample);
std::string formatSourceValidationSummary (const SourceValidationResult& result,
                                           const std::string& selectedPath);

#if JUCE_MODULE_AVAILABLE_juce_gui_basics
class SourceOpenCoordinator final
{
public:
    using SelectionCallback = std::function<void (const std::string&)>;

    void chooseSingleAudioFile (SelectionCallback callback);
    void chooseMultiMonoFolder (SelectionCallback callback);

private:
    std::unique_ptr<juce::FileChooser> activeChooser;
};
#endif
} // namespace wave_relay::ui
