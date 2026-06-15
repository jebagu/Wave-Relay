#include "../../Source/rt/PlaybackEngine.h"

#include <chrono>
#include <cmath>
#include <iostream>
#include <sys/resource.h>
#include <vector>

namespace
{
class ConstantPositionableSource final : public juce::PositionableAudioSource
{
public:
    ConstantPositionableSource (int channels, int samples)
        : source (channels, samples)
    {
        for (int channel = 0; channel < channels; ++channel)
            source.clear (channel, 0, samples);

        for (int channel = 0; channel < channels; ++channel)
        {
            auto* const data = source.getWritePointer (channel);

            for (int sample = 0; sample < samples; ++sample)
                data[sample] = static_cast<float> ((channel + 1) * 0.001);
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
                const auto readPosition = (position + sample) % source.getNumSamples();
                destination[sample] = source.getSample (channel, static_cast<int> (readPosition));
            }
        }

        position = (position + info.numSamples) % source.getNumSamples();
    }

    void setNextReadPosition (juce::int64 newPosition) override { position = newPosition; }
    juce::int64 getNextReadPosition() const override { return position; }
    juce::int64 getTotalLength() const override { return source.getNumSamples(); }
    bool isLooping() const override { return true; }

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

std::vector<float*> channelPointers (std::vector<std::vector<float>>& buffers)
{
    std::vector<float*> pointers;
    pointers.reserve (buffers.size());

    for (auto& channel : buffers)
        pointers.push_back (channel.data());

    return pointers;
}

long long maxResidentBytes()
{
    rusage usage {};

    if (getrusage (RUSAGE_SELF, &usage) != 0)
        return 0;

#if defined(__APPLE__)
    return static_cast<long long> (usage.ru_maxrss);
#else
    return static_cast<long long> (usage.ru_maxrss) * 1024LL;
#endif
}
} // namespace

int main()
{
    constexpr int channelCount = 32;
    constexpr int blockSize = 128;
    constexpr int sourceSamples = 4096;
    constexpr int warmupIterations = 512;
    constexpr int measuredIterations = 8192;

    auto ok = true;
    wave_relay::rt::PlaybackEngine engine;
    ConstantPositionableSource source (channelCount, sourceSamples);
    std::vector<std::vector<float>> outputs (channelCount, std::vector<float> (blockSize, 0.0f));
    auto pointers = channelPointers (outputs);

    engine.prepare (blockSize, 48000.0);
    engine.setPreparedSource (&source, channelCount, channelCount);
    engine.startOutsideCallback();

    for (int iteration = 0; iteration < warmupIterations; ++iteration)
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, blockSize);

    const auto beforeBytes = maxResidentBytes();
    const auto start = std::chrono::steady_clock::now();

    for (int iteration = 0; iteration < measuredIterations; ++iteration)
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, blockSize);

    const auto oneToOneEnd = std::chrono::steady_clock::now();

    engine.setOutputModeOutsideCallback (wave_relay::rt::PlaybackOutputMode::monoDownmix);

    for (int iteration = 0; iteration < measuredIterations; ++iteration)
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, blockSize);

    const auto monoEnd = std::chrono::steady_clock::now();
    const auto afterBytes = maxResidentBytes();

    const auto oneToOneMicros = std::chrono::duration_cast<std::chrono::microseconds> (oneToOneEnd - start).count();
    const auto monoMicros = std::chrono::duration_cast<std::chrono::microseconds> (monoEnd - oneToOneEnd).count();
    const auto oneToOneAverage = static_cast<double> (oneToOneMicros) / static_cast<double> (measuredIterations);
    const auto monoAverage = static_cast<double> (monoMicros) / static_cast<double> (measuredIterations);

    ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::ended,
                 "finite hardening source should publish ended status after measured render loops") && ok;
    ok = expect (std::isfinite (oneToOneAverage) && oneToOneAverage < 5000.0,
                 "1:1 average render time should stay below hardening threshold") && ok;
    ok = expect (std::isfinite (monoAverage) && monoAverage < 5000.0,
                 "mono average render time should stay below hardening threshold") && ok;

    if (! ok)
        return 1;

    std::cout << "PlaybackEngine hardening tests passed.\n"
              << "1:1 average render time: " << oneToOneAverage << " us for "
              << channelCount << " channels x " << blockSize << " samples.\n"
              << "Mono average render time: " << monoAverage << " us for "
              << channelCount << " channels x " << blockSize << " samples.\n"
              << "Max resident bytes before/after measured render loops: "
              << beforeBytes << " / " << afterBytes << ".\n";

    return 0;
}
