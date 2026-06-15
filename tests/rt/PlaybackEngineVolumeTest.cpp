#include "../../Source/rt/PlaybackEngine.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
class ConstantSource final : public juce::PositionableAudioSource
{
public:
    ConstantSource (int channels, int samples, float value)
        : source (channels, samples)
    {
        for (int channel = 0; channel < channels; ++channel)
        {
            auto* const data = source.getWritePointer (channel);

            for (int sample = 0; sample < samples; ++sample)
                data[sample] = value;
        }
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
        ConstantSource source (2, 64, 1.0f);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2, 48000.0);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        ok = expect (near (outputs[0][0], 1.0f), "unity gain should preserve channel 1") && ok;
        ok = expect (near (outputs[1][0], 1.0f), "unity gain should preserve channel 2") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        ConstantSource source (2, 2048, 1.0f);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2, 48000.0);
        engine.setMasterGainOutsideCallback (0.5f);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        ok = expect (outputs[0][0] < 1.0f, "non-unity gain should begin smoothing down") && ok;
        ok = expect (outputs[0][7] < outputs[0][0], "smoothed gain should continue moving across the block") && ok;
        ok = expect (outputs[0][7] > 0.5f, "smoothed gain should not jump immediately to the target") && ok;
        ok = expect (near (outputs[0][0], outputs[1][0]), "global gain should apply equally to routed channels") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        ConstantSource source (2, 64, 1.0f);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 0.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2, 48000.0);
        engine.setMasterGainOutsideCallback (-1.0f);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        ok = expect (engine.getMasterGainTarget() == 0.0f, "negative gain target should clamp to silence") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "PlaybackEngine volume tests passed.\n";
    return 0;
}
