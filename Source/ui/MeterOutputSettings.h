#pragma once

#include <string>

namespace wave_relay::ui
{
enum class MeterStreamKind
{
    sourceLaneMeters,
    speakerMeters
};

struct MeterOutputSettings final
{
    MeterStreamKind appMeterReads = MeterStreamKind::sourceLaneMeters;
    MeterStreamKind orbisonicTelemetryPublishes = MeterStreamKind::sourceLaneMeters;
};

MeterOutputSettings defaultMeterOutputSettings() noexcept;
const char* meterStreamKindKey (MeterStreamKind kind) noexcept;
const char* meterStreamKindDisplayName (MeterStreamKind kind) noexcept;
MeterStreamKind meterStreamKindFromKey (const std::string& key,
                                        MeterStreamKind fallback) noexcept;
bool meterStreamKindIsImplemented (MeterStreamKind kind) noexcept;
std::string formatMeterOutputSettingsSummary (const MeterOutputSettings& settings);
} // namespace wave_relay::ui
