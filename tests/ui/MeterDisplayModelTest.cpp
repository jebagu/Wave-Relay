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
    snapshot.sourceMeterChannelCount = 31;
    snapshot.sourcePeaks[0] = 1.0f;
    snapshot.sourceRms[0] = 0.5f;
    snapshot.sourceHasSignal[0] = true;
    snapshot.sourcePeaks[30] = 0.5f;
    snapshot.sourceRms[30] = 0.25f;
    snapshot.sourceHasSignal[30] = true;
    snapshot.sourceClipCounts[0] = 2;
    snapshot.monoPeak = 0.25f;
    snapshot.monoRms = 0.125f;
    snapshot.monoHasSignal = true;
    snapshot.monoClipCount = 1;
    snapshot.nonFiniteCount = 3;

    const auto text = wave_relay::ui::formatMeterSnapshot (snapshot);
    const auto labels = wave_relay::ui::graphicalMeterRowLabels (snapshot.sourceMeterChannelCount);
    const auto alertSummary = wave_relay::ui::formatMeterAlertSummary (snapshot);
    const auto railSummary = wave_relay::ui::formatMeterRailSummary (snapshot);
    auto ok = true;

    ok = expect (wave_relay::ui::graphicalMeterRowCellCount() == 32,
                 "graphical meter row should always contain 31 source cells plus mono monitor") && ok;
    ok = expect (wave_relay::ui::graphicalMeterRowCellCount (30) == 32,
                 "30-channel source should still show the fixed 31 source cells plus mono monitor") && ok;
    ok = expect (wave_relay::ui::graphicalMeterRowShowsSourceAndMono (labels, snapshot.sourceMeterChannelCount),
                 "graphical meter row should sparsely label source cells followed by Mono") && ok;
    ok = expect (labels[0] == "1" && labels[1].empty() && labels[2] == "3" && labels[29].empty() && labels[30] == "LFE" && labels[31] == "Mono",
                 "graphical meter labels should use sparse odd numbers, LFE, and Mono") && ok;
    ok = expect (text.find ("CH001 RMS=-6.0dB peak=0.0dB") != std::string::npos, "display should include CH001 RMS and peak dB") && ok;
    ok = expect (text.find ("LFE RMS=-12.0dB peak=-6.0dB") != std::string::npos, "display should include LFE RMS and peak") && ok;
    ok = expect (text.find ("Mono Monitor Out RMS=-18.1dB peak=-12.0dB") != std::string::npos, "display should include mono monitor RMS and peak") && ok;
    ok = expect (text.find ("source clips: CH001:2") != std::string::npos, "display should include source clips") && ok;
    ok = expect (text.find ("non-finite: 3") != std::string::npos, "display should include non-finite count") && ok;
    ok = expect (alertSummary.find ("CH001:2") != std::string::npos
                     && alertSummary.find ("Mono Monitor Out:1") != std::string::npos
                     && alertSummary.find ("non-finite: 3") != std::string::npos,
                 "alert summary should surface source clips, mono clips, and non-finite count") && ok;
    ok = expect (railSummary.find ("Source meters CH001-CH030 + LFE + Mono Monitor Out") != std::string::npos
                     && railSummary.find ("Active CH001 RMS=-6.0dB peak=0.0dB") != std::string::npos
                     && railSummary.find ("Mono Monitor Out RMS=-18.1dB peak=-12.0dB") != std::string::npos,
                 "rail summary should keep the graphical row contract visible") && ok;
    ok = expect (wave_relay::ui::formattedMeterSnapshotShowsSourceAndMono (text),
                 "display contract should keep source and mono meters visible") && ok;
    ok = expect (wave_relay::ui::graphicalMeterRowLabels (30).size() == 32
                     && wave_relay::ui::graphicalMeterRowLabels (30)[28] == "29"
                     && wave_relay::ui::graphicalMeterRowLabels (30)[29].empty()
                     && wave_relay::ui::graphicalMeterRowLabels (30)[30] == "LFE"
                     && wave_relay::ui::graphicalMeterRowLabels (30).back() == "Mono",
                 "30-channel labels should keep sparse source labels and the LFE placeholder visible") && ok;
    ok = expect (wave_relay::ui::recommendedMeterDisplayPollHz() == 20,
                 "meter UI should use the documented 20 Hz timer polling cadence") && ok;

    if (! ok)
        return 1;

    std::cout << "MeterDisplayModel tests passed.\n";
    return 0;
}
