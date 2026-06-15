#include "ValidationReport.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace wave_relay::ui
{
namespace
{
std::string sourceKindReportName (SourceKind kind)
{
    return kind == SourceKind::multiMonoFolder ? "multi-mono-folder" : "single-file";
}

std::string sidecarStatusName (MetadataSidecarStatus status)
{
    switch (status)
    {
        case MetadataSidecarStatus::missing: return "missing";
        case MetadataSidecarStatus::valid: return "valid";
        case MetadataSidecarStatus::invalid: return "invalid";
        case MetadataSidecarStatus::unsupported: return "unsupported";
    }

    return "unknown";
}

std::string joinValues (const std::vector<std::string>& values, const char* separator)
{
    std::ostringstream output;

    for (std::size_t i = 0; i < values.size(); ++i)
    {
        if (i != 0)
            output << separator;

        output << values[i];
    }

    return output.str();
}

void appendUnique (std::vector<std::string>& values, std::string value)
{
    if (value.empty())
        return;

    if (std::find (values.begin(), values.end(), value) == values.end())
        values.push_back (std::move (value));
}

std::string boolText (bool value)
{
    return value ? "true" : "false";
}

std::string numberText (double value)
{
    if (! std::isfinite (value) || value <= 0.0)
        return "0";

    std::ostringstream output;
    output.precision (6);
    output << std::fixed << value;
    return output.str();
}

std::string csvEscape (const std::string& value)
{
    const auto needsQuotes = value.find_first_of (",\"\n\r") != std::string::npos;

    if (! needsQuotes)
        return value;

    std::string escaped;
    escaped.reserve (value.size() + 2);
    escaped.push_back ('"');

    for (const auto c : value)
    {
        if (c == '"')
            escaped.push_back ('"');

        escaped.push_back (c);
    }

    escaped.push_back ('"');
    return escaped;
}

void appendCsvField (std::ostringstream& output, const std::string& value, bool last = false)
{
    output << csvEscape (value);

    if (! last)
        output << ",";
}
} // namespace

ValidationReportSnapshot makeValidationReportSnapshot (const SourceValidationResult* source,
                                                       const std::string& sourcePath,
                                                       const DeviceStatusInput& device,
                                                       const PlaybackStatusSummary& playback,
                                                       const MetadataSidecarResult& sidecar)
{
    ValidationReportSnapshot snapshot;
    snapshot.sourcePath = sourcePath;

    if (source != nullptr)
    {
        snapshot.sourceType = sourceKindReportName (source->kind);
        snapshot.sourceValid = source->isValid();
        snapshot.sourceChannels = source->sourceChannels;
        snapshot.routedOneToOneChannels = source->routedOneToOneChannels;
        snapshot.ignoredOneToOneChannels = source->ignoredOneToOneChannels;
        snapshot.monoDownmixInputChannels = source->sourceChannels;
        snapshot.sampleFrames = source->sampleFrames;
        snapshot.sampleRate = source->sampleRate;
        snapshot.bitsPerSample = source->bitsPerSample;
        snapshot.durationSeconds = source->sampleRate > 0.0 ? static_cast<double> (source->sampleFrames) / source->sampleRate : 0.0;
        snapshot.warnings.insert (snapshot.warnings.end(), source->warnings.begin(), source->warnings.end());
        appendUnique (snapshot.proofLanes, source->isValid() ? "Fixture-proven" : "Unit-proven");
    }
    else
    {
        snapshot.warnings.push_back ("No source validation snapshot is available.");
        appendUnique (snapshot.proofLanes, "Unit-proven");
    }

    const auto deviceSummary = summarizeDeviceStatus (device);
    snapshot.deviceStatus = deviceSummary.statusText;
    snapshot.outputDeviceName = device.currentDeviceName;
    snapshot.visibleOutputChannels = device.availableOutputChannels;
    snapshot.activeOutputChannels = device.activeOutputChannels;
    snapshot.warnings.insert (snapshot.warnings.end(), deviceSummary.warnings.begin(), deviceSummary.warnings.end());

    if (deviceSummary.hasCurrentDevice)
        appendUnique (snapshot.proofLanes, "Device-visible");

    if (deviceSummary.hasDanteVirtualSoundcardHint)
        appendUnique (snapshot.proofLanes, "Dante-visible");

    snapshot.srcStatus = playback.srcActive ? "active" : (playback.srcRequired ? "required-unavailable" : "not-required");
    snapshot.bitPerfectStatus = playback.bitPerfect ? "bit-perfect" : "not-bit-perfect";
    snapshot.warnings.insert (snapshot.warnings.end(), playback.warnings.begin(), playback.warnings.end());

    snapshot.sidecarStatus = sidecarStatusName (sidecar.status);
    snapshot.warnings.insert (snapshot.warnings.end(), sidecar.warnings.begin(), sidecar.warnings.end());

    appendUnique (snapshot.warnings, "Dante routing and physical speaker output are not proven by this CSV.");

    return snapshot;
}

std::string validationReportCsvHeader()
{
    return "schema_version,snapshot_source,source_path,source_type,source_valid,source_channels,routed_one_to_one_channels,ignored_one_to_one_channels,mono_downmix_input_channels,sample_rate,bits_per_sample,sample_frames,duration_seconds,sidecar_status,device_status,output_device_name,visible_output_channels,active_output_channels,src_status,bit_perfect_status,proof_lanes,warnings";
}

std::string formatValidationReportCsv (const ValidationReportSnapshot& snapshot)
{
    std::ostringstream output;
    output << validationReportCsvHeader() << "\n";

    appendCsvField (output, snapshot.schemaVersion);
    appendCsvField (output, snapshot.snapshotSource);
    appendCsvField (output, snapshot.sourcePath);
    appendCsvField (output, snapshot.sourceType);
    appendCsvField (output, boolText (snapshot.sourceValid));
    appendCsvField (output, std::to_string (snapshot.sourceChannels));
    appendCsvField (output, std::to_string (snapshot.routedOneToOneChannels));
    appendCsvField (output, std::to_string (snapshot.ignoredOneToOneChannels));
    appendCsvField (output, std::to_string (snapshot.monoDownmixInputChannels));
    appendCsvField (output, numberText (snapshot.sampleRate));
    appendCsvField (output, std::to_string (snapshot.bitsPerSample));
    appendCsvField (output, std::to_string (snapshot.sampleFrames));
    appendCsvField (output, numberText (snapshot.durationSeconds));
    appendCsvField (output, snapshot.sidecarStatus);
    appendCsvField (output, snapshot.deviceStatus);
    appendCsvField (output, snapshot.outputDeviceName);
    appendCsvField (output, std::to_string (snapshot.visibleOutputChannels));
    appendCsvField (output, std::to_string (snapshot.activeOutputChannels));
    appendCsvField (output, snapshot.srcStatus);
    appendCsvField (output, snapshot.bitPerfectStatus);
    appendCsvField (output, joinValues (snapshot.proofLanes, "|"));
    appendCsvField (output, joinValues (snapshot.warnings, " | "), true);
    output << "\n";
    return output.str();
}

std::string formatValidationReportPreview (const ValidationReportSnapshot& snapshot)
{
    std::ostringstream output;
    output << "Validation report snapshot: " << snapshot.schemaVersion;
    output << "\nSource: " << snapshot.sourceType << ", " << snapshot.sourceChannels << " channel(s)";
    output << "\n1:1 routed/ignored: " << snapshot.routedOneToOneChannels << "/" << snapshot.ignoredOneToOneChannels;
    output << "\nProof lanes: " << joinValues (snapshot.proofLanes, ", ");
    output << "\nWarnings: " << snapshot.warnings.size();
    return output.str();
}
} // namespace wave_relay::ui
