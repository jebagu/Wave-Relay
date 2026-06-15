#pragma once

#include "../rt/MeterHandoff.h"

#include <string>

namespace wave_relay::ui
{
int recommendedMeterDisplayPollHz() noexcept;
bool formattedMeterSnapshotShowsProgramAndMono (const std::string& text);
std::string formatMeterSnapshot (const wave_relay::rt::MeterSnapshot& snapshot);
} // namespace wave_relay::ui
