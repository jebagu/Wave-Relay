#include "SourceValidation.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <sstream>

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

SourceValidationResult invalidResult (SourceKind kind, std::string summary)
{
    SourceValidationResult result;
    result.kind = kind;
    result.summary = std::move (summary);
    return result;
}

bool hasReadableAudioExtension (const juce::File& file)
{
    const auto extension = file.getFileExtension().toLowerCase();
    return extension == ".wav" || extension == ".wave" || extension == ".bwf"
           || extension == ".rf64" || extension == ".bw64";
}

int parseChannelNumber (const juce::File& file)
{
    const auto stem = file.getFileNameWithoutExtension().toUpperCase();
    auto parsedChannel = 0;
    auto matches = 0;

    for (auto i = 0; i <= stem.length() - 5; ++i)
    {
        if (stem[i] != 'C' || stem[i + 1] != 'H')
            continue;

        auto number = 0;
        auto validDigits = true;

        for (auto digit = i + 2; digit < i + 5; ++digit)
        {
            const auto c = stem[digit];
            if (c < '0' || c > '9')
            {
                validDigits = false;
                break;
            }

            number = (number * 10) + (c - '0');
        }

        if (! validDigits)
            continue;

        ++matches;
        parsedChannel = number;
    }

    return matches == 1 ? parsedChannel : 0;
}

std::unique_ptr<juce::AudioFormatReader> createReaderForFile (juce::AudioFormatManager& manager,
                                                              const juce::File& file)
{
    return std::unique_ptr<juce::AudioFormatReader> (manager.createReaderFor (file));
}

void populateSingleReaderFacts (SourceValidationResult& result, const juce::AudioFormatReader& reader)
{
    result.sourceChannels = static_cast<int> (reader.numChannels);
    result.routedOneToOneChannels = std::min (result.sourceChannels, maxOneToOneChannels);
    result.ignoredOneToOneChannels = std::max (0, result.sourceChannels - maxOneToOneChannels);
    result.sampleFrames = reader.lengthInSamples;
    result.sampleRate = reader.sampleRate;
    result.bitsPerSample = static_cast<int> (reader.bitsPerSample);

    if (result.ignoredOneToOneChannels > 0)
        result.warnings.push_back ("1:1 mode will ignore source channels above CH031.");
}

SourceValidationResult validResult (SourceKind kind)
{
    SourceValidationResult result;
    result.kind = kind;
    result.status = SourceValidationStatus::valid;
    return result;
}
} // namespace

std::string sourceKindName (SourceKind kind)
{
    return kind == SourceKind::multiMonoFolder ? "multi-mono folder" : "single file";
}

std::string sourceValidationStatusName (SourceValidationStatus status)
{
    switch (status)
    {
        case SourceValidationStatus::pending: return "pending";
        case SourceValidationStatus::valid: return "valid";
        case SourceValidationStatus::invalid: return "invalid";
    }

    return "unknown";
}

std::string sourceFormatCategory (int bitsPerSample)
{
    if (bitsPerSample == 0)
        return "unknown";

    if (bitsPerSample == 16)
        return "16-bit PCM";

    if (bitsPerSample == 24)
        return "24-bit PCM";

    if (bitsPerSample == 32)
        return "32-bit WAV-family";

    std::ostringstream output;
    output << bitsPerSample << "-bit WAV-family";
    return output.str();
}

std::string formatSourceValidationSummary (const SourceValidationResult& result,
                                           const std::string& selectedPath)
{
    std::ostringstream output;
    output << "Source: " << (selectedPath.empty() ? "none" : selectedPath);
    output << "\nType: " << sourceKindName (result.kind);
    output << "\nValidation: " << sourceValidationStatusName (result.status);
    output << "\nSummary: " << result.summary;
    output << "\nChannels: " << result.sourceChannels
           << " source, " << result.routedOneToOneChannels
           << " 1:1 routed, " << result.ignoredOneToOneChannels
           << " ignored above CH031";
    output << "\nMono inclusion: " << result.sourceChannels << " channel(s)";
    output << "\nSample rate: " << (result.sampleRate > 0.0 ? std::to_string (static_cast<int> (std::round (result.sampleRate))) + " Hz" : "unknown");
    output << "\nBit depth/category: " << result.bitsPerSample << " / " << sourceFormatCategory (result.bitsPerSample);
    output << "\nFrames: " << result.sampleFrames;

    if (! result.warnings.empty())
    {
        output << "\nWarnings:";

        for (const auto& warning : result.warnings)
            output << "\n- " << warning;
    }

    return output.str();
}

SourceValidationResult validateSingleAudioFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return invalidResult (SourceKind::singleFile, "Source file does not exist.");

    if (! hasReadableAudioExtension (file))
        return invalidResult (SourceKind::singleFile, "Source file is not a WAV-family file.");

    auto manager = createFormatManager();
    const auto reader = createReaderForFile (*manager, file);

    if (reader == nullptr)
        return invalidResult (SourceKind::singleFile, "JUCE could not create an audio reader for the source file.");

    auto result = validResult (SourceKind::singleFile);
    populateSingleReaderFacts (result, *reader);

    if (result.sourceChannels <= 0)
        return invalidResult (SourceKind::singleFile, "Source file has no readable channels.");

    if (result.sampleFrames <= 0)
        return invalidResult (SourceKind::singleFile, "Source file has no readable sample frames.");

    result.summary = "Single WAV-family source validated.";
    return result;
}

