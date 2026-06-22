#include "MeterOutputSettings.h"

namespace wave_relay::ui
{
MeterOutputSettings defaultMeterOutputSettings() noexcept
{
    return {};
}

const char* meterStreamKindKey (MeterStreamKind kind) noexcept
{
    switch (kind)
    {
        case MeterStreamKind::sourceLaneMeters:
            return "sourceLaneMeters";
        case MeterStreamKind::speakerMeters:
            return "speakerMeters";
    }

    return "sourceLaneMeters";
}

const char* meterStreamKindDisplayName (MeterStreamKind kind) noexcept
{
    switch (kind)
    {
        case MeterStreamKind::sourceLaneMeters:
            return "Source lane meters";
        case MeterStreamKind::speakerMeters:
            return "Speaker meters";
    }

    return "Source lane meters";
}

MeterStreamKind meterStreamKindFromKey (const std::string& key,
                                        MeterStreamKind fallback) noexcept
{
    if (key == meterStreamKindKey (MeterStreamKind::sourceLaneMeters))
        return MeterStreamKind::sourceLaneMeters;

    if (key == meterStreamKindKey (MeterStreamKind::speakerMeters))
        return MeterStreamKind::speakerMeters;

    return fallback;
}

bool meterStreamKindIsImplemented (MeterStreamKind kind) noexcept
{
    return kind == MeterStreamKind::sourceLaneMeters;
}

std::string formatMeterOutputSettingsSummary (const MeterOutputSettings& settings)
{
    std::string text = "App meter reads: ";
    text += meterStreamKindDisplayName (settings.appMeterReads);
    text += "\nOrbisonic telemetry publishes: ";
    text += meterStreamKindDisplayName (settings.orbisonicTelemetryPublishes);
    text += "\nSource lane meters use CH001-CH030 only. LFE/subwoofer and unused 31/32 lanes are not published.";
    text += "\nPeak reacts immediately; RMS uses existing JUCE ballistics for display-friendly smoothing.";

    if (! meterStreamKindIsImplemented (settings.appMeterReads)
        || ! meterStreamKindIsImplemented (settings.orbisonicTelemetryPublishes))
        text += "\nSpeaker meters are roadmap-only in this slice and are not published.";

    return text;
}
} // namespace wave_relay::ui
