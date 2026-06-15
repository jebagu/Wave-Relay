#include "../../Source/ui/ValidationReport.h"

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

wave_relay::ui::SourceValidationResult validSource()
{
    wave_relay::ui::SourceValidationResult source;
    source.status = wave_relay::ui::SourceValidationStatus::valid;
    source.kind = wave_relay::ui::SourceKind::singleFile;
    source.sourceChannels = 33;
    source.routedOneToOneChannels = 32;
    source.ignoredOneToOneChannels = 1;
    source.sampleFrames = 96000;
    source.sampleRate = 48000.0;
    source.bitsPerSample = 24;
    source.warnings.push_back ("1:1 mode will ignore source channels above CH032.");
    return source;
}

wave_relay::ui::DeviceStatusInput deviceStatus()
{
    wave_relay::ui::DeviceStatusInput device;
    device.currentDeviceName = "Dante Virtual Soundcard";
    device.currentDeviceType = "CoreAudio";
    device.availableOutputChannels = 64;
    device.activeOutputChannels = 32;
    device.sampleRate = 48000.0;
    device.bufferSizeSamples = 512;
    device.availableOutputDeviceNames = { "Built-in Output", "Dante Virtual Soundcard" };
    return device;
}

wave_relay::ui::PlaybackStatusSummary playbackStatus()
{
    wave_relay::ui::PlaybackStatusSummary playback;
    playback.srcRequired = true;
    playback.srcActive = false;
    playback.notBitPerfect = true;
    playback.headline = "SRC unavailable - not bit-perfect";
    playback.warnings.push_back ("SRC is required but no approved SRC path is active.");
    return playback;
}

wave_relay::ui::MetadataSidecarResult sidecarStatus()
{
    wave_relay::ui::MetadataSidecarResult sidecar;
    sidecar.status = wave_relay::ui::MetadataSidecarStatus::invalid;
    sidecar.warnings.push_back ("Invalid sidecar warning, with comma and \"quote\".");
    return sidecar;
}
} // namespace

int main()
{
    auto ok = true;

    const auto source = validSource();
    const auto snapshot = wave_relay::ui::makeValidationReportSnapshot (
        &source,
        "/tmp/Wave Relay/source, \"quoted\".wav",
        deviceStatus(),
        playbackStatus(),
        sidecarStatus());
    const auto csv = wave_relay::ui::formatValidationReportCsv (snapshot);

    ok = expect (wave_relay::ui::validationReportCsvHeader()
                     == "schema_version,snapshot_source,source_path,source_type,source_valid,source_channels,routed_one_to_one_channels,ignored_one_to_one_channels,mono_downmix_input_channels,sample_rate,bits_per_sample,sample_frames,duration_seconds,sidecar_status,device_status,output_device_name,visible_output_channels,active_output_channels,src_status,bit_perfect_status,proof_lanes,warnings",
                 "CSV header should stay stable") && ok;
    ok = expect (csv.find ("wave-relay-validation-report-v1") != std::string::npos, "CSV should include schema version") && ok;
    ok = expect (csv.find ("non-realtime snapshot") != std::string::npos, "CSV should label snapshot source") && ok;
    ok = expect (csv.find ("\"/tmp/Wave Relay/source, \"\"quoted\"\".wav\"") != std::string::npos,
                 "CSV should escape commas and quotes") && ok;
    ok = expect (csv.find (",33,32,1,33,48000.000000,24,96000,2.000000,") != std::string::npos,
                 "CSV should include source/channel/rate/duration fields") && ok;
    ok = expect (csv.find ("invalid") != std::string::npos, "CSV should include sidecar status") && ok;
    ok = expect (csv.find ("Dante Virtual Soundcard") != std::string::npos, "CSV should include output device") && ok;
    ok = expect (csv.find ("required-unavailable") != std::string::npos, "CSV should include SRC status") && ok;
    ok = expect (csv.find ("not-bit-perfect") != std::string::npos, "CSV should include bit-perfect status") && ok;
    ok = expect (csv.find ("Fixture-proven|Device-visible|Dante-visible") != std::string::npos,
                 "CSV should include proof lanes without speaker proof") && ok;
    ok = expect (csv.find ("Speaker-proven") == std::string::npos, "CSV should not claim speaker proof") && ok;
    ok = expect (csv.find ("Dante routing and physical speaker output are not proven") != std::string::npos,
                 "CSV should include hardware-proof warning") && ok;

    const auto preview = wave_relay::ui::formatValidationReportPreview (snapshot);
    ok = expect (preview.find ("Proof lanes:") != std::string::npos, "preview should include proof lanes") && ok;
    ok = expect (preview.find ("Warnings:") != std::string::npos, "preview should include warning count") && ok;

    if (! ok)
        return 1;

    std::cout << "ValidationReport tests passed.\n";
    return 0;
}
