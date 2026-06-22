#include "MeterDisplayModel.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <vector>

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

int fixedSourceMeterChannelCount() noexcept
{
    return wave_relay::rt::MeterSnapshot::maxSourceMeterChannels;
}

std::string sourceChannelLabel (int zeroBasedChannel)
{
    if (zeroBasedChannel == wave_relay::rt::MeterSnapshot::maxSourceMeterChannels - 1)
        return "LFE";

    std::ostringstream output;
    output << "CH" << std::setw (3) << std::setfill ('0') << (zeroBasedChannel + 1);
    return output.str();
}

std::string graphicalSourceChannelLabel (int zeroBasedChannel)
{
    if (zeroBasedChannel == wave_relay::rt::MeterSnapshot::maxSourceMeterChannels - 1)
        return "LFE";

    const auto channelNumber = zeroBasedChannel + 1;
    if (channelNumber % 2 == 0)
        return {};

    return std::to_string (channelNumber);
}

std::string sourceMeterRangeText()
{
    return "Source meters CH001-CH030 + LFE + Mono Monitor Out";
}

bool allFixedSourceRmsInactive (const wave_relay::rt::MeterSnapshot& snapshot) noexcept
{
    for (int channel = 0; channel < fixedSourceMeterChannelCount(); ++channel)
    {
        if (snapshot.sourceHasSignal[static_cast<size_t> (channel)])
            return false;
    }

    return true;
}
} // namespace

int recommendedMeterDisplayPollHz() noexcept
{
    return meterPollHz;
}

int graphicalMeterRowCellCount() noexcept
{
    return wave_relay::rt::MeterSnapshot::maxSourceMeterChannels + 1;
}

int graphicalMeterRowCellCount (int sourceMeterChannelCount) noexcept
{
    juce::ignoreUnused (sourceMeterChannelCount);
    return graphicalMeterRowCellCount();
}

std::vector<std::string> graphicalMeterRowLabels()
{
    std::vector<std::string> labels;
    labels.reserve (static_cast<size_t> (graphicalMeterRowCellCount()));

    for (int channel = 0; channel < fixedSourceMeterChannelCount(); ++channel)
        labels.push_back (graphicalSourceChannelLabel (channel));

    labels.push_back ("Mono");
    return labels;
}

std::vector<std::string> graphicalMeterRowLabels (int sourceMeterChannelCount)
{
    juce::ignoreUnused (sourceMeterChannelCount);
    return graphicalMeterRowLabels();
}

bool graphicalMeterRowShowsSourceAndMono (const std::vector<std::string>& labels,
                                          int sourceMeterChannelCount)
{
    juce::ignoreUnused (sourceMeterChannelCount);

    if (labels.size() != static_cast<size_t> (graphicalMeterRowCellCount()))
        return false;

    if (labels.back() != "Mono")
        return false;

    return labels.front() == "1"
           && labels[1].empty()
           && labels[2] == "3"
           && labels[29].empty()
           && labels[30] == "LFE";
}

bool formattedMeterSnapshotShowsSourceAndMono (const std::string& text)
{
    return text.find ("Source meters") != std::string::npos
           && text.find ("Mono Monitor Out RMS=") != std::string::npos;
}

std::string formatMeterAlertSummary (const wave_relay::rt::MeterSnapshot& snapshot)
{
    std::ostringstream output;
    output << sourceMeterRangeText() << " | clips:";

    auto anyClip = false;

    for (int channel = 0; channel < fixedSourceMeterChannelCount(); ++channel)
    {
        const auto clips = snapshot.sourceClipCounts[static_cast<size_t> (channel)];

        if (clips <= 0)
            continue;

        anyClip = true;
        output << " " << sourceChannelLabel (channel) << ":" << clips;
    }

    if (snapshot.monoClipCount > 0)
    {
        anyClip = true;
        output << " Mono Monitor Out:" << snapshot.monoClipCount;
    }

    if (! anyClip)
        output << " none";

    output << " | non-finite: " << snapshot.nonFiniteCount;
    return output.str();
}

std::string formatMeterRailSummary (const wave_relay::rt::MeterSnapshot& snapshot)
{
    auto highestSourceRms = 0.0f;
    auto highestSourceChannel = 0;

    for (int channel = 0; channel < fixedSourceMeterChannelCount(); ++channel)
    {
        const auto rms = snapshot.sourceRms[static_cast<size_t> (channel)];

        if (rms > highestSourceRms)
        {
            highestSourceRms = rms;
            highestSourceChannel = channel;
        }
    }

    std::ostringstream output;
    output << sourceMeterRangeText() << "\n";
    if (allFixedSourceRmsInactive (snapshot))
        output << "All source RMS meters inactive";
    else
        output << "Active " << sourceChannelLabel (highestSourceChannel)
               << " RMS=" << formatDb (highestSourceRms) << "dB"
               << " peak=" << formatDb (snapshot.sourcePeaks[static_cast<size_t> (highestSourceChannel)]) << "dB";

    output << " | Mono Monitor Out RMS=" << formatDb (snapshot.monoRms) << "dB"
           << " peak=" << formatDb (snapshot.monoPeak) << "dB\n";
    output << formatMeterAlertSummary (snapshot);
    return output.str();
}

std::string formatMeterSnapshot (const wave_relay::rt::MeterSnapshot& snapshot)
{
    std::ostringstream output;
    output << sourceMeterRangeText() << ": ";

    if (allFixedSourceRmsInactive (snapshot))
    {
        output << "all source RMS meters inactive";
    }
    else
    {
        for (int channel = 0; channel < fixedSourceMeterChannelCount(); ++channel)
        {
            if (channel > 0)
                output << " ";

            output << sourceChannelLabel (channel)
                   << " RMS=" << formatDb (snapshot.sourceRms[static_cast<size_t> (channel)]) << "dB"
                   << " peak=" << formatDb (snapshot.sourcePeaks[static_cast<size_t> (channel)]) << "dB";
        }
    }

    output << " Mono Monitor Out RMS=" << formatDb (snapshot.monoRms) << "dB"
           << " peak=" << formatDb (snapshot.monoPeak) << "dB";
    output << "\n" << formatMeterAlertSummary (snapshot);
    output << " | source clips:";

    auto anyClip = false;

    for (int channel = 0; channel < fixedSourceMeterChannelCount(); ++channel)
    {
        const auto clips = snapshot.sourceClipCounts[static_cast<size_t> (channel)];

        if (clips <= 0)
            continue;

        anyClip = true;
        output << " " << sourceChannelLabel (channel) << ":" << clips;
    }

    if (! anyClip)
        output << " none";

    output << " | mono clips: " << snapshot.monoClipCount;
    output << " | non-finite: " << snapshot.nonFiniteCount;
    return output.str();
}
} // namespace wave_relay::ui
