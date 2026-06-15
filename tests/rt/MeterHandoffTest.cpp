#include "../../Source/rt/PlaybackEngine.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
class MeterTestSource final : public juce::PositionableAudioSource
{
public:
    MeterTestSource (int channels, int samples)
        : source (channels, samples)
    {
        source.clear();
    }

    void setSample (int channel, int sample, float value)
    {
        source.setSample (channel, sample, value);
    }

    void prepareToPlay (int, double) override {}
    void releaseResources() override {}

    void getNextAudioBlock (const juce::AudioSourceChannelInfo& info) override
    {
        if (info.buffer == nullptr)
            return;

        for (int channel = 0; channel < info.buffer->getNumChannels(); ++channel)
        {
            auto* const destination = info.buffer->getWritePointer (channel, info.startSample);

            for (int sample = 0; sample < info.numSamples; ++sample)
            {
                const auto sourceSample = position + sample;
                destination[sample] = channel < source.getNumChannels() && sourceSample < source.getNumSamples()
                                      ? source.getSample (channel, static_cast<int> (sourceSample))
                                      : 0.0f;
            }
        }

        position += info.numSamples;
    }

    void setNextReadPosition (juce::int64 newPosition) override { position = newPosition; }
    juce::int64 getNextReadPosition() const override { return position; }
    juce::int64 getTotalLength() const override { return source.getNumSamples(); }
    bool isLooping() const override { return false; }

private:
    juce::AudioBuffer<float> source;
    juce::int64 position = 0;
};

bool expect (bool condition, const char* message)
{
    if (condition)
        return true;

    std::cerr << "FAIL: " << message << '\n';
    return false;
}

bool near (float actual, float expected)
{
    return std::abs (actual - expected) < 0.0001f;
}

std::vector<float*> channelPointers (std::vector<std::vector<float>>& buffers)
{
    std::vector<float*> pointers;
    pointers.reserve (buffers.size());

    for (auto& channel : buffers)
        pointers.push_back (channel.data());

    return pointers;
}
} // namespace

int main()
{
    auto ok = true;

    {
        wave_relay::rt::PlaybackEngine engine;
        MeterTestSource source (32, 8);

        for (int channel = 0; channel < 32; ++channel)
            source.setSample (channel, 0, static_cast<float> (channel + 1) / 32.0f);

        std::vector<std::vector<float>> outputs (32, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 32, 32);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (near (snapshot.programPeaks[0], 1.0f / 32.0f), "CH001 meter should report source channel 1 peak") && ok;
        ok = expect (near (snapshot.programPeaks[31], 1.0f), "CH032 meter should report source channel 32 peak") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        MeterTestSource source (33, 8);
        source.setSample (32, 0, 0.75f);

        std::vector<std::vector<float>> outputs (34, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 33, 34);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (near (snapshot.programPeaks[31], 0.0f), "CH032 program meter should stay silent for source channel 33 only") && ok;
        ok = expect (near (outputs[32][0], 0.0f), "source channel 33 should not route to output channel 33") && ok;
        ok = expect (near (snapshot.monoPeak, 0.75f), "mono meter should include source channel 33 contribution") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        MeterTestSource source (2, 8);
        source.setSample (0, 0, 1.25f);
        source.setSample (1, 0, std::numeric_limits<float>::quiet_NaN());

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (snapshot.programClipCounts[0] == 1, "program meter should count clipping samples") && ok;
        ok = expect (snapshot.monoClipCount == 1, "mono meter should count clipping samples") && ok;
        ok = expect (snapshot.nonFiniteCount > 0, "meter should count non-finite samples") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        std::vector<std::vector<float>> outputs (32, std::vector<float> (8, 1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (near (snapshot.programPeaks[0], 0.0f), "silence should report zero program peak") && ok;
        ok = expect (near (snapshot.monoPeak, 0.0f), "silence should report zero mono peak") && ok;
        ok = expect (snapshot.monoClipCount == 0, "silence should report no mono clips") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "MeterHandoff tests passed.\n";
    return 0;
}
