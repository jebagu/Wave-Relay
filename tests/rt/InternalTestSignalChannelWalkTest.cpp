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

bool nearlyEqual (float actual, float expected)
{
    return std::fabs (actual - expected) < 0.000001f;
}
} // namespace

int main()
{
    constexpr int channelCount = wave_relay::rt::maxChannelWalkOutputs;
    constexpr int samplesPerChannel = 5;
    constexpr int guardSamples = 3;
    constexpr int totalSignalSamples = channelCount * samplesPerChannel;
    constexpr int totalSamples = totalSignalSamples + (2 * guardSamples);
    constexpr float amplitude = 0.25f;

    std::vector<std::vector<float>> storage;
    storage.reserve (static_cast<std::size_t> (channelCount));

    std::vector<float*> channels;
    channels.reserve (static_cast<std::size_t> (channelCount));

    for (int channel = 0; channel < channelCount; ++channel)
    {
        storage.emplace_back (static_cast<std::size_t> (totalSamples), -1.0f);
        channels.push_back (storage.back().data());
    }

    wave_relay::rt::AudioKernel kernel;
    kernel.prepare (7, 48000.0);
    kernel.prepareChannelWalkTestSignal ({ channelCount, samplesPerChannel, amplitude, 240.0, 3.0 });

    int renderedSamples = 0;
    const int blockSizes[] = { 7, 11, 13, 17 };
    auto blockIndex = 0;

    while (renderedSamples < totalSignalSamples)
    {
        const auto requestedBlock = blockSizes[blockIndex % 4];
        const auto blockSize = requestedBlock < (totalSignalSamples - renderedSamples)
                                   ? requestedBlock
                                   : totalSignalSamples - renderedSamples;

        kernel.renderChannelWalkTestSignal (channels.data(),
                                            channelCount,
                                            guardSamples + renderedSamples,
                                            blockSize);

        renderedSamples += blockSize;
        ++blockIndex;
    }

    auto ok = true;

    for (int channel = 0; channel < channelCount; ++channel)
    {
        for (int sample = 0; sample < guardSamples; ++sample)
            ok = expect (nearlyEqual (storage[static_cast<std::size_t> (channel)][static_cast<std::size_t> (sample)], -1.0f),
                         "leading guard sample was modified") && ok;

        for (int sample = guardSamples + totalSignalSamples; sample < totalSamples; ++sample)
            ok = expect (nearlyEqual (storage[static_cast<std::size_t> (channel)][static_cast<std::size_t> (sample)], -1.0f),
                         "trailing guard sample was modified") && ok;
    }

    for (int frame = 0; frame < totalSignalSamples; ++frame)
    {
        const auto expectedChannel = frame / samplesPerChannel;
        auto activeCount = 0;

        for (int channel = 0; channel < channelCount; ++channel)
        {
            const auto value = storage[static_cast<std::size_t> (channel)]
                                      [static_cast<std::size_t> (guardSamples + frame)];

            if (channel == expectedChannel)
            {
                ok = expect (nearlyEqual (std::fabs (value), amplitude), "active channel has wrong amplitude") && ok;

                if (! nearlyEqual (value, 0.0f))
                    ++activeCount;
            }
            else
            {
                ok = expect (nearlyEqual (value, 0.0f), "inactive channel was not silent") && ok;
            }
        }

        ok = expect (activeCount == 1, "frame did not contain exactly one active channel") && ok;
    }

    ok = expect (kernel.getChannelWalkCurrentChannelIndex() == 0, "channel walk did not wrap to CH001") && ok;

    if (! ok)
        return 1;

    std::cout << "Internal test signal channel walk passed.\n";
    return 0;
}
