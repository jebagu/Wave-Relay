#include "DeviceStatusModel.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace wave_relay::ui
{
namespace
{
std::string lower (std::string value)
{
    std::transform (value.begin(), value.end(), value.begin(), [] (unsigned char c) {
        return static_cast<char> (std::tolower (c));
    });

    return value;
}

bool containsInsensitive (const std::string& value, const std::string& needle)
{
    return lower (value).find (lower (needle)) != std::string::npos;
}

bool anyDeviceContains (const DeviceStatusInput& input, const std::string& needle)
{
    if (containsInsensitive (input.currentDeviceName, needle))
        return true;

    return std::any_of (input.availableOutputDeviceNames.begin(),
                        input.availableOutputDeviceNames.end(),
                        [&needle] (const auto& name) { return containsInsensitive (name, needle); });
}
} // namespace

DeviceStatusSummary summarizeDeviceStatus (const DeviceStatusInput& input)
{
    DeviceStatusSummary summary;
    summary.hasCurrentDevice = ! input.currentDeviceName.empty();
    summary.hasStereoOutput = input.availableOutputChannels >= 2;
    summary.hasLogical32Output = input.availableOutputChannels >= 32;
    summary.hasDanteVirtualSoundcardHint = anyDeviceContains (input, "Dante Virtual Soundcard")
                                           || anyDeviceContains (input, "DVS");
    summary.hasBlackHoleHint = anyDeviceContains (input, "BlackHole");

    if (! summary.hasCurrentDevice)
        summary.statusText = "No current Core Audio output device.";
    else if (summary.hasLogical32Output)
        summary.statusText = "32-channel-capable output is visible. Physical Sonic Sphere proof is not verified.";
    else if (summary.hasStereoOutput)
        summary.statusText = "Stereo output is visible. 1:1 partial playback is available, but full-width 32-channel proof is not available on the current device.";
    else
        summary.statusText = "Current output device has fewer than 2 visible output channels.";

    if (! summary.hasLogical32Output)
        summary.warnings.push_back ("Insufficient visible outputs for full-width 32-channel 1:1 proof.");

    if (summary.hasCurrentDevice && input.activeOutputChannels < 32)
        summary.warnings.push_back ("Insufficient active outputs for full-width 32-channel 1:1 proof; partial 1:1 playback can use the active channels.");

    summary.warnings.push_back ("Physical Sonic Sphere/Dante output proof is missing until hardware route verification passes.");

    return summary;
}

std::string formatDeviceStatus (const DeviceStatusInput& input)
{
    const auto summary = summarizeDeviceStatus (input);

    std::ostringstream out;
    out << "Output device: ";

    if (input.currentDeviceName.empty())
        out << "None";
    else
        out << input.currentDeviceName;

    if (! input.currentDeviceType.empty())
        out << " (" << input.currentDeviceType << ")";

    out << "\nOutputs: " << input.availableOutputChannels << " visible, "
        << input.activeOutputChannels << " active";

    if (input.sampleRate > 0.0)
        out << "\nRate/buffer: " << static_cast<int> (input.sampleRate + 0.5)
            << " Hz, " << input.bufferSizeSamples << " samples";
    else
        out << "\nRate/buffer: unavailable";

    out << "\nStatus: " << summary.statusText;
    out << "\nDetected hints: DVS "
        << (summary.hasDanteVirtualSoundcardHint ? "visible" : "not visible")
        << ", BlackHole "
        << (summary.hasBlackHoleHint ? "visible" : "not visible");

    if (! summary.warnings.empty())
    {
        out << "\nWarnings: ";

        for (std::size_t i = 0; i < summary.warnings.size(); ++i)
        {
            if (i != 0)
                out << " | ";

            out << summary.warnings[i];
        }
    }

    if (! input.availableOutputDeviceNames.empty())
    {
        out << "\nKnown outputs: ";

        for (std::size_t i = 0; i < input.availableOutputDeviceNames.size(); ++i)
        {
            if (i != 0)
                out << ", ";

            out << input.availableOutputDeviceNames[i];
        }
    }

    return out.str();
}
} // namespace wave_relay::ui
