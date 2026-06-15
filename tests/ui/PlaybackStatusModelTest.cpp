#include "../../Source/ui/PlaybackStatusModel.h"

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
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 32;
        input.routedChannels = 32;
        input.activeOutputChannels = 32;
        input.sourceSampleRate = 48000.0;
        input.deviceSampleRate = 48000.0;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (summary.bitPerfect, "unity 1:1 native-rate playback should be bit-perfect") && ok;
        ok = expect (! summary.notBitPerfect, "bit-perfect summary should not also be not-bit-perfect") && ok;
        ok = expect (summary.warnings.empty(), "bit-perfect summary should not carry warnings") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 0.5f;
        input.sourceChannels = 32;
        input.routedChannels = 32;
        input.activeOutputChannels = 32;
        input.sourceSampleRate = 48000.0;
        input.deviceSampleRate = 48000.0;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (! summary.bitPerfect, "non-unity volume should not be bit-perfect") && ok;
        ok = expect (summary.headline == "Volume changed - not bit-perfect", "non-unity volume should explain status") && ok;
        ok = expect (! summary.warnings.empty(), "non-unity volume should expose a warning") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::monoDownmix;
        input.masterGain = 1.0f;
        input.sourceChannels = 32;
        input.routedChannels = 1;
        input.activeOutputChannels = 2;
        input.sourceSampleRate = 48000.0;
        input.deviceSampleRate = 48000.0;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (! summary.bitPerfect, "mono monitor mode should not be bit-perfect") && ok;
        ok = expect (summary.headline == "Monitor mode - not bit-perfect", "mono mode should explain status") && ok;
        ok = expect (summary.detail.find ("output 1 only") != std::string::npos, "mono mode should display the downmix rule") && ok;
        ok = expect (! summary.warnings.empty(), "mono mode should expose a warning") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 32;
        input.routedChannels = 32;
        input.activeOutputChannels = 2;
        input.sourceSampleRate = 48000.0;
        input.deviceSampleRate = 48000.0;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (! summary.bitPerfect, "32-channel 1:1 on 2 active outputs should not be bit-perfect") && ok;
        ok = expect (! summary.outputCapacitySufficient, "insufficient active outputs should be reported") && ok;
        ok = expect (summary.headline == "1:1 output blocked - not bit-perfect", "blocked 1:1 output should explain status") && ok;
        ok = expect (summary.detail.find ("Select Mono downmix") != std::string::npos, "blocked 1:1 output should point to mono monitoring") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 32;
        input.routedChannels = 32;
        input.activeOutputChannels = 32;
        input.sourceSampleRate = 44100.0;
        input.deviceSampleRate = 48000.0;
        input.srcAvailable = true;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (! summary.bitPerfect, "SRC status should not be bit-perfect") && ok;
        ok = expect (summary.srcRequired, "sample-rate mismatch should require SRC") && ok;
        ok = expect (summary.srcActive, "available SRC should show SRC ON") && ok;
        ok = expect (summary.headline == "SRC ON - not bit-perfect", "mismatch with SRC should say SRC ON") && ok;
        ok = expect (! summary.warnings.empty(), "SRC ON should expose warning text") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 32;
        input.routedChannels = 32;
        input.activeOutputChannels = 32;
        input.sourceSampleRate = 44100.0;
        input.deviceSampleRate = 48000.0;
        input.srcAvailable = false;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (! summary.bitPerfect, "SRC-unavailable mismatch should not be bit-perfect") && ok;
        ok = expect (summary.headline == "SRC unavailable - not bit-perfect", "unavailable SRC should be explicit") && ok;
        ok = expect (! summary.warnings.empty(), "SRC unavailable should expose warning text") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (! summary.bitPerfect, "missing source should not be bit-perfect") && ok;
        ok = expect (! summary.warnings.empty(), "missing source should expose a warning") && ok;
    }

    {
        const auto formatted = wave_relay::ui::formatPlaybackPosition (48000, 144000, 48000.0);
        ok = expect (formatted == "00:01.000 / 00:03.000", "playback position should format elapsed and total time") && ok;
    }

    {
        const auto formatted = wave_relay::ui::formatPlaybackPosition (120, 256, 0.0);
        ok = expect (formatted == "sample 120 / 256", "playback position should fall back to samples without sample rate") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "PlaybackStatusModel tests passed.\n";
    return 0;
}
