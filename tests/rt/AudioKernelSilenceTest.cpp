#include "../../Source/rt/AudioKernel.h"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

namespace
{
bool expect (bool condition, const char* message)
{
    if (condition)
        return true;

    std::cerr << "FAIL: " << message << '\n';
    return false;
}

bool runCase (int blockSize, double sampleRate, int numChannels, int startSample)
{
    constexpr auto guardSamples = 4;
    const auto totalSamples = blockSize + startSample + guardSamples;

    std::vector<std::vector<float>> storage;
    storage.reserve (static_cast<std::size_t> (numChannels));

    std::vector<float*> channels;
    channels.reserve (static_cast<std::size_t> (numChannels));

    for (int channel = 0; channel < numChannels; ++channel)
    {
        storage.emplace_back (static_cast<std::size_t> (totalSamples), 1.0f + static_cast<float> (channel));
        channels.push_back (storage.back().data());
    }

    wave_relay::rt::AudioKernel kernel;
    kernel.prepare (blockSize, sampleRate);
    kernel.renderSilence (channels.data(), numChannels, startSample, blockSize);

    auto ok = true;
    ok = expect (kernel.getPreparedBlockSize() == blockSize, "prepared block size not retained") && ok;
    ok = expect (std::abs (kernel.getPreparedSampleRate() - sampleRate) < 0.001, "prepared sample rate not retained") && ok;

    for (int channel = 0; channel < numChannels; ++channel)
    {
        for (int sample = 0; sample < startSample; ++sample)
            ok = expect (storage[static_cast<std::size_t> (channel)][static_cast<std::size_t> (sample)] != 0.0f,
                         "samples before active region were modified") && ok;

        for (int sample = startSample; sample < startSample + blockSize; ++sample)
            ok = expect (storage[static_cast<std::size_t> (channel)][static_cast<std::size_t> (sample)] == 0.0f,
                         "active region was not silenced") && ok;

        for (int sample = startSample + blockSize; sample < totalSamples; ++sample)
            ok = expect (storage[static_cast<std::size_t> (channel)][static_cast<std::size_t> (sample)] != 0.0f,
                         "samples after active region were modified") && ok;
    }

    kernel.release();
    ok = expect (kernel.getPreparedBlockSize() == 0, "release did not clear block size") && ok;
    ok = expect (kernel.getPreparedSampleRate() == 0.0, "release did not clear sample rate") && ok;

    return ok;
}
} // namespace

int main()
{
    const int blockSizes[] = { 16, 32, 64, 128, 256, 512, 1024, 2048 };
    const double sampleRates[] = { 44100.0, 48000.0, 96000.0 };

    auto ok = true;

    for (auto blockSize : blockSizes)
        for (auto sampleRate : sampleRates)
            ok = runCase (blockSize, sampleRate, 2, 3) && ok;

    if (! ok)
        return 1;

    std::cout << "AudioKernel silence stress passed.\n";
    return 0;
}
