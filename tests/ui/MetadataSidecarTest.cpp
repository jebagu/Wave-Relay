#include "../../Source/ui/MetadataSidecar.h"
#include "../../Source/ui/PlaybackPreparation.h"

#include <fstream>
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

juce::File fixtureRootFromArgs (int argc, char** argv)
{
    if (argc > 1)
        return juce::File { argv[1] }.getChildFile ("tests/fixtures/generated");

    return juce::File::getCurrentWorkingDirectory().getChildFile ("tests/fixtures/generated");
}

juce::File uniqueTempFile (const juce::String& name)
{
    return juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("wave-relay-" + name);
}

void writeText (const juce::File& file, const char* text)
{
    std::ofstream output { file.getFullPathName().toStdString(), std::ios::binary };
    output << text;
}

wave_relay::ui::SourceValidationResult validSource (int sourceChannels)
{
    wave_relay::ui::SourceValidationResult source;
    source.status = wave_relay::ui::SourceValidationStatus::valid;
    source.kind = wave_relay::ui::SourceKind::singleFile;
    source.sourceChannels = sourceChannels;
    source.routedOneToOneChannels = std::min (sourceChannels, 32);
    source.ignoredOneToOneChannels = std::max (0, sourceChannels - 32);
    source.sampleFrames = 512;
    source.sampleRate = 48000.0;
    source.bitsPerSample = 16;
    return source;
}
} // namespace

int main (int argc, char** argv)
{
    auto ok = true;
    const auto fixtures = fixtureRootFromArgs (argc, argv);

    {
        const auto result = wave_relay::ui::readMetadataSidecar (
            fixtures.getChildFile ("sidecars/valid_metadata.json"));

        ok = expect (result.isValid(), "valid JSON sidecar should parse") && ok;
        ok = expect (result.format == wave_relay::ui::MetadataSidecarFormat::json, "JSON sidecar should report JSON format") && ok;
        ok = expect (result.title == "Wave Relay Fixture", "JSON title should parse") && ok;
        ok = expect (result.artist == "Sonic Sphere", "JSON artist should parse") && ok;
        ok = expect (result.album == "Wave Relay Test Album", "JSON album should parse") && ok;
        ok = expect (result.declaredChannels == 32, "JSON declared channel count should parse") && ok;
        ok = expect (! result.albumArtExists, "missing JSON album art path should remain a placeholder") && ok;
        ok = expect (! result.warnings.empty(), "missing JSON album art should warn") && ok;
    }

    {
        const auto result = wave_relay::ui::readMetadataSidecar (
            fixtures.getChildFile ("sidecars/valid_metadata.xml"));

        ok = expect (result.isValid(), "valid XML sidecar should parse") && ok;
        ok = expect (result.format == wave_relay::ui::MetadataSidecarFormat::xml, "XML sidecar should report XML format") && ok;
        ok = expect (result.title == "Wave Relay Fixture", "XML title should parse") && ok;
        ok = expect (result.album == "Wave Relay Test Album", "XML album should parse") && ok;
        ok = expect (result.declaredChannels == 32, "XML declared channel count should parse") && ok;
    }

    {
        const auto result = wave_relay::ui::readMetadataSidecar (
            fixtures.getChildFile ("sidecars/valid_metadata.yaml"));

        ok = expect (result.isValid(), "valid YAML sidecar should parse") && ok;
        ok = expect (result.format == wave_relay::ui::MetadataSidecarFormat::yaml, "YAML sidecar should report YAML format") && ok;
        ok = expect (result.title == "Wave Relay Fixture", "YAML title should parse") && ok;
        ok = expect (result.album == "Wave Relay Test Album", "YAML album should parse") && ok;
        ok = expect (result.declaredChannels == 32, "YAML declared channel count should parse") && ok;
    }

    {
        const auto result = wave_relay::ui::readMetadataSidecar (
            fixtures.getChildFile ("sidecars/invalid_metadata.json"));

        ok = expect (! result.isValid(), "invalid JSON sidecar should not parse") && ok;
        ok = expect (result.status == wave_relay::ui::MetadataSidecarStatus::invalid, "invalid JSON sidecar should report invalid") && ok;
        ok = expect (! result.warnings.empty(), "invalid JSON sidecar should warn") && ok;
    }

    {
        const auto file = uniqueTempFile ("unknown-fields.json");
        writeText (file,
                   "{\n"
                   "  \"title\": \"Unknown Field Fixture\",\n"
                   "  \"channels\": 8,\n"
                   "  \"extra\": \"ignored\"\n"
                   "}\n");

        const auto result = wave_relay::ui::readMetadataSidecar (file);
        ok = expect (result.isValid(), "JSON sidecar with unknown fields should still parse") && ok;
        ok = expect (result.unknownFieldCount == 1, "unknown JSON field should be counted") && ok;
        file.deleteFile();
    }

    {
        const auto missing = uniqueTempFile ("missing-sidecar.json");
        missing.deleteFile();
        const auto result = wave_relay::ui::readMetadataSidecar (missing);

        ok = expect (result.status == wave_relay::ui::MetadataSidecarStatus::missing, "missing sidecar should report missing") && ok;
        ok = expect (! result.warnings.empty(), "missing sidecar should include warning") && ok;
    }

    {
        const auto file = uniqueTempFile ("channel-labels.json");
        writeText (file,
                   "{\n"
                   "  \"title\": \"Channel Label Fixture\",\n"
                   "  \"channel_labels\": { \"CH001\": \"Left\", \"CH032\": \"Rear Height\" }\n"
                   "}\n");

        const auto result = wave_relay::ui::readMetadataSidecar (file);
        ok = expect (result.isValid(), "channel-label JSON sidecar should parse") && ok;
        ok = expect (result.channelLabels.size() == 2, "channel labels should display without routing changes") && ok;
        ok = expect (! result.channelLabels.empty() && result.channelLabels.front().channelNumber == 1,
                     "channel label CH001 should parse") && ok;
        file.deleteFile();
    }

    {
        const auto source = validSource (33);
        const auto before = wave_relay::ui::preparePlaybackState (source);
        const auto sidecar = wave_relay::ui::readMetadataSidecar (
            fixtures.getChildFile ("sidecars/valid_metadata.json"));
        const auto after = wave_relay::ui::preparePlaybackState (source);

        ok = expect (sidecar.isValid(), "routing non-mutation proof needs valid sidecar") && ok;
        ok = expect (before.routedOneToOneChannels == 31, "before sidecar, 33-channel source should route 31 channels") && ok;
        ok = expect (after.routedOneToOneChannels == before.routedOneToOneChannels,
                     "sidecar parsing should not alter routed 1:1 channel count") && ok;
        ok = expect (after.ignoredOneToOneChannels == before.ignoredOneToOneChannels,
                     "sidecar parsing should not alter ignored 1:1 channel count") && ok;
    }

    {
        const auto result = wave_relay::ui::readMetadataSidecar (
            fixtures.getChildFile ("sidecars/valid_metadata.json"));
        const auto summary = wave_relay::ui::formatMetadataSidecarSummary (result);

        ok = expect (summary.find ("read-only") != std::string::npos, "formatted metadata should state read-only") && ok;
        ok = expect (summary.find ("Album: Wave Relay Test Album") != std::string::npos,
                     "formatted metadata should show album") && ok;
        ok = expect (summary.find ("placeholder") != std::string::npos, "formatted metadata should show missing album art placeholder") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "MetadataSidecar tests passed.\n";
    return 0;
}
