#pragma once

#include <juce_core/juce_core.h>

#include <string>
#include <vector>

namespace wave_relay::ui
{
enum class MetadataSidecarStatus
{
    missing,
    valid,
    invalid,
    unsupported
};

enum class MetadataSidecarFormat
{
    none,
    json,
    xml,
    yaml,
    unsupported
};

struct MetadataChannelLabel final
{
    int channelNumber = 0;
    std::string label;
};

struct MetadataSidecarResult final
{
    MetadataSidecarStatus status = MetadataSidecarStatus::missing;
    MetadataSidecarFormat format = MetadataSidecarFormat::none;
    std::string path;
    std::string title;
    std::string artist;
    std::string album;
    std::string notes;
    std::string albumArtPath;
    int declaredChannels = 0;
    int unknownFieldCount = 0;
    bool albumArtExists = false;
    std::vector<MetadataChannelLabel> channelLabels;
    std::vector<std::string> warnings;

    bool isValid() const noexcept { return status == MetadataSidecarStatus::valid; }
};

MetadataSidecarResult readMetadataSidecar (const juce::File& sidecarFile);
MetadataSidecarResult discoverAndReadMetadataSidecar (const juce::File& source);
MetadataSidecarResult discoverAndReadMetadataSidecarPath (const std::string& sourcePath);
std::string formatMetadataSidecarSummary (const MetadataSidecarResult& result);
} // namespace wave_relay::ui
