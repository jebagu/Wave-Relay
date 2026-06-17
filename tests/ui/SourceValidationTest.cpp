#include "../../Source/ui/SourceValidation.h"

#include <fstream>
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

juce::File fixtureRootFromArgs (int argc, char** argv)
{
    if (argc > 1)
        return juce::File { argv[1] }.getChildFile ("tests/fixtures/generated");

    return juce::File::getCurrentWorkingDirectory().getChildFile ("tests/fixtures/generated");
}

juce::File makeTempFolder (const juce::String& name)
{
    auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                      .getNonexistentChildFile ("wave-relay-" + name, {});
    folder.createDirectory();
    return folder;
}

bool copyChannelFixture (const juce::File& fixtures,
                         const juce::File& destinationFolder,
                         int sourceChannel,
                         const juce::String& destinationName)
{
    const auto sourceName = "CH" + juce::String (sourceChannel).paddedLeft ('0', 3) + ".wav";
    return fixtures.getChildFile ("multi_mono/valid_32")
        .getChildFile (sourceName)
        .copyFileTo (destinationFolder.getChildFile (destinationName));
}
} // namespace

int main (int argc, char** argv)
{
    auto ok = true;
    const auto fixtures = fixtureRootFromArgs (argc, argv);

    {
        const auto result = wave_relay::ui::validateSingleAudioFile (
            fixtures.getChildFile ("single/mono_silence_48k_16bit.wav"));

        ok = expect (result.isValid(), "mono silence should validate") && ok;
        ok = expect (result.sourceChannels == 1, "mono silence should report one channel") && ok;
        ok = expect (result.sampleFrames == 256, "mono silence should report fixture frame count") && ok;
        ok = expect (result.bitsPerSample == 16, "mono silence should report 16-bit depth") && ok;
    }

    {
        const auto result = wave_relay::ui::validateSingleAudioFile (
            fixtures.getChildFile ("single/stereo_amplitude_48k_16bit.wav"));

        ok = expect (result.isValid(), "stereo amplitude should validate") && ok;
        ok = expect (result.sourceChannels == 2, "stereo amplitude should report two channels") && ok;
        ok = expect (result.routedOneToOneChannels == 2, "stereo should route two 1:1 channels") && ok;
    }

    {
        const auto result = wave_relay::ui::validateSingleAudioFile (
            fixtures.getChildFile ("single/interleaved_32ch_channel_walk_48k_16bit.wav"));

        ok = expect (result.isValid(), "32-channel interleaved file should validate") && ok;
        ok = expect (result.sourceChannels == 32, "32-channel file should report 32 channels") && ok;
        ok = expect (result.routedOneToOneChannels == 31, "32-channel file should route first 31 channels") && ok;
        ok = expect (result.ignoredOneToOneChannels == 1, "32-channel file should warn about one ignored channel") && ok;
    }

    {
        const auto result = wave_relay::ui::validateSingleAudioFile (
            fixtures.getChildFile ("single/interleaved_33ch_channel_walk_48k_16bit.wav"));

        ok = expect (result.isValid(), "33-channel interleaved file should validate with warning") && ok;
        ok = expect (result.sourceChannels == 33, "33-channel file should report 33 channels") && ok;
        ok = expect (result.routedOneToOneChannels == 31, "33-channel file should route first 31 channels") && ok;
        ok = expect (result.ignoredOneToOneChannels == 2, "33-channel file should warn about two ignored 1:1 channels") && ok;
        ok = expect (! result.warnings.empty(), "33-channel file should include a warning") && ok;

        const auto summary = wave_relay::ui::formatSourceValidationSummary (
            result,
            fixtures.getChildFile ("single/interleaved_33ch_channel_walk_48k_16bit.wav")
                .getFullPathName()
                .toStdString());
        ok = expect (summary.find ("Validation: valid") != std::string::npos,
                     "source summary should include validation status") && ok;
        ok = expect (summary.find ("Channels: 33 source, 31 1:1 routed, 2 ignored") != std::string::npos,
                     "source summary should include routed and ignored channels") && ok;
        ok = expect (summary.find ("Mono inclusion: 33 channel(s)") != std::string::npos,
                     "source summary should include mono inclusion count") && ok;
        ok = expect (summary.find ("16-bit PCM") != std::string::npos,
                     "source summary should include format category") && ok;
    }

    {
        const auto result = wave_relay::ui::validateMultiMonoFolder (
            fixtures.getChildFile ("multi_mono/valid_32"));

        ok = expect (result.isValid(), "valid 32-file multi-mono folder should validate") && ok;
        ok = expect (result.sourceChannels == 32, "valid multi-mono folder should report 32 channels") && ok;
        ok = expect (result.routedOneToOneChannels == 31,
                     "valid multi-mono folder should route first 31 channels") && ok;
        ok = expect (result.ignoredOneToOneChannels == 1,
                     "valid multi-mono folder should warn about CH032 being ignored in 1:1") && ok;
        ok = expect (result.channelFiles.size() == 32, "valid multi-mono folder should preserve 32 ordered files") && ok;
        ok = expect (! result.channelFiles.empty() && result.channelFiles.front().channelNumber == 1,
                     "valid multi-mono folder should start at CH001") && ok;
        ok = expect (! result.channelFiles.empty() && result.channelFiles.back().channelNumber == 32,
                     "valid multi-mono folder should end at CH032") && ok;
    }

    {
        const auto folder = makeTempFolder ("flexible-ch-token-valid");
        ok = expect (copyChannelFixture (fixtures, folder, 1, "mix_CH001_take.wav"), "should copy CH001 flexible fixture") && ok;
        ok = expect (copyChannelFixture (fixtures, folder, 2, "Room_ch002.wav"), "should copy CH002 flexible fixture") && ok;

        const auto result = wave_relay::ui::validateMultiMonoFolder (folder);
        ok = expect (result.isValid(), "flexible CH### token folder should validate") && ok;
        ok = expect (result.sourceChannels == 2, "flexible CH### token folder should report two channels") && ok;
        ok = expect (result.channelFiles.size() == 2, "flexible CH### token folder should preserve two ordered files") && ok;
        ok = expect (! result.channelFiles.empty() && result.channelFiles.front().channelNumber == 1,
                     "flexible CH### token folder should start at CH001") && ok;
        folder.deleteRecursively();
    }

    {
        const auto folder = makeTempFolder ("flexible-ch-token-ambiguous");
        ok = expect (copyChannelFixture (fixtures, folder, 1, "mix_CH001_CH002.wav"), "should copy ambiguous token fixture") && ok;

        const auto result = wave_relay::ui::validateMultiMonoFolder (folder);
        ok = expect (! result.isValid(), "filename with multiple CH### tokens should fail") && ok;
        folder.deleteRecursively();
    }

    {
        const auto folder = makeTempFolder ("flexible-ch-token-gap");
        ok = expect (copyChannelFixture (fixtures, folder, 2, "prefix_CH002.wav"), "should copy gap CH002 fixture") && ok;
        ok = expect (copyChannelFixture (fixtures, folder, 3, "prefix_CH003.wav"), "should copy gap CH003 fixture") && ok;

        const auto result = wave_relay::ui::validateMultiMonoFolder (folder);
        ok = expect (! result.isValid(), "folder missing CH001 should fail contiguous ordering") && ok;
        folder.deleteRecursively();
    }

    {
        const auto folder = makeTempFolder ("flexible-ch-token-duplicate");
        ok = expect (copyChannelFixture (fixtures, folder, 1, "left_CH001.wav"), "should copy duplicate CH001 fixture A") && ok;
        ok = expect (copyChannelFixture (fixtures, folder, 1, "right_CH001.wav"), "should copy duplicate CH001 fixture B") && ok;

        const auto result = wave_relay::ui::validateMultiMonoFolder (folder);
        ok = expect (! result.isValid(), "duplicate CH### channel numbers should fail") && ok;
        folder.deleteRecursively();
    }

    {
        const auto result = wave_relay::ui::validateMultiMonoFolder (
            fixtures.getChildFile ("multi_mono/mismatched_sample_count"));

        ok = expect (! result.isValid(), "mismatched sample count multi-mono folder should fail") && ok;
    }

    {
        const auto folder = fixtures.getChildFile ("multi_mono/valid_32");
        const auto result = wave_relay::ui::makeDeferredMultiMonoFolderSelection (folder);

        ok = expect (! result.isValid(), "deferred multi-mono folder selection should not validate yet") && ok;
        ok = expect (wave_relay::ui::sourceValidationStatusName (result.status) == "pending",
                     "deferred multi-mono folder selection should be pending") && ok;
        ok = expect (result.kind == wave_relay::ui::SourceKind::multiMonoFolder,
                     "deferred multi-mono folder selection should preserve source kind") && ok;
        ok = expect (! result.warnings.empty(), "deferred multi-mono folder selection should explain deferred scan") && ok;
    }

    {
        const auto result = wave_relay::ui::validateMultiMonoFolder (
            fixtures.getChildFile ("multi_mono/mixed_bit_depth"));

        ok = expect (! result.isValid(), "mixed bit-depth multi-mono folder should fail") && ok;
    }

    {
        const auto result = wave_relay::ui::validateMultiMonoFolder (
            fixtures.getChildFile ("multi_mono/sample_rate_mismatch"));

        ok = expect (! result.isValid(), "sample-rate-mismatched multi-mono folder should fail before SRC alignment exists") && ok;
    }

    {
        const auto invalidPath = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                     .getChildFile ("wave-relay-invalid-source.wav");

        {
            std::ofstream output { invalidPath.getFullPathName().toStdString(), std::ios::binary };
            output << "not a wav";
        }

        const auto result = wave_relay::ui::validateSingleAudioFile (invalidPath);
        ok = expect (! result.isValid(), "invalid WAV-like file should fail gracefully") && ok;
        invalidPath.deleteFile();
    }

    {
        const auto unsupportedPath = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                         .getChildFile ("wave-relay-unsupported-source.txt");

        {
            std::ofstream output { unsupportedPath.getFullPathName().toStdString(), std::ios::binary };
            output << "not a supported source";
        }

        const auto result = wave_relay::ui::validateSingleAudioFile (unsupportedPath);
        ok = expect (! result.isValid(), "unsupported source extension should fail gracefully") && ok;
        ok = expect (result.summary == "Source file is not a WAV-family file.",
                     "unsupported source should report a clear error") && ok;
        unsupportedPath.deleteFile();
    }

    if (! ok)
        return 1;

    std::cout << "SourceValidation tests passed.\n";
    return 0;
}
