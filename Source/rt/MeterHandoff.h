#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace wave_relay::rt
{
struct MeterSnapshot final
{
    static constexpr int programChannels = 32;

    std::array<float, programChannels> programPeaks {};
    std::array<int, programChannels> programClipCounts {};
    float monoPeak = 0.0f;
    int monoClipCount = 0;
    int nonFiniteCount = 0;
    std::uint64_t sequence = 0;
};

class MeterHandoff final
{
public:
    static constexpr int programChannels = MeterSnapshot::programChannels;

    MeterHandoff();

    void reset() noexcept;
    void publishSilence() noexcept;

    void publishLatest (float* const* outputChannels,
                        int numOutputChannels,
                        int startSample,
                        const juce::AudioBuffer<float>& sourceBuffer,
                        int readableSourceChannels,
                        int numSamples) noexcept;

    MeterSnapshot readSnapshot() const noexcept;

private:
    std::array<std::atomic<float>, programChannels> programPeaks;
    std::array<std::atomic<int>, programChannels> programClipCounts;
    std::atomic<float> monoPeak { 0.0f };
    std::atomic<int> monoClipCount { 0 };
    std::atomic<int> nonFiniteCount { 0 };
    std::atomic<std::uint64_t> sequence { 0 };
};
} // namespace wave_relay::rt
