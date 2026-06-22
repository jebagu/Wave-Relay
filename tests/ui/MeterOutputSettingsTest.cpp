#include "../../Source/ui/MeterOutputSettings.h"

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
    const auto defaults = wave_relay::ui::defaultMeterOutputSettings();
    auto ok = true;

    ok = expect (defaults.appMeterReads == wave_relay::ui::MeterStreamKind::sourceLaneMeters,
                 "app meter default should be source lane meters") && ok;
    ok = expect (defaults.orbisonicTelemetryPublishes == wave_relay::ui::MeterStreamKind::sourceLaneMeters,
                 "telemetry default should be source lane meters") && ok;
    ok = expect (wave_relay::ui::meterStreamKindFromKey ("sourceLaneMeters",
                                                        wave_relay::ui::MeterStreamKind::speakerMeters)
                     == wave_relay::ui::MeterStreamKind::sourceLaneMeters,
                 "source lane key should parse") && ok;
    ok = expect (wave_relay::ui::meterStreamKindFromKey ("bad",
                                                        wave_relay::ui::MeterStreamKind::sourceLaneMeters)
                     == wave_relay::ui::MeterStreamKind::sourceLaneMeters,
                 "bad setting keys should fall back") && ok;
    ok = expect (wave_relay::ui::meterStreamKindIsImplemented (wave_relay::ui::MeterStreamKind::sourceLaneMeters),
                 "source lane meters should be implemented") && ok;
    ok = expect (! wave_relay::ui::meterStreamKindIsImplemented (wave_relay::ui::MeterStreamKind::speakerMeters),
                 "speaker meters should remain roadmap-only") && ok;

    const auto summary = wave_relay::ui::formatMeterOutputSettingsSummary (defaults);
    ok = expect (summary.find ("App meter reads: Source lane meters") != std::string::npos,
                 "summary should include app meter source") && ok;
    ok = expect (summary.find ("Orbisonic telemetry publishes: Source lane meters") != std::string::npos,
                 "summary should include telemetry publish source") && ok;
    ok = expect (summary.find ("CH001-CH030") != std::string::npos,
                 "summary should document the 30-lane publish contract") && ok;
    ok = expect (summary.find ("RMS uses existing JUCE ballistics") != std::string::npos,
                 "summary should explain RMS/ballistics") && ok;

    if (! ok)
        return 1;

    std::cout << "MeterOutputSettings tests passed.\n";
    return 0;
}
