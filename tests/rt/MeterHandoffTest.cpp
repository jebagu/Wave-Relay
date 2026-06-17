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
        MeterTestSource source (31, 8);

        for (int channel = 0; channel < 31; ++channel)
            source.setSample (channel, 0, static_cast<float> (channel + 1) / 31.0f);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 31, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (snapshot.sourceMeterChannelCount == 31,
                     "31-channel source should publish 31 source meters on stereo output") && ok;
        ok = expect (near (snapshot.sourcePeaks[0], 1.0f / 31.0f),
                     "CH001 source meter should report source channel 1 peak") && ok;
        ok = expect (near (snapshot.sourcePeaks[30], 1.0f),
                     "LFE source meter should report source channel 31 peak") && ok;
        ok = expect (near (outputs[0][0], 1.0f / 31.0f), "stereo output should render CH001") && ok;
        ok = expect (near (outputs[1][0], 2.0f / 31.0f), "stereo output should render CH002") && ok;
    }

    {
        constexpr auto samples = 48000;
        wave_relay::rt::PlaybackEngine engine;
        MeterTestSource source (1, samples);

        for (int sample = 0; sample < samples; ++sample)
            source.setSample (0, sample, 0.5f);

        std::vector<std::vector<float>> outputs (1, std::vector<float> (samples, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (samples, 48000.0);
        engine.setPreparedSource (&source, 1, 1);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, samples);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (near (snapshot.sourceRms[0], 0.5f), "sustained CH001 source RMS should settle near the source level") && ok;
        ok = expect (snapshot.sourceHasSignal[0], "sustained CH001 source RMS should cross the activity gate") && ok;
    }

    {
        constexpr auto samples = 48000;
        wave_relay::rt::PlaybackEngine engine;
        MeterTestSource source (1, samples);

        for (int sample = 0; sample < samples; ++sample)
            source.setSample (0, sample, 0.001f);

        std::vector<std::vector<float>> outputs (1, std::vector<float> (samples, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (samples, 48000.0);
        engine.setPreparedSource (&source, 1, 1);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, samples);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (snapshot.sourceRms[0] > 0.0f, "low-level CH001 source RMS should still be measured") && ok;
        ok = expect (! snapshot.sourceHasSignal[0], "low-level CH001 source RMS should stay below the activity gate") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        MeterTestSource source (30, 8);
        source.setSample (29, 0, 0.5f);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 30, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (snapshot.sourceMeterChannelCount == 31, "30-channel source should still publish 31 visible source meter slots") && ok;
        ok = expect (near (snapshot.sourcePeaks[29], 0.5f), "CH030 source meter should report source channel 30 peak") && ok;
        ok = expect (near (snapshot.sourcePeaks[30], 0.0f), "missing LFE source meter slot should remain silent") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        MeterTestSource source (2, 8);
        source.setSample (0, 0, 0.25f);
        source.setSample (1, 0, 0.5f);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setOutputModeOutsideCallback (wave_relay::rt::PlaybackOutputMode::monoDownmix);
        engine.setPreparedSource (&source, 2, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (snapshot.sourceMeterChannelCount == 31, "stereo source should keep all 31 source meter slots visible in mono mode") && ok;
        ok = expect (near (snapshot.sourcePeaks[0], 0.25f), "CH001 source meter should report original source channel 1") && ok;
        ok = expect (near (snapshot.sourcePeaks[1], 0.5f), "CH002 source meter should report original source channel 2") && ok;
        ok = expect (near (snapshot.sourcePeaks[30], 0.0f), "missing LFE source meter should remain silent for stereo source") && ok;
        ok = expect (near (snapshot.monoPeak, 0.75f), "mono meter should report the summed monitor signal") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        MeterTestSource source (32, 8);
        source.setSample (31, 0, 0.75f);

        std::vector<std::vector<float>> outputs (34, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 32, 34);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (snapshot.sourceMeterChannelCount == 31, "source meters should cap visible channels at CH031") && ok;
        ok = expect (near (snapshot.sourcePeaks[30], 0.0f), "LFE source meter should stay silent for source channel 32 only") && ok;
        ok = expect (near (snapshot.monoPeak, 0.75f), "mono meter should include source channels above CH031") && ok;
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
        ok = expect (snapshot.sourceMeterChannelCount == 31, "clip/non-finite source should keep all 31 source meter slots visible") && ok;
        ok = expect (snapshot.sourceClipCounts[0] == 1, "source meter should count clipping samples") && ok;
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
        ok = expect (snapshot.sourceMeterChannelCount == 31, "silence should keep all 31 source meter slots visible") && ok;
        ok = expect (near (snapshot.sourcePeaks[0], 0.0f), "silence should report zero source peak") && ok;
        ok = expect (near (snapshot.monoPeak, 0.0f), "silence should report zero mono peak") && ok;
        ok = expect (snapshot.monoClipCount == 0, "silence should report no mono clips") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "MeterHandoff tests passed.\n";
    return 0;
}
