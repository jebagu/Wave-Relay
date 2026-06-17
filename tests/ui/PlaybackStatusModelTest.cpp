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
        input.hasOutputDevice = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 31;
        input.routedChannels = 31;
        input.activeOutputChannels = 31;
        input.sourceSampleRate = 48000.0;
        input.deviceSampleRate = 48000.0;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (wave_relay::ui::evaluatePlaybackGraphPolicy (input) == wave_relay::ui::PlaybackGraphState::ReadyStopped,
                     "native 1:1 source should be graph-ready when stopped") && ok;
        ok = expect (summary.bitPerfect, "unity 1:1 native-rate playback should be bit-perfect") && ok;
        ok = expect (summary.audibleOneToOneChannels == 31, "full-width 1:1 should report all channels audible") && ok;
        ok = expect (summary.fullWidthOneToOneAvailable, "full-width 1:1 should report full output width") && ok;
        ok = expect (! summary.notBitPerfect, "bit-perfect summary should not also be not-bit-perfect") && ok;
        ok = expect (summary.warnings.empty(), "bit-perfect summary should not carry warnings") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.hasOutputDevice = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 0.5f;
        input.sourceChannels = 31;
        input.routedChannels = 31;
        input.activeOutputChannels = 31;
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
        input.hasOutputDevice = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::monoDownmix;
        input.masterGain = 1.0f;
        input.sourceChannels = 31;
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
        input.hasOutputDevice = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 31;
        input.routedChannels = 31;
        input.activeOutputChannels = 2;
        input.sourceSampleRate = 48000.0;
        input.deviceSampleRate = 48000.0;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (wave_relay::ui::evaluatePlaybackGraphPolicy (input) == wave_relay::ui::PlaybackGraphState::ReadyStopped,
                     "partial 1:1 output should be playable when at least one output is active") && ok;
        ok = expect (! summary.bitPerfect, "31-channel 1:1 on 2 active outputs should not be bit-perfect") && ok;
        ok = expect (summary.outputCapacitySufficient, "partial 1:1 output should be considered playable") && ok;
        ok = expect (summary.audibleOneToOneChannels == 2, "partial 1:1 should report two audible channels") && ok;
        ok = expect (! summary.fullWidthOneToOneAvailable, "partial 1:1 should not report full output width") && ok;
        ok = expect (summary.headline == "1:1 partial output - not bit-perfect", "partial 1:1 output should explain status") && ok;
        ok = expect (summary.detail.find ("CH001-CH002") != std::string::npos, "partial 1:1 output should name the audible channel range") && ok;
        ok = expect (summary.detail.find ("29 routed source channel(s)") != std::string::npos, "partial 1:1 output should name inaudible channel count") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.hasOutputDevice = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 31;
        input.routedChannels = 31;
        input.activeOutputChannels = 31;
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
        input.hasOutputDevice = true;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 31;
        input.routedChannels = 31;
        input.activeOutputChannels = 31;
        input.sourceSampleRate = 44100.0;
        input.deviceSampleRate = 48000.0;
        input.srcAvailable = false;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (wave_relay::ui::evaluatePlaybackGraphPolicy (input) == wave_relay::ui::PlaybackGraphState::BlockedSrcUnavailable,
                     "SRC-unavailable mismatch should enter graph blocked-SRC state") && ok;
        ok = expect (! summary.bitPerfect, "SRC-unavailable mismatch should not be bit-perfect") && ok;
        ok = expect (summary.headline == "SRC unavailable - not bit-perfect", "unavailable SRC should be explicit") && ok;
        ok = expect (! summary.warnings.empty(), "SRC unavailable should expose warning text") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (wave_relay::ui::evaluatePlaybackGraphPolicy (input) == wave_relay::ui::PlaybackGraphState::NoSource,
                     "missing source should remain in NoSource graph state") && ok;
        ok = expect (! summary.bitPerfect, "missing source should not be bit-perfect") && ok;
        ok = expect (! summary.warnings.empty(), "missing source should expose a warning") && ok;
    }

    {
        wave_relay::ui::PlaybackStatusInput input;
        input.sourcePrepared = true;
        input.hasOutputDevice = false;
        input.outputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
        input.masterGain = 1.0f;
        input.sourceChannels = 2;
        input.routedChannels = 2;
        input.activeOutputChannels = 0;
        input.sourceSampleRate = 48000.0;
        input.deviceSampleRate = 48000.0;

        const auto summary = wave_relay::ui::summarizePlaybackStatus (input);
        ok = expect (wave_relay::ui::evaluatePlaybackGraphPolicy (input) == wave_relay::ui::PlaybackGraphState::BlockedNoOutputDevice,
                     "missing output device should enter graph no-device block") && ok;
        ok = expect (! summary.bitPerfect, "no output device should not be bit-perfect") && ok;
        ok = expect (summary.headline == "No output device - playback blocked", "no output device should explain blocked status") && ok;
    }

    {
        ok = expect (wave_relay::ui::playbackGraphStateName (wave_relay::ui::PlaybackGraphState::BlockedSrcUnavailable)
                         == "BlockedSrcUnavailable",
                     "graph state name should match existing contract spelling") && ok;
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
