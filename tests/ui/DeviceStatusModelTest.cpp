#include "../../Source/ui/DeviceStatusModel.h"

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
} // namespace

int main()
{
    auto ok = true;

    {
        const auto summary = wave_relay::ui::summarizeDeviceStatus ({});
        ok = expect (! summary.hasCurrentDevice, "empty input should report no current device") && ok;
        ok = expect (! summary.hasStereoOutput, "empty input should not report stereo output") && ok;
        ok = expect (! summary.warnings.empty(), "empty input should expose warning text") && ok;
    }

    {
        wave_relay::ui::DeviceStatusInput input;
        input.currentDeviceName = "Built-in Output";
        input.currentDeviceType = "CoreAudio";
        input.availableOutputChannels = 2;
        input.activeOutputChannels = 2;
        input.sampleRate = 48000.0;
        input.bufferSizeSamples = 512;

        const auto summary = wave_relay::ui::summarizeDeviceStatus (input);
        ok = expect (summary.hasCurrentDevice, "built-in output should report current device") && ok;
        ok = expect (summary.hasStereoOutput, "built-in output should report stereo output") && ok;
        ok = expect (! summary.hasLogical31Output, "built-in output should not report 31-channel output") && ok;
        ok = expect (! summary.warnings.empty(), "built-in output should warn that full-width production proof is unavailable") && ok;
    }

    {
        wave_relay::ui::DeviceStatusInput input;
        input.currentDeviceName = "BlackHole 64ch";
        input.currentDeviceType = "CoreAudio";
        input.availableOutputChannels = 64;
        input.activeOutputChannels = 31;
        input.availableOutputDeviceNames = { "Built-in Output", "BlackHole 64ch" };

        const auto summary = wave_relay::ui::summarizeDeviceStatus (input);
        ok = expect (summary.hasLogical31Output, "64-channel device should report 31-channel capability") && ok;
        ok = expect (summary.hasBlackHoleHint, "BlackHole hint should be visible") && ok;
        ok = expect (! summary.warnings.empty(), "64-channel local device should still warn about missing hardware proof") && ok;
    }

    {
        wave_relay::ui::DeviceStatusInput input;
        input.currentDeviceName = "Built-in Output";
        input.availableOutputChannels = 2;
        input.availableOutputDeviceNames = { "Dante Virtual Soundcard", "External Headphones" };

        const auto summary = wave_relay::ui::summarizeDeviceStatus (input);
        ok = expect (summary.hasDanteVirtualSoundcardHint, "DVS hint should be visible in available devices") && ok;
    }

    {
        wave_relay::ui::DeviceStatusInput input;
        input.currentDeviceName = "Built-in Output";
        input.availableOutputChannels = 2;
        input.activeOutputChannels = 2;

        const auto text = wave_relay::ui::formatDeviceStatus (input);
        ok = expect (text.find ("Warnings:") != std::string::npos, "formatted device status should render warnings") && ok;
        ok = expect (text.find ("full-width 31-channel 1:1 proof") != std::string::npos,
                     "formatted device status should render full-width proof warning") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "DeviceStatusModel tests passed.\n";
    return 0;
}
