#pragma once

#include "DeviceStatusModel.h"
#include "MetadataSidecar.h"
#include "PlaybackPreparation.h"
#include "PlaybackStatusModel.h"
#include "SourceValidation.h"

#include <cstdint>
#include <string>
#include <vector>

namespace wave_relay::ui
{
struct ValidationReportSnapshot final
{
    std::string schemaVersion = "wave-relay-validation-report-v1";
    std::string snapshotSource = "non-realtime snapshot";
    std::string sourcePath;
    std::string sourceType = "none";
    bool sourceValid = false;
    int sourceChannels = 0;
    int routedOneToOneChannels = 0;
    int ignoredOneToOneChannels = 0;
    int monoDownmixInputChannels = 0;
    std::int64_t sampleFrames = 0;
    double sampleRate = 0.0;
    int bitsPerSample = 0;
    double durationSeconds = 0.0;
    std::string sidecarStatus = "missing";
    std::string deviceStatus = "No current Core Audio output device.";
    std::string outputDeviceName;
    int visibleOutputChannels = 0;
    int activeOutputChannels = 0;
    std::string srcStatus = "unavailable";
    std::string bitPerfectStatus = "not-bit-perfect";
    std::vector<std::string> proofLanes;
    std::vector<std::string> warnings;
};

ValidationReportSnapshot makeValidationReportSnapshot (const SourceValidationResult* source,
                                                       const std::string& sourcePath,
                                                       const DeviceStatusInput& device,
                                                       const PlaybackStatusSummary& playback,
                                                       const MetadataSidecarResult& sidecar);

std::string validationReportCsvHeader();
std::string formatValidationReportCsv (const ValidationReportSnapshot& snapshot);
std::string formatValidationReportPreview (const ValidationReportSnapshot& snapshot);
} // namespace wave_relay::ui