SourceValidationResult validateMultiMonoFolder (const juce::File& folder)
{
    if (! folder.isDirectory())
        return invalidResult (SourceKind::multiMonoFolder, "Source folder does not exist.");

    juce::Array<juce::File> files;
    folder.findChildFiles (files, juce::File::findFiles, false);

    std::map<int, juce::File> orderedFiles;

    for (const auto& file : files)
    {
        if (! hasReadableAudioExtension (file))
            continue;

        const auto channelNumber = parseChannelNumber (file);
        if (channelNumber <= 0)
            return invalidResult (SourceKind::multiMonoFolder,
                                  "Multi-mono files must contain exactly one unambiguous CH### token in each WAV-family filename.");

        if (orderedFiles.find (channelNumber) != orderedFiles.end())
            return invalidResult (SourceKind::multiMonoFolder,
                                  "Multi-mono folder contains duplicate channel numbers.");

        orderedFiles.emplace (channelNumber, file);
    }

    if (orderedFiles.empty())
        return invalidResult (SourceKind::multiMonoFolder, "Multi-mono folder contains no WAV-family files.");

    auto expectedChannel = 1;
    for (const auto& [channelNumber, file] : orderedFiles)
    {
        juce::ignoreUnused (file);

        if (channelNumber != expectedChannel)
            return invalidResult (SourceKind::multiMonoFolder,
                                  "Multi-mono channel files must be contiguous starting at CH001.");

        ++expectedChannel;
    }

    auto manager = createFormatManager();
    auto result = validResult (SourceKind::multiMonoFolder);

    std::int64_t expectedFrames = -1;
    double expectedSampleRate = 0.0;
    int expectedBitsPerSample = 0;

    for (const auto& [channelNumber, file] : orderedFiles)
    {
        const auto reader = createReaderForFile (*manager, file);

        if (reader == nullptr)
            return invalidResult (SourceKind::multiMonoFolder,
                                  "JUCE could not create an audio reader for a multi-mono file.");

        if (reader->numChannels != 1)
            return invalidResult (SourceKind::multiMonoFolder,
                                  "Multi-mono files must each contain exactly one channel.");

        if (reader->lengthInSamples <= 0)
            return invalidResult (SourceKind::multiMonoFolder,
                                  "Multi-mono files must contain readable sample frames.");

        const auto bitsPerSample = static_cast<int> (reader->bitsPerSample);

        if (expectedFrames < 0)
        {
            expectedFrames = reader->lengthInSamples;
            expectedSampleRate = reader->sampleRate;
            expectedBitsPerSample = bitsPerSample;
        }
        else
        {
            if (reader->lengthInSamples != expectedFrames)
                return invalidResult (SourceKind::multiMonoFolder,
                                      "Multi-mono files must have matching sample counts.");

            if (bitsPerSample != expectedBitsPerSample)
                return invalidResult (SourceKind::multiMonoFolder,
                                      "Multi-mono files must have matching bit depths.");

            if (std::abs (reader->sampleRate - expectedSampleRate) > 0.5)
                return invalidResult (SourceKind::multiMonoFolder,
                                      "Multi-mono files must have matching sample rates until SRC alignment is implemented.");
        }

        result.channelFiles.push_back ({ channelNumber, file.getFullPathName().toStdString() });
    }

    result.sourceChannels = static_cast<int> (orderedFiles.size());
    result.routedOneToOneChannels = std::min (result.sourceChannels, maxOneToOneChannels);
    result.ignoredOneToOneChannels = std::max (0, result.sourceChannels - maxOneToOneChannels);
    result.sampleFrames = expectedFrames;
    result.sampleRate = expectedSampleRate;
    result.bitsPerSample = expectedBitsPerSample;
    result.summary = "Multi-mono WAV-family source validated.";

    if (result.ignoredOneToOneChannels > 0)
        result.warnings.push_back ("1:1 mode will ignore source channels above CH031.");

    return result;
}

SourceValidationResult makeDeferredMultiMonoFolderSelection (const juce::File& folder)
{
    auto result = invalidResult (SourceKind::multiMonoFolder,
                                 "Multi-mono folder selected. Broad folder validation is deferred to the U2 background preparation path.");
    result.status = SourceValidationStatus::pending;

    if (! folder.isDirectory())
    {
        result.status = SourceValidationStatus::invalid;
        result.summary = "Source folder does not exist.";
        return result;
    }

    result.warnings.push_back ("Folder scan and CH### validation are deferred until background progress/cancel ownership exists.");
    return result;
}

SourceValidationResult validateSingleAudioFilePath (const std::string& path)
{
    return validateSingleAudioFile (juce::File { path });
}

SourceValidationResult makeDeferredMultiMonoFolderSelectionPath (const std::string& path)
{
    return makeDeferredMultiMonoFolderSelection (juce::File { path });
}

#if JUCE_MODULE_AVAILABLE_juce_gui_basics
void SourceOpenCoordinator::chooseSingleAudioFile (SelectionCallback callback)
{
    activeChooser = std::make_unique<juce::FileChooser> ("Open a WAV-family source",
                                                         juce::File {},
                                                         juce::String { "*.wav;*.wave;*.bwf;*.rf64;*.bw64" });
    activeChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                [callback = std::move (callback)] (const juce::FileChooser& chooser)
                                {
                                    callback (chooser.getResult().getFullPathName().toStdString());
                                });
}

void SourceOpenCoordinator::chooseMultiMonoFolder (SelectionCallback callback)
{
    activeChooser = std::make_unique<juce::FileChooser> ("Open a deterministic CH### multi-mono folder",
                                                         juce::File {},
                                                         juce::String {});
    activeChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                [callback = std::move (callback)] (const juce::FileChooser& chooser)
                                {
                                    callback (chooser.getResult().getFullPathName().toStdString());
                                });
}
#endif
} // namespace wave_relay::ui
