#pragma once

#include "../rt/MeterHandoff.h"

#include <JuceHeader.h>

namespace wave_relay::ui
{
class MeterStripComponent final : public juce::Component
{
public:
    MeterStripComponent();

    void setSnapshot (const wave_relay::rt::MeterSnapshot& snapshot);
    void paint (juce::Graphics& g) override;

private:
    wave_relay::rt::MeterSnapshot latestSnapshot;
};
} // namespace wave_relay::ui
