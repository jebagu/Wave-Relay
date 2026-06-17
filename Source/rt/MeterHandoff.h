#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace wave_relay::rt
{
struct MeterSnapshot final
{
    static constexpr int maxSourceMeterChannels = 31;

    int sourceMeterChannelCount = maxSourceMeterChannels;
    std::array<float, maxSourceMeterChannels> sourcePeaks {};
    std::array<float, maxSourceMeterChannels> sourceRms {};
    std::array<int, maxSourceMeterChannels> sourceClipCounts {};
    std::array<bool, maxSourceMeterChannels> sourceHasSignal {};
    float monoPeak = 0.0f;
    float monoRms = 0.0f;
    int monoClipCount = 0;
    bool monoHasSignal = false;
    int nonFiniteCount = 0;
    std::uint64_t sequence = 0;
};

class MeterHandoff final
{
public:
    static constexpr int maxSourceMeterChannels = MeterSnapshot::maxSourceMeterChannels;

    MeterHandoff();

    void prepare (int maxBlockSize, double sampleRate);
    void reset() noexcept;
    void publishSilence() noexcept;

    void publishLatest (const juce::AudioBuffer<float>& sourceBuffer,
                        int readableSourceChannels,
                        int numSamples) noexcept;

    MeterSnapshot readSnapshot() const noexcept;

private:
    static constexpr float rmsAttackReleaseMs = 300.0f;
    static constexpr float activityGateLinear = 0.00316227766f; // -50 dBFS

    std::atomic<int> sourceMeterChannelCount { maxSourceMeterChannels };
    std::array<std::atomic<float>, maxSourceMeterChannels> sourcePeaks;
    std::array<std::atomic<float>, maxSourceMeterChannels> sourceRms;
    std::array<std::atomic<int>, maxSourceMeterChannels> sourceClipCounts;
    std::array<std::atomic<bool>, maxSourceMeterChannels> sourceHasSignal;
    std::atomic<float> monoPeak { 0.0f };
    std::atomic<float> monoRms { 0.0f };
    std::atomic<int> monoClipCount { 0 };
    std::atomic<bool> monoHasSignal { false };
    std::atomic<int> nonFiniteCount { 0 };
    std::atomic<std::uint64_t> sequence { 0 };
    juce::dsp::BallisticsFilter<float> sourceRmsFilter;
    juce::dsp::BallisticsFilter<float> monoRmsFilter;
    bool isPrepared = false;
};
} // namespace wave_relay::rt
