#include "MeterDisplayModel.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <sstream>

namespace wave_relay::ui
{
namespace
{
constexpr auto meterPollHz = 20;

std::string formatDb (float peak)
{
    if (peak <= 0.0f)
        return "-inf";

    return juce::String (juce::Decibels::gainToDecibels (peak), 1).toStdString();
}
} // namespace

int recommendedMeterDisplayPollHz() noexcept
{
    return meterPollHz;
}

bool formattedMeterSnapshotShowsProgramAndMono (const std::string& text)
{
    return text.find ("Program meter CH001-CH030 + LFE 1/LFE 2") != std::string::npos
           && text.find ("Mono downmix meter:") != std::string::npos;
}

std::string formatMeterSnapshot (const wave_relay::rt::MeterSnapshot& snapshot)
{
    std::ostringstream output;
    output << "Program meter CH001-CH030 + LFE 1/LFE 2: ";

    for (int channel = 0; channel < wave_relay::rt::MeterSnapshot::programChannels; ++channel)
    {
        if (channel > 0)
            output << " ";

        const auto label = channel < 30 ? "CH" + juce::String (channel + 1).paddedLeft ('0', 3).toStdString()
                                        : (channel == 30 ? "LFE1" : "LFE2");

        output << label << "=" << formatDb (snapshot.programPeaks[static_cast<size_t> (channel)]) << "dB";
    }

    output << "\nMono downmix meter: " << formatDb (snapshot.monoPeak) << "dB";
    output << " | program clips:";

    auto anyClip = false;

    for (int channel = 0; channel < wave_relay::rt::MeterSnapshot::programChannels; ++channel)
    {
        const auto clips = snapshot.programClipCounts[static_cast<size_t> (channel)];

        if (clips <= 0)
            continue;

        anyClip = true;
        output << " " << (channel + 1) << ":" << clips;
    }

    if (! anyClip)
        output << " none";

    output << " | mono clips: " << snapshot.monoClipCount;
    output << " | non-finite: " << snapshot.nonFiniteCount;
    return output.str();
}
} // namespace wave_relay::ui
