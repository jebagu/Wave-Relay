#include "../../Source/rt/PlaybackEngine.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
class CountingPositionableSource final : public juce::PositionableAudioSource
{
public:
    CountingPositionableSource (int channels, int samples)
        : source (channels, samples)
    {
        for (int channel = 0; channel < channels; ++channel)
        {
            auto* const data = source.getWritePointer (channel);

            for (int sample = 0; sample < samples; ++sample)
                data[sample] = static_cast<float> ((channel + 1) * 1000 + sample);
        }
    }

    void prepareToPlay (int, double) override {}
    void releaseResources() override {}

    void getNextAudioBlock (const juce::AudioSourceChannelInfo& info) override
    {
        ++pullCount;

        if (info.buffer == nullptr)
            return;

        for (int channel = 0; channel < info.buffer->getNumChannels(); ++channel)
        {
            auto* const destination = info.buffer->getWritePointer (channel, info.startSample);

            for (int sample = 0; sample < info.numSamples; ++sample)
            {
                const auto sourceSample = position + sample;
                destination[sample] = sourceSample < source.getNumSamples() && channel < source.getNumChannels()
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

    int getPullCount() const noexcept { return pullCount; }

private:
    juce::AudioBuffer<float> source;
    juce::int64 position = 0;
    int pullCount = 0;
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

bool near (float actual, float expected)
{
    return std::abs (actual - expected) < 0.0001f;
}
} // namespace

int main()
{
    auto ok = true;

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (31, 128);
        std::vector<std::vector<float>> outputs (34, std::vector<float> (16, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (16, 48000.0);
        engine.setPreparedSource (&source, 31, 34);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 16);

        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::playing,
                     "31-channel source should play when output capacity is sufficient") && ok;

        for (int channel = 0; channel < 31; ++channel)
            ok = expect (near (outputs[static_cast<size_t> (channel)][3],
                               static_cast<float> ((channel + 1) * 1000 + 3)),
                         "31-channel source should map channel N to output N") && ok;

        ok = expect (near (outputs[31][3], 0.0f), "output channel 32 should remain silent") && ok;
        ok = expect (near (outputs[32][3], 0.0f), "output channel 33 should remain silent") && ok;
        ok = expect (near (outputs[33][3], 0.0f), "output channel 34 should remain silent") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (33, 128);
        std::vector<std::vector<float>> outputs (34, std::vector<float> (16, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (16, 48000.0);
        engine.setPreparedSource (&source, 33, 34);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 16);

        ok = expect (engine.getState().routedChannels == 31,
                     "33-channel source should route only first 31 channels in 1:1 mode") && ok;
        ok = expect (near (outputs[30][5], 31005.0f), "channel 31 should map normally") && ok;
        ok = expect (near (outputs[31][5], 0.0f), "source channel 32 should not reach output channel 32") && ok;
        ok = expect (near (outputs[32][5], 0.0f), "source channel 33 should not reach output channel 33") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (31, 128);
        std::vector<std::vector<float>> outputs (32, std::vector<float> (16, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (16, 48000.0);
        engine.setPreparedSource (&source, 31, 30);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 16);

        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::playing,
                     "partial output capacity should still play available 1:1 channels") && ok;
        ok = expect (source.getPullCount() == 1, "partial 1:1 playback should pull source audio") && ok;
        ok = expect (near (outputs[0][3], 1003.0f), "partial 1:1 playback should render CH001 to output 1") && ok;
        ok = expect (near (outputs[29][3], 30003.0f), "partial 1:1 playback should render the last active output channel") && ok;
        ok = expect (near (outputs[30][3], 0.0f), "partial 1:1 playback should leave inactive LFE output silent") && ok;
        ok = expect (near (outputs[31][3], 0.0f), "partial 1:1 playback should leave unavailable output channels silent") && ok;

        engine.setActiveOutputChannelsOutsideCallback (31);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 16);
        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::playing,
                     "outside-callback active output width changes should keep 1:1 playback running") && ok;
        ok = expect (near (outputs[30][3], 31019.0f), "full-width repair should render LFE/CH031 to output 31") && ok;
        ok = expect (near (outputs[31][3], 0.0f), "full-width repair should keep output 32 silent") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (32, 128);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (16, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (16, 48000.0);
        engine.setPreparedSource (&source, 32, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 16);

        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::playing,
                     "32-channel source should play partially on a stereo output with fixed 31-channel source meters") && ok;
        ok = expect (near (outputs[0][3], 1003.0f), "stereo partial 1:1 should map CH001 to output 1") && ok;
        ok = expect (near (outputs[1][3], 2003.0f), "stereo partial 1:1 should map CH002 to output 2") && ok;

        const auto snapshot = engine.readMeterSnapshot();
        ok = expect (snapshot.sourceMeterChannelCount == 31,
                     "stereo partial 1:1 should still publish all 31 source meter slots") && ok;
        ok = expect (near (snapshot.sourcePeaks[0], 1015.0f),
                     "stereo partial source meter should show decoded CH001 activity") && ok;
        ok = expect (near (snapshot.sourcePeaks[30], 31015.0f),
                     "stereo partial LFE source meter should show decoded channel 31 activity beyond hardware output") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (2, 128);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2);
        ok = expect (engine.getNextReadPosition() == 0, "prepared transport position should start at zero") && ok;
        ok = expect (engine.getSourceLengthSamples() == 128, "prepared transport should publish source length") && ok;
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (source.getNextReadPosition() == 8, "source should advance after playback render") && ok;
        ok = expect (engine.getNextReadPosition() == 8, "engine progress should advance after playback render") && ok;
        ok = expect (engine.getState().nextReadPosition == 8, "engine state should expose progress") && ok;

        engine.stopOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (source.getNextReadPosition() == 8, "stopped playback should not advance source") && ok;
        ok = expect (engine.getNextReadPosition() == 8, "paused playback should preserve progress") && ok;

        ok = expect (engine.requestSeekOutsideCallback (3), "seek should be accepted outside callback") && ok;
        ok = expect (engine.getNextReadPosition() == 3, "seek should update progress outside callback") && ok;
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (near (outputs[0][0], 1003.0f), "playback should resume from seek target") && ok;
        ok = expect (engine.getNextReadPosition() == 11, "progress should advance from seek target") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (2, 128);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (engine.getNextReadPosition() == 8,
                     "device-release setup should advance before release") && ok;

        engine.releaseAudioDeviceResources();
        ok = expect (engine.hasPreparedSource(),
                     "device resource release should preserve prepared source") && ok;
        ok = expect (engine.isPlayRequested(),
                     "device resource release should preserve play intent") && ok;
        ok = expect (engine.getNextReadPosition() == 8,
                     "device resource release should preserve source position") && ok;

        ok = expect (engine.requestSeekOutsideCallback (3),
                     "seek after device resource release should still be accepted") && ok;
        engine.prepare (8, 48000.0);
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::playing,
                     "reprepare after device release should resume playing") && ok;
        ok = expect (near (outputs[0][0], 1003.0f),
                     "render after device release and seek should start at seek target") && ok;
        ok = expect (engine.getNextReadPosition() == 11,
                     "render after device release and seek should advance from target") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (2, 128);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2);
        ok = expect (! engine.isPlayRequested(), "prepared transport should begin stopped") && ok;

        engine.startOutsideCallback();
        ok = expect (engine.isPlayRequested(), "play should request callback rendering") && ok;
        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::playing,
                     "play should publish playing status") && ok;

        engine.stopOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (! engine.isPlayRequested(), "pause/stop should clear play request") && ok;
        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::stopped,
                     "pause/stop should publish stopped status") && ok;
        ok = expect (near (outputs[0][0], 0.0f), "stopped transport should render silence") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource firstSource (2, 128);
        CountingPositionableSource replacementSource (2, 128);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&firstSource, 2, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (firstSource.getNextReadPosition() == 8,
                     "playing source should advance before replacement") && ok;

        engine.clearPreparedSource();
        engine.setPreparedSource (&replacementSource, 2, 2);
        ok = expect (engine.getNextReadPosition() == 0,
                     "source replacement should reset transport progress") && ok;
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (! engine.isPlayRequested(), "source replacement should leave transport stopped") && ok;
        ok = expect (replacementSource.getPullCount() == 0,
                     "replacement source should not be pulled until play is requested again") && ok;
        ok = expect (near (outputs[0][0], 0.0f), "replacement while playing should silence output") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (2, 10);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (8, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::playing,
                     "source should still be playing before end") && ok;
        ok = expect (engine.getNextReadPosition() == 8, "progress should reach first block end before source end") && ok;

        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (engine.getNextReadPosition() == 10, "progress should clamp to source length at end") && ok;
        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::ended,
                     "source end should publish ended status") && ok;
        ok = expect (! engine.isPlayRequested(), "source end should clear play request") && ok;

        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 8);
        ok = expect (near (outputs[0][0], 0.0f), "ended transport should render silence on later callbacks") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        ok = expect (! engine.requestSeekOutsideCallback (10),
                     "seek should fail when no prepared source is installed") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (2, 128);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2);
        engine.startOutsideCallback();
        engine.release();

        ok = expect (! engine.hasPreparedSource(), "full engine release should clear prepared source") && ok;
        ok = expect (! engine.isPlayRequested(), "full engine release should clear play intent") && ok;
        ok = expect (engine.getSourceLengthSamples() == 0, "full engine release should clear source length") && ok;
        ok = expect (! engine.requestSeekOutsideCallback (10),
                     "seek should fail after full engine release") && ok;
    }

    {
        wave_relay::rt::PlaybackEngine engine;
        CountingPositionableSource source (2, 128);
        std::vector<std::vector<float>> outputs (2, std::vector<float> (32, -1.0f));
        auto pointers = channelPointers (outputs);

        engine.prepare (8, 48000.0);
        engine.setPreparedSource (&source, 2, 2);
        engine.startOutsideCallback();
        engine.renderOneToOne (pointers.data(), static_cast<int> (pointers.size()), 0, 32);

        ok = expect (engine.getState().status == wave_relay::rt::OneToOnePlaybackStatus::blockTooLarge,
                     "oversized callback block should render silence instead of resizing") && ok;
        ok = expect (source.getPullCount() == 0, "oversized block should not pull source audio") && ok;
        ok = expect (near (outputs[0][0], 0.0f), "oversized block should output silence") && ok;
    }

    if (! ok)
        return 1;

    std::cout << "PlaybackEngine 1:1 tests passed.\n";
    return 0;
}
