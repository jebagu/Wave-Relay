#include "../../Source/rt/PlaybackEngine.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

namespace
{
class HeadlessAcceptanceSource final : public juce::PositionableAudioSource
{
public:
    HeadlessAcceptanceSource (int channels, int samples)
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
                          HeadlessAcceptanceSource& source,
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
        HeadlessAcceptanceSource source (33, 8);
        source.setSample (0, 0, 0.25f);
        source.setSample (1, 0, 0.30f);
        source.setSample (32, 0, 0.40f);
        source.setSample (7, 0, std::numeric_limits<float>::quiet_NaN());
        source.setSample (0, 1, -0.10f);
        source.setSample (32, 1, -0.20f);

        wave_relay::rt::PlaybackEngine engine;
        configureMonoEngine (engine, source, 33, 2);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 7.0f));
        auto pointers = channelPointers (outputs);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto state = engine.getState();
        const auto snapshot = engine.readMeterSnapshot();

        ok = expect (state.status == wave_relay::rt::OneToOnePlaybackStatus::ended, "one-block headless render should reach ended status") && ok;
        ok = expect (state.routedChannels == 1, "mono mode should require only output channel 1") && ok;
        ok = expect (near (outputs[0][0], 0.95f), "channel 1 should contain the summed mono monitor signal") && ok;
        ok = expect (near (outputs[0][1], -0.30f), "channel 1 should render subsequent summed samples") && ok;
        ok = expect (near (outputs[1][0], 0.0f), "channel 2 should be cleared and silent") && ok;
        ok = expect (near (outputs[1][1], 0.0f), "channel 2 should stay silent across the block") && ok;
        ok = expect (near (outputs[1][7], 0.0f), "channel 2 should not retain stale sample data") && ok;
        ok = expect (snapshot.sourceMeterChannelCount == 31, "source meters should keep the fixed 31-slot surface") && ok;
        ok = expect (near (snapshot.sourcePeaks[0], 0.25f), "CH001 source meter should reflect decoded source channel 1") && ok;
        ok = expect (near (snapshot.sourcePeaks[1], 0.30f), "CH002 source meter should reflect decoded source channel 2") && ok;
        ok = expect (near (snapshot.monoPeak, 0.95f), "mono meter should match the headless mono acceptance signal") && ok;
        ok = expect (snapshot.nonFiniteCount == 1, "non-finite source samples should be counted and silenced") && ok;
    }

    {
        HeadlessAcceptanceSource source (2, 8);
        source.setSample (0, 0, 0.25f);
        source.setSample (1, 0, 0.25f);

        wave_relay::rt::PlaybackEngine engine;
        configureMonoEngine (engine, source, 2, 0);

        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, 3.0f));
        auto pointers = channelPointers (outputs);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);

        const auto state = engine.getState();
        const auto snapshot = engine.readMeterSnapshot();

        ok = expect (state.status == wave_relay::rt::OneToOnePlaybackStatus::blockedInsufficientOutputs, "headless gate should catch insufficient active output capacity") && ok;
        ok = expect (near (outputs[0][0], 0.0f), "blocked render should clear output channel 1") && ok;
        ok = expect (near (outputs[1][0], 0.0f), "blocked render should clear output channel 2") && ok;
        ok = expect (snapshot.sourceMeterChannelCount == 31, "blocked render should keep 31 visible source meter slots") && ok;
        ok = expect (near (snapshot.sourcePeaks[0], 0.25f), "blocked render should still publish decoded CH001 source peak") && ok;
        ok = expect (snapshot.sourceRms[0] > 0.0f, "blocked render should still publish decoded CH001 RMS source activity") && ok;
        ok = expect (near (snapshot.monoPeak, 0.5f), "blocked render should still publish decoded mono source peak") && ok;
        ok = expect (engine.getNextReadPosition() == 0, "blocked source-meter tap should not advance transport progress") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "PlaybackEngine headless acceptance tests passed.\n";
    return 0;
}
