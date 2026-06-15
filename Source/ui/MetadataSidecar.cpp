#include "MetadataSidecar.h"

#include <algorithm>
#include <cctype>
#include <set>

namespace wave_relay::ui
{
namespace
{
MetadataSidecarFormat formatForFile (const juce::File& file)
{
    const auto extension = file.getFileExtension().toLowerCase();

    if (extension == ".json")
        return MetadataSidecarFormat::json;

    if (extension == ".xml")
        return MetadataSidecarFormat::xml;

    if (extension == ".yaml" || extension == ".yml")
        return MetadataSidecarFormat::yaml;

    return MetadataSidecarFormat::unsupported;
}

std::string formatName (MetadataSidecarFormat format)
{
    switch (format)
    {
        case MetadataSidecarFormat::json: return "JSON";
        case MetadataSidecarFormat::xml: return "XML";
        case MetadataSidecarFormat::yaml: return "YAML";
        case MetadataSidecarFormat::unsupported: return "unsupported";
        case MetadataSidecarFormat::none: break;
    }

    return "none";
}

std::string trimmedStdString (juce::String text)
{
    return text.trim().toStdString();
}

bool isKnownKey (const juce::String& key)
{
    return key == "title"
        || key == "artist"
        || key == "album"
        || key == "notes"
        || key == "channels"
        || key == "album_art"
        || key == "albumArt"
        || key == "channel_labels"
        || key == "channelLabels";
}

void resolveAlbumArtReference (MetadataSidecarResult& result, const juce::File& sidecarFile)
{
    if (result.albumArtPath.empty())
        return;

    const auto artFile = sidecarFile.getSiblingFile (juce::String (result.albumArtPath));
    result.albumArtExists = artFile.existsAsFile();

    if (! result.albumArtExists)
        result.warnings.push_back ("Album art path is display-only and the referenced file is missing; using placeholder.");
}

void applyScalarField (MetadataSidecarResult& result, const juce::String& key, const juce::String& value)
{
    const auto trimmed = trimmedStdString (value);

    if (key == "title")
        result.title = trimmed;
    else if (key == "artist")
        result.artist = trimmed;
    else if (key == "album")
        result.album = trimmed;
    else if (key == "notes")
        result.notes = trimmed;
    else if (key == "album_art" || key == "albumArt")
        result.albumArtPath = trimmed;
    else if (key == "channels")
        result.declaredChannels = std::max (0, value.getIntValue());
}

int parseChannelNumberText (juce::String text)
{
    text = text.trim();

    if (text.startsWithIgnoreCase ("CH"))
        text = text.substring (2);

    auto channelNumber = 0;
    for (auto i = 0; i < text.length(); ++i)
    {
        const auto c = text[i];
        if (c < '0' || c > '9')
            return 0;

        channelNumber = (channelNumber * 10) + (c - '0');
    }

    return channelNumber;
}

void addChannelLabel (MetadataSidecarResult& result, int channelNumber, juce::String label)
{
    label = label.trim();

    if (channelNumber <= 0 || label.isEmpty())
        return;

    result.channelLabels.push_back ({ channelNumber, label.toStdString() });
}

void applyJsonChannelLabels (MetadataSidecarResult& result, const juce::var& value)
{
    if (auto* object = value.getDynamicObject())
    {
        for (const auto& namedValue : object->getProperties())
            addChannelLabel (result,
                             parseChannelNumberText (namedValue.name.toString()),
                             namedValue.value.toString());
    }
    else if (auto* labels = value.getArray())
    {
        for (const auto& item : *labels)
        {
            if (auto* labelObject = item.getDynamicObject())
            {
                const auto channel = static_cast<int> (labelObject->getProperty ("channel"));
                const auto label = labelObject->getProperty ("label").toString();
                addChannelLabel (result, channel, label);
            }
        }
    }
}

MetadataSidecarResult invalidSidecar (const juce::File& file, MetadataSidecarFormat format, std::string warning)
{
    MetadataSidecarResult result;
    result.status = MetadataSidecarStatus::invalid;
    result.format = format;
    result.path = file.getFullPathName().toStdString();
    result.warnings.push_back (std::move (warning));
    return result;
}

MetadataSidecarResult parseJsonSidecar (const juce::File& file)
{
    auto parsed = juce::var();
    const auto parseResult = juce::JSON::parse (file.loadFileAsString(), parsed);

    if (parseResult.failed() || ! parsed.isObject())
        return invalidSidecar (file, MetadataSidecarFormat::json, "Invalid JSON metadata sidecar; playback routing is unchanged.");

    MetadataSidecarResult result;
    result.status = MetadataSidecarStatus::valid;
    result.format = MetadataSidecarFormat::json;
    result.path = file.getFullPathName().toStdString();

    if (auto* object = parsed.getDynamicObject())
    {
        for (const auto& namedValue : object->getProperties())
        {
            const auto key = namedValue.name.toString();

            if (key == "channel_labels" || key == "channelLabels")
                applyJsonChannelLabels (result, namedValue.value);
            else
                applyScalarField (result, key, namedValue.value.toString());

            if (! isKnownKey (key))
                ++result.unknownFieldCount;
        }
    }

    resolveAlbumArtReference (result, file);
    return result;
}

juce::String childText (const juce::XmlElement& root, const char* tagName)
{
    if (const auto* child = root.getChildByName (tagName))
        return child->getAllSubText().trim();

    return {};
}

MetadataSidecarResult parseXmlSidecar (const juce::File& file)
{
    const auto root = juce::XmlDocument::parse (file);

    if (root == nullptr)
        return invalidSidecar (file, MetadataSidecarFormat::xml, "Invalid XML metadata sidecar; playback routing is unchanged.");

    MetadataSidecarResult result;
    result.status = MetadataSidecarStatus::valid;
    result.format = MetadataSidecarFormat::xml;
    result.path = file.getFullPathName().toStdString();

    result.title = trimmedStdString (childText (*root, "title"));
    result.artist = trimmedStdString (childText (*root, "artist"));
    result.album = trimmedStdString (childText (*root, "album"));
    result.notes = trimmedStdString (childText (*root, "notes"));
    result.albumArtPath = trimmedStdString (childText (*root, "albumArt"));
    result.declaredChannels = std::max (0, childText (*root, "channels").getIntValue());

    static const std::set<std::string> knownTags {
        "title", "artist", "album", "channels", "albumArt", "notes", "channelLabels", "channel"
    };

    for (const auto* child : root->getChildIterator())
    {
        const auto tag = child->getTagName().toStdString();

        if (tag == "channelLabels")
        {
            for (const auto* labelNode : child->getChildIterator())
            {
                if (labelNode->hasTagName ("channel"))
                    addChannelLabel (result,
                                     labelNode->getStringAttribute ("number").getIntValue(),
                                     labelNode->getAllSubText());
            }
        }
        else if (knownTags.find (tag) == knownTags.end())
        {
            ++result.unknownFieldCount;
        }
    }

    resolveAlbumArtReference (result, file);
    return result;
}

MetadataSidecarResult parseYamlSidecar (const juce::File& file)
{
    MetadataSidecarResult result;
    result.status = MetadataSidecarStatus::valid;
    result.format = MetadataSidecarFormat::yaml;
    result.path = file.getFullPathName().toStdString();

    const auto lines = juce::StringArray::fromLines (file.loadFileAsString());

    for (const auto& rawLine : lines)
    {
        const auto line = rawLine.trim();

        if (line.isEmpty() || line.startsWithChar ('#'))
            continue;

        const auto separator = line.indexOfChar (':');

        if (separator <= 0)
            return invalidSidecar (file, MetadataSidecarFormat::yaml, "Invalid YAML metadata sidecar; playback routing is unchanged.");

        const auto key = line.substring (0, separator).trim();
        auto value = line.substring (separator + 1).trim();

        if ((value.startsWithChar ('"') && value.endsWithChar ('"'))
            || (value.startsWithChar ('\'') && value.endsWithChar ('\'')))
            value = value.substring (1, value.length() - 1);

        if (key.startsWithIgnoreCase ("channel_label_"))
            addChannelLabel (result, parseChannelNumberText (key.fromLastOccurrenceOf ("_", false, false)), value);
        else
            applyScalarField (result, key, value);

        if (! isKnownKey (key) && ! key.startsWithIgnoreCase ("channel_label_"))
            ++result.unknownFieldCount;
    }

    resolveAlbumArtReference (result, file);
    return result;
}

juce::File sidecarCandidateForSource (const juce::File& source, const juce::String& extension)
{
    if (source.isDirectory())
        return source.getChildFile ("metadata" + extension);

    return source.getSiblingFile (source.getFileNameWithoutExtension() + extension);
}
} // namespace

MetadataSidecarResult readMetadataSidecar (const juce::File& sidecarFile)
{
    const auto format = formatForFile (sidecarFile);

    if (! sidecarFile.existsAsFile())
    {
        MetadataSidecarResult result;
        result.status = MetadataSidecarStatus::missing;
        result.format = format == MetadataSidecarFormat::unsupported ? MetadataSidecarFormat::none : format;
        result.path = sidecarFile.getFullPathName().toStdString();
        result.warnings.push_back ("No metadata sidecar found; playback routing is unchanged.");
        return result;
    }

    switch (format)
    {
        case MetadataSidecarFormat::json: return parseJsonSidecar (sidecarFile);
        case MetadataSidecarFormat::xml: return parseXmlSidecar (sidecarFile);
        case MetadataSidecarFormat::yaml: return parseYamlSidecar (sidecarFile);
        case MetadataSidecarFormat::unsupported:
        case MetadataSidecarFormat::none:
            break;
    }

    MetadataSidecarResult result;
    result.status = MetadataSidecarStatus::unsupported;
    result.format = MetadataSidecarFormat::unsupported;
    result.path = sidecarFile.getFullPathName().toStdString();
    result.warnings.push_back ("Unsupported metadata sidecar extension; playback routing is unchanged.");
    return result;
}

MetadataSidecarResult discoverAndReadMetadataSidecar (const juce::File& source)
{
    const char* const extensions[] = { ".json", ".xml", ".yaml", ".yml" };

    for (const auto* extension : extensions)
    {
        const auto candidate = sidecarCandidateForSource (source, extension);

        if (candidate.existsAsFile())
            return readMetadataSidecar (candidate);
    }

    auto result = readMetadataSidecar (sidecarCandidateForSource (source, ".json"));
    result.format = MetadataSidecarFormat::none;
    return result;
}

MetadataSidecarResult discoverAndReadMetadataSidecarPath (const std::string& sourcePath)
{
    return discoverAndReadMetadataSidecar (juce::File { juce::String (sourcePath) });
}

std::string formatMetadataSidecarSummary (const MetadataSidecarResult& result)
{
    if (result.status == MetadataSidecarStatus::missing)
        return "Metadata: no sidecar loaded. Playback routing is unchanged.";

    if (result.status == MetadataSidecarStatus::unsupported)
        return "Metadata: unsupported sidecar. Playback routing is unchanged.";

    if (result.status == MetadataSidecarStatus::invalid)
        return "Metadata: invalid " + formatName (result.format) + " sidecar. Playback routing is unchanged.";

    auto summary = std::string ("Metadata: ") + formatName (result.format) + " sidecar loaded";

    if (! result.title.empty())
        summary += "\nTitle: " + result.title;

    if (! result.artist.empty())
        summary += "\nArtist: " + result.artist;

    if (! result.album.empty())
        summary += "\nAlbum: " + result.album;

    if (result.declaredChannels > 0)
        summary += "\nDeclared channels: " + std::to_string (result.declaredChannels) + " (display-only)";

    if (! result.channelLabels.empty())
        summary += "\nChannel labels: " + std::to_string (result.channelLabels.size()) + " display-only";

    if (! result.albumArtPath.empty())
    {
        summary += "\nAlbum art: ";
        summary += result.albumArtExists ? result.albumArtPath : "placeholder (" + result.albumArtPath + ")";
    }

    if (! result.notes.empty())
        summary += "\nNotes: " + result.notes;

    if (result.unknownFieldCount > 0)
        summary += "\nUnknown fields ignored: " + std::to_string (result.unknownFieldCount);

    if (! result.warnings.empty())
        summary += "\nWarning: " + result.warnings.front();

    summary += "\nSidecar data is read-only and never changes 1:1 routing.";
    return summary;
}
} // namespace wave_relay::ui
