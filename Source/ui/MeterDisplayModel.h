#pragma once

#include "../rt/MeterHandoff.h"

#include <string>
#include <vector>

namespace wave_relay::ui
{
int recommendedMeterDisplayPollHz() noexcept;
int graphicalMeterRowCellCount() noexcept;
int graphicalMeterRowCellCount (int sourceMeterChannelCount) noexcept;
std::vector<std::string> graphicalMeterRowLabels();
std::vector<std::string> graphicalMeterRowLabels (int sourceMeterChannelCount);
bool graphicalMeterRowShowsSourceAndMono (const std::vector<std::string>& labels,
                                          int sourceMeterChannelCount);
bool formattedMeterSnapshotShowsSourceAndMono (const std::string& text);
std::string formatMeterAlertSummary (const wave_relay::rt::MeterSnapshot& snapshot);
std::string formatMeterRailSummary (const wave_relay::rt::MeterSnapshot& snapshot);
std::string formatMeterSnapshot (const wave_relay::rt::MeterSnapshot& snapshot);
} // namespace wave_relay::ui
