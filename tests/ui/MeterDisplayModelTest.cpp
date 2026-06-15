#include "../../Source/ui/MeterDisplayModel.h"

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
    wave_relay::rt::MeterSnapshot snapshot;
    snapshot.programPeaks[0] = 1.0f;
    snapshot.programPeaks[30] = 0.5f;
    snapshot.programClipCounts[0] = 2;
    snapshot.monoPeak = 0.25f;
    snapshot.monoClipCount = 1;
    snapshot.nonFiniteCount = 3;

    const auto text = wave_relay::ui::formatMeterSnapshot (snapshot);
    auto ok = true;

    ok = expect (text.find ("CH001=0.0dB") != std::string::npos, "display should include CH001 dB") && ok;
    ok = expect (text.find ("LFE1=-6.0dB") != std::string::npos, "display should include LFE1") && ok;
    ok = expect (text.find ("Mono downmix meter: -12.0dB") != std::string::npos, "display should include mono meter") && ok;
    ok = expect (text.find ("program clips: 1:2") != std::string::npos, "display should include program clips") && ok;
    ok = expect (text.find ("non-finite: 3") != std::string::npos, "display should include non-finite count") && ok;
    ok = expect (wave_relay::ui::formattedMeterSnapshotShowsProgramAndMono (text),
                 "display contract should keep program and mono meters visible") && ok;
    ok = expect (wave_relay::ui::recommendedMeterDisplayPollHz() == 20,
                 "meter UI should use the documented 20 Hz timer polling cadence") && ok;

    if (! ok)
        return 1;

    std::cout << "MeterDisplayModel tests passed.\n";
    return 0;
}
