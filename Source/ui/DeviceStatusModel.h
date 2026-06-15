#pragma once

#include <string>
#include <vector>

namespace wave_relay::ui
{
struct DeviceStatusInput final
{
    std::string currentDeviceName;
    std::string currentDeviceType;
    int availableOutputChannels = 0;
    int activeOutputChannels = 0;
    double sampleRate = 0.0;
    int bufferSizeSamples = 0;
    std::vector<std::string> availableOutputDeviceNames;
};

struct DeviceStatusSummary final
{
    bool hasCurrentDevice = false;
    bool hasStereoOutput = false;
    bool hasLogical32Output = false;
    bool hasDanteVirtualSoundcardHint = false;
    bool hasBlackHoleHint = false;
    std::string statusText;
    std::vector<std::string> warnings;
};

DeviceStatusSummary summarizeDeviceStatus (const DeviceStatusInput& input);
std::string formatDeviceStatus (const DeviceStatusInput& input);
} // namespace wave_relay::ui
