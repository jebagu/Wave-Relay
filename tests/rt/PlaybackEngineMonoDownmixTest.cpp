#include "../../Source/rt/PlaybackEngine.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
class TestSource final : public juce::PositionableAudioSource
{
public:
    TestSource (int channels, int samples)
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

void configureMonoEngine (wave_relay::rt::PlaybackEngine& engine,
                          TestSource& source,
                          int sourceChannels,
                          int activeOutputChannels)
{
    engine.prepare (8, 48000.0);
    engine.setOutputModeOutsideCallback (wave_relay::rt::PlaybackOutputMode::monoDownmix);
    engine.setPreparedSource (&source, sourceChannels, activeOutputChannels);
    engine.startOutsideCallback();
}
} // namespace

int main()
{
    auto ok = true;

    {
        TestSource source (1, 8);
        source.setSample (0, 0, 0.5f);
        wave_relay::rt::PlaybackEngine engine;
        configureMonoEngine (engine, source, 1, 2);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        ok = expect (near (outputs[0][0], 0.5f), "mono source should render to output channel 1") && ok;
        ok = expect (near (outputs[1][0], 0.0f), "mono mode should not render a stereo copy") && ok;
    }

    {
        TestSource source (2, 8);
        source.setSample (0, 0, 0.25f);
        source.setSample (1, 0, 0.5f);
        wave_relay::rt::PlaybackEngine engine;
        configureMonoEngine (engine, source, 2, 2);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        ok = expect (near (outputs[0][0], 0.75f), "stereo source should sum deterministically to mono") && ok;
        ok = expect (near (outputs[1][0], 0.0f), "stereo source should not create stereo downmix output") && ok;
    }

    {
        TestSource source (32, 8);

        for (int channel = 0; channel < 32; ++channel)
            source.setSample (channel, 0, 0.01f);

        wave_relay::rt::PlaybackEngine engine;
        configureMonoEngine (engine, source, 32, 2);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        ok = expect (near (outputs[0][0], 0.32f), "32-channel source should include every decoded source channel in mono") && ok;
        ok = expect (near (outputs[1][0], 0.0f), "32-channel mono mode should render only output channel 1") && ok;
    }

    {
        TestSource source (33, 8);
        source.setSample (0, 0, 0.25f);
        source.setSample (32, 0, 0.75f);
        wave_relay::rt::PlaybackEngine engine;
        configureMonoEngine (engine, source, 33, 2);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        ok = expect (near (outputs[0][0], 1.0f), "mono downmix should include source channels above CH031") && ok;
        ok = expect (near (outputs[1][0], 0.0f), "above-32 mono mode should still render only output channel 1") && ok;
    }

    {
        TestSource source (33, 8);
        source.setSample (0, 0, 0.25f);
        source.setSample (32, 0, 0.75f);
        wave_relay::rt::PlaybackEngine engine;

        engine.prepare (8, 48000.0);
        engine.setOutputModeOutsideCallback (wave_relay::rt::PlaybackOutputMode::monoDownmix);
        engine.setPreparedSource (&source, 33, 2);
        engine.prepare (8, 48000.0);
        engine.startOutsideCallback();

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        ok = expect (near (outputs[0][0], 1.0f),
                     "prepare after source install should preserve above-32 mono scratch channels") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "PlaybackEngine mono downmix tests passed.\n";
    return 0;
}
