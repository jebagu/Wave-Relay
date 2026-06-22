#include "../../Source/ui/OrbisonicSourceLaneTelemetry.h"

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
    snapshot.sequence = 77;
    snapshot.sourceRms[0] = 0.25f;
    snapshot.sourcePeaks[0] = 0.5f;
    snapshot.sourceClipCounts[0] = 2;
    snapshot.sourceRms[29] = 0.125f;
    snapshot.sourcePeaks[29] = 0.25f;
    snapshot.sourceRms[30] = 1.0f;
    snapshot.sourcePeaks[30] = 1.0f;
    snapshot.sourceClipCounts[30] = 9;

    const auto frame = wave_relay::ui::makeSourceLaneTelemetryFrame (snapshot, 48000.0, 512);
    auto ok = true;

    ok = expect (frame.sequence == 77, "frame should preserve meter sequence") && ok;
    ok = expect (frame.sampleRate == 48000.0, "frame should preserve sample rate") && ok;
    ok = expect (frame.frameCount == 512, "frame should preserve frame count") && ok;
    ok = expect (frame.records.size() == 30, "frame should contain exactly 30 source-lane records") && ok;
    ok = expect (frame.records[0].sourceLaneID == 1, "CH001 should map to source lane 1") && ok;
    ok = expect (frame.records[0].rms == 0.25f && frame.records[0].peak == 0.5f && frame.records[0].clip,
                 "CH001 levels should map into source lane record 1") && ok;
    ok = expect (frame.records[29].sourceLaneID == 30,
                 "CH030 should map to source lane 30") && ok;
    ok = expect (frame.records[29].rms == 0.125f && frame.records[29].peak == 0.25f,
                 "CH030 levels should map into source lane record 30") && ok;

    for (const auto& record : frame.records)
        ok = expect (record.sourceLaneID >= 1 && record.sourceLaneID <= 30,
                     "LFE/subwoofer and unused 31/32 lanes should be omitted") && ok;

    const auto summary = wave_relay::ui::formatSourceLaneTelemetrySummary (frame);
    ok = expect (summary.find ("sourceLaneMeters") != std::string::npos,
                 "summary should identify sourceLaneMeters") && ok;
    ok = expect (summary.find ("CH001-CH030") != std::string::npos,
                 "summary should identify the 30-lane contract") && ok;

    if (! ok)
        return 1;

    std::cout << "OrbisonicSourceLaneTelemetry tests passed.\n";
    return 0;
}
