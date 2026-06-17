#include "MeterStripComponent.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace wave_relay::ui
{
namespace
{
constexpr float meterFloorDb = -50.0f;
constexpr float meterCeilingDb = 0.0f;
constexpr std::array<float, 6> meterTickDbs { -50.0f, -30.0f, -18.0f, -12.0f, -6.0f, 0.0f };

int sourceMeterChannelCount (const wave_relay::rt::MeterSnapshot& snapshot) noexcept
{
    juce::ignoreUnused (snapshot);
    return wave_relay::rt::MeterSnapshot::maxSourceMeterChannels;
}

float levelToDb (float level) noexcept
{
    if (level <= 0.0f)
        return meterFloorDb;

    return juce::jlimit (meterFloorDb,
                         meterCeilingDb,
                         juce::Decibels::gainToDecibels (std::min (level, 1.0f), meterFloorDb));
}

float dbToNormalised (float db) noexcept
{
    return juce::jmap (juce::jlimit (meterFloorDb, meterCeilingDb, db),
                       meterFloorDb,
                       meterCeilingDb,
                       0.0f,
                       1.0f);
}

float yForDb (juce::Rectangle<float> area, float db) noexcept
{
    return area.getBottom() - dbToNormalised (db) * area.getHeight();
}

juce::Colour meterColourForDb (float db) noexcept
{
    if (db >= -6.0f)
        return juce::Colour (0xffff4d4d);

    if (db >= -18.0f)
        return juce::Colour (0xffffc04d);

    return juce::Colour (0xff35d06f);
}

juce::String labelForCell (const wave_relay::rt::MeterSnapshot& snapshot, int cell)
{
    if (cell < sourceMeterChannelCount (snapshot) - 1)
        return "CH" + juce::String (cell + 1).paddedLeft ('0', 3);

    if (cell == sourceMeterChannelCount (snapshot) - 1)
        return "LFE";

    return "Mono\nMonitor\nOut";
}

float rmsForCell (const wave_relay::rt::MeterSnapshot& snapshot, int cell) noexcept
{
    if (cell < sourceMeterChannelCount (snapshot))
        return snapshot.sourceRms[static_cast<size_t> (cell)];

    return snapshot.monoRms;
}

float peakForCell (const wave_relay::rt::MeterSnapshot& snapshot, int cell) noexcept
{
    if (cell < sourceMeterChannelCount (snapshot))
        return snapshot.sourcePeaks[static_cast<size_t> (cell)];

    return snapshot.monoPeak;
}

int clipsForCell (const wave_relay::rt::MeterSnapshot& snapshot, int cell) noexcept
{
    if (cell < sourceMeterChannelCount (snapshot))
        return snapshot.sourceClipCounts[static_cast<size_t> (cell)];

    return snapshot.monoClipCount;
}

void drawMeterTicks (juce::Graphics& g,
                     juce::Rectangle<float> tickArea,
                     juce::Rectangle<float> meterArea)
{
    g.setFont (juce::FontOptions (7.2f));

    for (auto db : meterTickDbs)
    {
        const auto y = yForDb (meterArea, db);
        const auto alpha = db == 0.0f ? 0.24f : 0.13f;

        g.setColour (db == 0.0f ? juce::Colour (0xffff6868).withAlpha (alpha)
                                : juce::Colours::white.withAlpha (alpha));
        g.drawHorizontalLine (static_cast<int> (std::round (y)),
                              meterArea.getX(),
                              meterArea.getRight());

        g.setColour (juce::Colours::white.withAlpha (db == 0.0f ? 0.54f : 0.38f));
        g.drawText (juce::String (static_cast<int> (db)),
                    tickArea.withCentre (juce::Point<float> (tickArea.getCentreX(), y))
                            .withHeight (10.0f)
                            .toNearestInt(),
                    juce::Justification::centredRight);
    }
}

void drawContinuousMeter (juce::Graphics& g,
                          juce::Rectangle<float> barArea,
                          float rms,
                          float peak,
                          int clipCount)
{
    const auto rmsDb = levelToDb (rms);
    const auto peakDb = levelToDb (peak);
    const auto rmsY = yForDb (barArea, rmsDb);
    const auto peakY = yForDb (barArea, peakDb);
    const auto cornerSize = 2.0f;

    g.setColour (juce::Colour (0xff151a22));
    g.fillRoundedRectangle (barArea, cornerSize);

    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawRoundedRectangle (barArea, cornerSize, 1.0f);

    if (rms > 0.0f && rmsDb > meterFloorDb)
    {
        auto fillArea = barArea.withY (rmsY).withBottom (barArea.getBottom()).reduced (1.0f, 1.0f);

        if (fillArea.getHeight() >= 1.0f)
        {
            juce::ColourGradient fillGradient (meterColourForDb (rmsDb).withAlpha (0.95f),
                                               fillArea.getCentreX(),
                                               fillArea.getY(),
                                               juce::Colour (0xff1ea864).withAlpha (0.85f),
                                               fillArea.getCentreX(),
                                               fillArea.getBottom(),
                                               false);
            fillGradient.addColour (0.45, juce::Colour (0xff35d06f).withAlpha (0.90f));

            g.setGradientFill (fillGradient);
            g.fillRoundedRectangle (fillArea, 1.5f);
        }
    }

    if (peak > 0.0f && peakDb > meterFloorDb)
    {
        const auto markerColour = clipCount > 0 ? juce::Colour (0xffff4d4d)
                                                : juce::Colours::white.withAlpha (0.86f);
        auto peakLine = juce::Rectangle<float> (barArea.getX() + 1.0f,
                                                peakY - 0.75f,
                                                std::max (2.0f, barArea.getWidth() - 2.0f),
                                                1.5f);

        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.fillRect (peakLine.expanded (0.0f, 0.75f));
        g.setColour (markerColour);
        g.fillRect (peakLine);
    }

    if (clipCount > 0)
    {
        const auto cap = barArea.withHeight (4.0f).reduced (1.0f, 0.0f);

        g.setColour (juce::Colour (0xffff4d4d));
        g.fillRoundedRectangle (cap, 1.5f);
        g.drawRoundedRectangle (barArea.expanded (1.0f), cornerSize, 1.5f);
    }
}
} // namespace

MeterStripComponent::MeterStripComponent()
{
    setName ("Source meters CH001-CH030 plus LFE and Mono Monitor Out");
    setOpaque (true);
}

void MeterStripComponent::setSnapshot (const wave_relay::rt::MeterSnapshot& snapshot)
{
    latestSnapshot = snapshot;
    repaint();
}

void MeterStripComponent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff10131a));

    auto bounds = getLocalBounds().reduced (10, 8);

    if (bounds.getWidth() <= 0 || bounds.getHeight() <= 0)
        return;

    auto header = bounds.removeFromTop (16);
    const auto sourceChannels = sourceMeterChannelCount (latestSnapshot);
    g.setColour (juce::Colours::white.withAlpha (0.78f));
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("Source RMS CH001-CH030 + LFE",
                header.removeFromLeft (178),
                juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (9.0f));
    g.drawText ("RMS source activity, not hardware proof", header, juce::Justification::centredRight);

    bounds.removeFromTop (4);

    const auto totalCells = sourceChannels + 1;
    auto scaleGutter = bounds.removeFromLeft (28);
    bounds.removeFromLeft (4);

    const auto labelHeight = 27.0f;
    const auto meterArea = bounds.toFloat().withHeight (static_cast<float> (bounds.getHeight()) - labelHeight - 3.0f);

    if (meterArea.getHeight() <= 0.0f || bounds.getWidth() <= 0)
        return;

    const auto cellWidth = static_cast<float> (bounds.getWidth()) / static_cast<float> (totalCells);

    drawMeterTicks (g, scaleGutter.toFloat(), meterArea);

    for (int cell = 0; cell < totalCells; ++cell)
    {
        const auto x = static_cast<float> (bounds.getX()) + static_cast<float> (cell) * cellWidth;
        auto cellArea = juce::Rectangle<float> (x,
                                                static_cast<float> (bounds.getY()),
                                                cellWidth,
                                                static_cast<float> (bounds.getHeight()))
                            .reduced (1.0f, 0.0f);

        if (cell == sourceChannels)
        {
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.drawVerticalLine (static_cast<int> (cellArea.getX()) - 2,
                                static_cast<float> (bounds.getY()),
                                static_cast<float> (bounds.getBottom()));
        }

        auto barArea = cellArea.withY (meterArea.getY()).withHeight (meterArea.getHeight()).reduced (1.0f, 0.0f);
        const auto clipCount = clipsForCell (latestSnapshot, cell);

        drawContinuousMeter (g,
                             barArea,
                             rmsForCell (latestSnapshot, cell),
                             peakForCell (latestSnapshot, cell),
                             clipCount);

        auto labelArea = cellArea.withY (barArea.getBottom() + 3.0f).withHeight (labelHeight);
        g.setColour (clipCount > 0 ? juce::Colour (0xffff9a9a) : juce::Colours::white.withAlpha (0.74f));
        g.setFont (juce::FontOptions (cell == sourceChannels ? 7.2f : 8.5f,
                                      juce::Font::plain));
        g.drawFittedText (labelForCell (latestSnapshot, cell),
                          labelArea.toNearestInt(),
                          juce::Justification::centred,
                          cell == sourceChannels ? 3 : 1);
    }

    if (latestSnapshot.nonFiniteCount > 0)
    {
        g.setColour (juce::Colour (0xffffc04d));
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText ("non-finite: " + juce::String (latestSnapshot.nonFiniteCount),
                    getLocalBounds().reduced (10, 6),
                    juce::Justification::topRight);
    }
}
} // namespace wave_relay::ui
