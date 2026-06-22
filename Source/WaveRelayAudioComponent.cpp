#include "WaveRelayAudioComponent.h"

#include "BuildInfo.h"

#include <algorithm>
#include <cstdint>
#include <sstream>

namespace
{
void configurePanel (juce::GroupComponent& panel, const juce::String& title)
{
    panel.setText (title);
    panel.setColour (juce::GroupComponent::outlineColourId, juce::Colours::white.withAlpha (0.25f));
    panel.setColour (juce::GroupComponent::textColourId, juce::Colours::white.withAlpha (0.88f));
}

void configureBodyLabel (juce::Label& label, float size)
{
    label.setJustificationType (juce::Justification::topLeft);
    label.setFont (juce::FontOptions (size));
    label.setMinimumHorizontalScale (0.72f);
}

std::string joinWarnings (const std::vector<std::string>& warnings)
{
    std::ostringstream output;

    for (std::size_t i = 0; i < warnings.size(); ++i)
    {
        if (i != 0)
            output << "\n";

        output << "- " << warnings[i];
    }

    return output.str();
}

bool isStableRuntimeGraphState (wave_relay::ui::PlaybackGraphState state) noexcept
{
    return state == wave_relay::ui::PlaybackGraphState::ReadyStopped
           || state == wave_relay::ui::PlaybackGraphState::Playing
           || state == wave_relay::ui::PlaybackGraphState::Paused
           || state == wave_relay::ui::PlaybackGraphState::Ended;
}

std::string formatTransportStatus (wave_relay::ui::PlaybackGraphState graphState,
                                   const wave_relay::rt::OneToOnePlaybackState& engineState)
{
    if (engineState.status == wave_relay::rt::OneToOnePlaybackStatus::blockTooLarge)
        return "Transport: blocked - callback block too large\nGraph: " + wave_relay::ui::playbackGraphStateName (graphState);

    std::string text;

    switch (graphState)
    {
        case wave_relay::ui::PlaybackGraphState::NoSource:
            text = "Transport: stopped - no prepared source";
            break;
        case wave_relay::ui::PlaybackGraphState::PreparingSource:
            text = "Transport: preparing source";
            break;
        case wave_relay::ui::PlaybackGraphState::ReplacingSource:
            text = "Transport: replacing source";
            break;
        case wave_relay::ui::PlaybackGraphState::ReadyStopped:
            text = "Transport: stopped";
            break;
        case wave_relay::ui::PlaybackGraphState::Playing:
            text = "Transport: playing";
            break;
        case wave_relay::ui::PlaybackGraphState::Paused:
            text = "Transport: paused";
            break;
        case wave_relay::ui::PlaybackGraphState::Ended:
            text = "Transport: ended";
            break;
        case wave_relay::ui::PlaybackGraphState::InvalidSource:
            text = "Transport: stopped - invalid source";
            break;
        case wave_relay::ui::PlaybackGraphState::BlockedInsufficientOutputs:
            text = "Transport: blocked - no active output channels";
            break;
        case wave_relay::ui::PlaybackGraphState::BlockedSrcUnavailable:
            text = "Transport: blocked - SRC unavailable";
            break;
        case wave_relay::ui::PlaybackGraphState::BlockedNoOutputDevice:
            text = "Transport: blocked - no output device";
            break;
    }

    return text + "\nGraph: " + wave_relay::ui::playbackGraphStateName (graphState);
}

std::string firstLine (const std::string& text)
{
    const auto newline = text.find ('\n');
    return newline == std::string::npos ? text : text.substr (0, newline);
}

std::string fileNameForDisplay (const std::string& path)
{
    if (path.empty())
        return {};

    const auto slash = path.find_last_of ("/\\");
    return slash == std::string::npos ? path : path.substr (slash + 1);
}

std::string valueOrDash (const std::string& value)
{
    return value.empty() ? "-" : value;
}

std::string formatSampleRate (double sampleRate)
{
    if (sampleRate <= 0.0)
        return "-";

    std::ostringstream output;
    output << static_cast<int> (sampleRate);
    return output.str() + " Hz";
}

std::string formatDuration (std::int64_t sampleFrames, double sampleRate)
{
    if (sampleFrames <= 0 || sampleRate <= 0.0)
        return "--:--";

    const auto totalSeconds = static_cast<int> (static_cast<double> (sampleFrames) / sampleRate);
    const auto minutes = totalSeconds / 60;
    const auto seconds = totalSeconds % 60;

    std::ostringstream output;
    output << minutes << ":";
    if (seconds < 10)
        output << "0";
    output << seconds;
    return output.str();
}

std::string currentTrackTitle (bool hasSelectedSource,
                               const std::string& sourcePath,
                               const wave_relay::ui::MetadataSidecarResult& sidecar)
{
    if (! sidecar.title.empty())
        return sidecar.title;

    const auto fileName = fileNameForDisplay (sourcePath);
    if (! fileName.empty())
        return fileName;

    return hasSelectedSource ? "Selected source" : "No source selected";
}

std::string formatNowPlayingSummary (bool hasSelectedSource,
                                     const std::string& sourcePath,
                                     const wave_relay::ui::SourceValidationResult& source,
                                     const wave_relay::ui::MetadataSidecarResult& sidecar)
{
    std::ostringstream output;
    output << currentTrackTitle (hasSelectedSource, sourcePath, sidecar) << "\n";
    output << "Artist: " << valueOrDash (sidecar.artist) << "\n";
    output << "Album: " << valueOrDash (sidecar.album) << "\n";

    if (hasSelectedSource)
    {
        output << source.sourceChannels << " ch"
               << "  " << formatSampleRate (source.sampleRate)
               << "  " << formatDuration (source.sampleFrames, source.sampleRate);
    }
    else
    {
        output << "Open a WAV file or CH### folder.";
    }

    return output.str();
}

std::string formatQueueSummary (bool hasSelectedSource,
                                const std::string& sourcePath,
                                const wave_relay::ui::SourceValidationResult& source,
                                const wave_relay::ui::MetadataSidecarResult& sidecar)
{
    if (! hasSelectedSource)
        return "Queue is empty.\nUse Open WAV file or Open CH### folder to prepare the first item.";

    std::ostringstream output;
    output << "01  Current  " << currentTrackTitle (hasSelectedSource, sourcePath, sidecar) << "\n";
    output << "Artist: " << valueOrDash (sidecar.artist)
           << "  Album: " << valueOrDash (sidecar.album) << "\n";
    output << wave_relay::ui::sourceValidationStatusName (source.status)
           << "  " << source.sourceChannels << " ch"
           << "  " << formatSampleRate (source.sampleRate)
           << "  " << formatDuration (source.sampleFrames, source.sampleRate) << "\n";
    output << "Full multi-item queue support is reserved for the playlist/package slice.";

    return output.str();
}

std::string formatAlbumArtPlaceholder (const wave_relay::ui::MetadataSidecarResult& sidecar)
{
    if (! sidecar.albumArtPath.empty() && sidecar.albumArtExists)
        return "Album Art\n" + fileNameForDisplay (sidecar.albumArtPath);

    if (! sidecar.albumArtPath.empty())
        return "Album Art\nPlaceholder\n" + fileNameForDisplay (sidecar.albumArtPath);

    return "Album Art\nPlaceholder";
}

std::string formatRailTruth (wave_relay::ui::PlaybackGraphState graphState,
                             const wave_relay::ui::PlaybackStatusSummary& playback,
                             const wave_relay::ui::DeviceStatusInput& device,
                             const wave_relay::rt::PlaybackOutputMode outputMode,
                             const std::string& transportStatus)
{
    std::ostringstream output;
    output << firstLine (transportStatus) << "\n";
    output << "Graph: " << wave_relay::ui::playbackGraphStateName (graphState) << "\n";
    output << "Mode: "
           << (outputMode == wave_relay::rt::PlaybackOutputMode::oneToOne ? "1:1 discrete" : "Mono monitor")
           << "\n";
    output << "Bit-perfect: " << (playback.bitPerfect ? "yes" : "no") << "\n";

    if (device.currentDeviceName.empty())
        output << "Device: none";
    else
        output << "Device: " << device.currentDeviceName << " (" << device.activeOutputChannels << " active)";

    return output.str();
}
} // namespace

WaveRelayAudioComponent::WaveRelayAudioComponent()
{
    juce::PropertiesFile::Options options;
    options.applicationName = "Wave Relay";
    options.filenameSuffix = "settings";
    options.osxLibrarySubFolder = "Application Support";
    options.folderName = "Sonic Sphere";
    options.storageFormat = juce::PropertiesFile::storeAsXML;
    appProperties.setStorageParameters (options);
    loadMeterOutputSettings();

    title.setText ("Wave Relay", juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    addAndMakeVisible (title);

    buildLabel.setText (wave_relay::app::buildLabel(), juce::dontSendNotification);
    buildLabel.setJustificationType (juce::Justification::centred);
    buildLabel.setFont (juce::FontOptions (12.0f));
    buildLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.72f));
    addAndMakeVisible (buildLabel);

    status.setText ("Audio callback active: prepared-source 1:1, explicit mono monitor, smoothed master-volume, and transport controls. Mono monitor is local audition only, not bit-perfect production output.",
                    juce::dontSendNotification);
    status.setJustificationType (juce::Justification::topLeft);
    status.setFont (juce::FontOptions (12.0f));
    status.setMinimumHorizontalScale (0.72f);
    addAndMakeVisible (status);

    configurePanel (transportRailPanel, "Transport");
    configurePanel (devicePanel, "Output Device");
    configurePanel (sourcePanel, "Source Open");
    configurePanel (playbackPanel, "Playback Truth");
    configurePanel (meterOutputPanel, "Meter Outputs");
    configurePanel (metadataPanel, "Source Metadata");
    configurePanel (meterPanel, "Meters");
    configurePanel (warningPanel, "Warnings");
    configurePanel (reportPanel, "Validation Report");
    configurePanel (queuePanel, "Track Queue");
    addAndMakeVisible (transportRailPanel);
    addAndMakeVisible (workspaceTabs);

    workspaceTabs.setTabBarDepth (34);
    workspaceTabs.addTab ("Files / Queue", juce::Colour (0xff151820), &filesQueueTab, false);
    workspaceTabs.addTab ("Meters", juce::Colour (0xff151820), &metersTab, false);
    workspaceTabs.addTab ("Settings", juce::Colour (0xff151820), &settingsTab, false);
    workspaceTabs.addTab ("Diagnostics", juce::Colour (0xff151820), &diagnosticsTab, false);

    filesQueueTab.addAndMakeVisible (sourcePanel);
    filesQueueTab.addAndMakeVisible (queuePanel);
    settingsTab.addAndMakeVisible (devicePanel);
    settingsTab.addAndMakeVisible (meterOutputPanel);
    settingsTab.addAndMakeVisible (playbackPanel);
    diagnosticsTab.addAndMakeVisible (metadataPanel);
    diagnosticsTab.addAndMakeVisible (warningPanel);
    diagnosticsTab.addAndMakeVisible (reportPanel);
    metersTab.addAndMakeVisible (meterPanel);

    albumArtPlaceholder.setText ("Album Art\nPlaceholder", juce::dontSendNotification);
    albumArtPlaceholder.setJustificationType (juce::Justification::centred);
    albumArtPlaceholder.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    albumArtPlaceholder.setMinimumHorizontalScale (0.72f);
    albumArtPlaceholder.setColour (juce::Label::backgroundColourId, juce::Colour (0xff1d222b));
    albumArtPlaceholder.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.74f));
    addAndMakeVisible (albumArtPlaceholder);

    configureBodyLabel (nowPlayingStatus, 12.0f);
    nowPlayingStatus.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.9f));
    addAndMakeVisible (nowPlayingStatus);

    configureBodyLabel (deviceStatus, 13.0f);
    outputDeviceSelector.setTextWhenNothingSelected ("Select output device");
    outputDeviceSelector.setTextWhenNoChoicesAvailable ("No output devices");
    outputDeviceSelector.addListener (this);
    addAndMakeVisible (outputDeviceSelector);
    addAndMakeVisible (deviceStatus);

    openFileButton.setButtonText ("Open WAV file");
    openFileButton.addListener (this);
    addAndMakeVisible (openFileButton);

    openFolderButton.setButtonText ("Open CH### folder");
    openFolderButton.addListener (this);
    addAndMakeVisible (openFolderButton);

    configureBodyLabel (sourceStatus, 12.0f);
    addAndMakeVisible (sourceStatus);

    configureBodyLabel (queueStatus, 12.0f);
    addAndMakeVisible (queueStatus);

    volumeLabel.setText ("Master volume", juce::dontSendNotification);
    volumeLabel.setJustificationType (juce::Justification::centredLeft);
    volumeLabel.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    addAndMakeVisible (volumeLabel);

    volumeSlider.setRange (0.0, 2.0, 0.001);
    volumeSlider.setValue (1.0, juce::dontSendNotification);
    volumeSlider.setTextValueSuffix ("x");
    volumeSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    volumeSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 72, 24);
    volumeSlider.addListener (this);
    addAndMakeVisible (volumeSlider);

    playButton.setButtonText ("Play");
    playButton.addListener (this);
    addAndMakeVisible (playButton);

    pauseButton.setButtonText ("Pause");
    pauseButton.addListener (this);
    addAndMakeVisible (pauseButton);

    stopButton.setButtonText ("Stop");
    stopButton.addListener (this);
    addAndMakeVisible (stopButton);

    outputModeLabel.setText ("Output mode", juce::dontSendNotification);
    outputModeLabel.setJustificationType (juce::Justification::centredLeft);
    outputModeLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (outputModeLabel);

    oneToOneModeButton.setButtonText ("1:1 discrete");
    oneToOneModeButton.setClickingTogglesState (true);
    oneToOneModeButton.setRadioGroupId (1001);
    oneToOneModeButton.addListener (this);
    addAndMakeVisible (oneToOneModeButton);

    monoModeButton.setButtonText ("Mono downmix");
    monoModeButton.setClickingTogglesState (true);
    monoModeButton.setRadioGroupId (1001);
    monoModeButton.addListener (this);
    addAndMakeVisible (monoModeButton);

    seekLabel.setText ("Seek", juce::dontSendNotification);
    seekLabel.setJustificationType (juce::Justification::centredLeft);
    seekLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (seekLabel);

    seekSlider.setRange (0.0, 1.0, 1.0);
    seekSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    seekSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 76, 22);
    seekSlider.addListener (this);
    addAndMakeVisible (seekSlider);

    seekReadoutLabel.setText ("00:00.000 / 00:00.000", juce::dontSendNotification);
    seekReadoutLabel.setJustificationType (juce::Justification::centredLeft);
    seekReadoutLabel.setFont (juce::FontOptions (11.0f));
    seekReadoutLabel.setMinimumHorizontalScale (0.72f);
    addAndMakeVisible (seekReadoutLabel);

    configureBodyLabel (playbackStatus, 14.0f);
    addAndMakeVisible (playbackStatus);

    appMeterSourceLabel.setText ("App meter reads", juce::dontSendNotification);
    appMeterSourceLabel.setJustificationType (juce::Justification::centredLeft);
    appMeterSourceLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (appMeterSourceLabel);

    appMeterSourceSelector.addItem ("Source lane meters", 1);
    appMeterSourceSelector.setTextWhenNothingSelected ("Source lane meters");
    appMeterSourceSelector.addListener (this);
    addAndMakeVisible (appMeterSourceSelector);

    telemetryOutputLabel.setText ("Orbisonic telemetry publishes", juce::dontSendNotification);
    telemetryOutputLabel.setJustificationType (juce::Justification::centredLeft);
    telemetryOutputLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (telemetryOutputLabel);

    telemetryOutputSelector.addItem ("Source lane meters", 1);
    telemetryOutputSelector.setTextWhenNothingSelected ("Source lane meters");
    telemetryOutputSelector.addListener (this);
    addAndMakeVisible (telemetryOutputSelector);

    configureBodyLabel (meterOutputStatus, 12.0f);
    addAndMakeVisible (meterOutputStatus);

    configureBodyLabel (metadataStatus, 13.0f);
    addAndMakeVisible (metadataStatus);

    configureBodyLabel (meterStatus, 10.0f);
    meterStatus.setMinimumHorizontalScale (0.72f);
    addAndMakeVisible (meterStatus);

    configureBodyLabel (railMeterStatus, 10.0f);
    railMeterStatus.setMinimumHorizontalScale (0.6f);
    addAndMakeVisible (railMeterStatus);

    configureBodyLabel (warningStatus, 12.0f);
    warningStatus.setColour (juce::Label::textColourId, juce::Colours::khaki);
    addAndMakeVisible (warningStatus);

    configureBodyLabel (railWarningStatus, 11.0f);
    railWarningStatus.setColour (juce::Label::textColourId, juce::Colours::khaki);
    addAndMakeVisible (railWarningStatus);

    reportButton.setButtonText ("Copy CSV report");
    reportButton.addListener (this);
    addAndMakeVisible (reportButton);

    configureBodyLabel (reportStatus, 12.0f);
    addAndMakeVisible (reportStatus);

    filesQueueTab.addAndMakeVisible (openFileButton);
    filesQueueTab.addAndMakeVisible (openFolderButton);
    filesQueueTab.addAndMakeVisible (sourceStatus);
    filesQueueTab.addAndMakeVisible (queueStatus);
    settingsTab.addAndMakeVisible (outputDeviceSelector);
    settingsTab.addAndMakeVisible (deviceStatus);
    settingsTab.addAndMakeVisible (appMeterSourceLabel);
    settingsTab.addAndMakeVisible (appMeterSourceSelector);
    settingsTab.addAndMakeVisible (telemetryOutputLabel);
    settingsTab.addAndMakeVisible (telemetryOutputSelector);
    settingsTab.addAndMakeVisible (meterOutputStatus);
    settingsTab.addAndMakeVisible (playbackStatus);
    diagnosticsTab.addAndMakeVisible (metadataStatus);
    diagnosticsTab.addAndMakeVisible (warningStatus);
    diagnosticsTab.addAndMakeVisible (reportButton);
    diagnosticsTab.addAndMakeVisible (reportStatus);
    metersTab.addAndMakeVisible (meterStrip);
    metersTab.addAndMakeVisible (meterStatus);

    setSize (1240, 780);
    deviceManager.initialise (0, 2, nullptr, true);
    deviceManager.addChangeListener (this);
    attachAudioCallbackIfNeeded();
    updateDeviceStatus();
    updateSourceStatus();
    updateMetadataStatus();
    updatePlaybackStatus();
    updateMeterOutputControls();
    updateMeterOutputStatus();
    updateMeterStatus();
    updateWarningStatus();
    updateReportStatus();
    updateTransportControls();
    updateOutputModeControls();
    startTimerHz (wave_relay::ui::recommendedMeterDisplayPollHz());
}

WaveRelayAudioComponent::~WaveRelayAudioComponent()
{
    stopTimer();
    outputDeviceSelector.removeListener (this);
    reportButton.removeListener (this);
    seekSlider.removeListener (this);
    monoModeButton.removeListener (this);
    oneToOneModeButton.removeListener (this);
    stopButton.removeListener (this);
    pauseButton.removeListener (this);
    playButton.removeListener (this);
    openFolderButton.removeListener (this);
    openFileButton.removeListener (this);
    volumeSlider.removeListener (this);
    deviceManager.removeChangeListener (this);
    clearRuntimeSourceOutsideCallback (false);
}

void WaveRelayAudioComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    lastPreparedBlockSize = samplesPerBlockExpected;
    lastPreparedSampleRate = sampleRate;
    kernel.prepare (samplesPerBlockExpected, sampleRate);
    playbackEngine.prepare (samplesPerBlockExpected, sampleRate);
}

void WaveRelayAudioComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (bufferToFill.buffer == nullptr)
        return;

    playbackEngine.renderOneToOne (bufferToFill.buffer->getArrayOfWritePointers(),
                                   bufferToFill.buffer->getNumChannels(),
                                   bufferToFill.startSample,
                                   bufferToFill.numSamples);
}

void WaveRelayAudioComponent::releaseResources()
{
    playbackEngine.releaseAudioDeviceResources();
    kernel.release();
}

void WaveRelayAudioComponent::attachAudioCallbackIfNeeded()
{
    if (audioCallbackAttached)
        return;

    audioSourcePlayer.setSource (this);
    deviceManager.addAudioCallback (&audioSourcePlayer);
    audioCallbackAttached = true;
}

void WaveRelayAudioComponent::detachAudioCallbackIfNeeded()
{
    if (! audioCallbackAttached)
    {
        audioSourcePlayer.setSource (nullptr);
        return;
    }

    deviceManager.removeAudioCallback (&audioSourcePlayer);
    audioCallbackAttached = false;
    audioSourcePlayer.setSource (nullptr);
}

void WaveRelayAudioComponent::resized()
{
    auto area = getLocalBounds().reduced (18);
    auto rail = area.removeFromLeft (318);
    area.removeFromLeft (16);

    transportRailPanel.setBounds (rail);
    workspaceTabs.setBounds (area);

    auto railContent = rail.reduced (18, 24);
    title.setBounds (railContent.removeFromTop (34));
    buildLabel.setBounds (railContent.removeFromTop (18));
    railContent.removeFromTop (6);

    const auto artSide = std::min (railContent.getWidth(), 150);
    const auto artSlot = railContent.removeFromTop (artSide);
    albumArtPlaceholder.setBounds (artSlot.withSizeKeepingCentre (artSide, artSide));
    railContent.removeFromTop (8);

    nowPlayingStatus.setBounds (railContent.removeFromTop (76));
    railContent.removeFromTop (6);

    auto transportButtons = railContent.removeFromTop (30);
    const auto buttonWidth = (transportButtons.getWidth() - 12) / 3;
    playButton.setBounds (transportButtons.removeFromLeft (buttonWidth));
    transportButtons.removeFromLeft (6);
    pauseButton.setBounds (transportButtons.removeFromLeft (buttonWidth));
    transportButtons.removeFromLeft (6);
    stopButton.setBounds (transportButtons);
    railContent.removeFromTop (6);

    auto seekArea = railContent.removeFromTop (28);
    seekLabel.setBounds (seekArea.removeFromLeft (46));
    seekSlider.setBounds (seekArea);
    seekReadoutLabel.setBounds (railContent.removeFromTop (16));
    railContent.removeFromTop (6);

    auto volumeArea = railContent.removeFromTop (32);
    volumeLabel.setBounds (volumeArea.removeFromLeft (96));
    volumeSlider.setBounds (volumeArea);
    railContent.removeFromTop (6);

    auto modeArea = railContent.removeFromTop (28);
    outputModeLabel.setBounds (modeArea.removeFromLeft (82));
    oneToOneModeButton.setBounds (modeArea.removeFromLeft (96));
    modeArea.removeFromLeft (6);
    monoModeButton.setBounds (modeArea);
    railContent.removeFromTop (8);

    status.setBounds (railContent.removeFromTop (88));
    railContent.removeFromTop (6);
    railWarningStatus.setBounds (railContent.removeFromTop (60));
    railContent.removeFromTop (6);
    railMeterStatus.setBounds (railContent);

    auto filesArea = filesQueueTab.getLocalBounds().reduced (16);
    sourcePanel.setBounds (filesArea.removeFromTop (220));
    filesArea.removeFromTop (12);
    queuePanel.setBounds (filesArea);

    auto sourceContent = sourcePanel.getBounds().reduced (18, 24);
    auto sourceButtons = sourceContent.removeFromTop (30);
    openFileButton.setBounds (sourceButtons.removeFromLeft (118));
    sourceButtons.removeFromLeft (8);
    openFolderButton.setBounds (sourceButtons.removeFromLeft (150));
    sourceContent.removeFromTop (10);
    sourceStatus.setBounds (sourceContent);
    queueStatus.setBounds (queuePanel.getBounds().reduced (18, 24));

    auto settingsArea = settingsTab.getLocalBounds().reduced (16);
    devicePanel.setBounds (settingsArea.removeFromTop (260));
    settingsArea.removeFromTop (12);
    meterOutputPanel.setBounds (settingsArea.removeFromTop (176));
    settingsArea.removeFromTop (12);
    playbackPanel.setBounds (settingsArea);

    auto deviceContent = devicePanel.getBounds().reduced (18, 24);
    outputDeviceSelector.setBounds (deviceContent.removeFromTop (30));
    deviceContent.removeFromTop (10);
    deviceStatus.setBounds (deviceContent);

    auto meterOutputContent = meterOutputPanel.getBounds().reduced (18, 24);
    auto appMeterRow = meterOutputContent.removeFromTop (30);
    appMeterSourceLabel.setBounds (appMeterRow.removeFromLeft (168));
    appMeterSourceSelector.setBounds (appMeterRow.removeFromLeft (220));
    meterOutputContent.removeFromTop (8);
    auto telemetryRow = meterOutputContent.removeFromTop (30);
    telemetryOutputLabel.setBounds (telemetryRow.removeFromLeft (212));
    telemetryOutputSelector.setBounds (telemetryRow.removeFromLeft (220));
    meterOutputContent.removeFromTop (8);
    meterOutputStatus.setBounds (meterOutputContent);

    playbackStatus.setBounds (playbackPanel.getBounds().reduced (18, 24));

    auto diagnosticsArea = diagnosticsTab.getLocalBounds().reduced (16);
    auto topDiagnostics = diagnosticsArea.removeFromTop (180);
    const auto diagnosticPanelWidth = (topDiagnostics.getWidth() - 12) / 2;
    warningPanel.setBounds (topDiagnostics.removeFromLeft (diagnosticPanelWidth));
    topDiagnostics.removeFromLeft (12);
    reportPanel.setBounds (topDiagnostics);
    diagnosticsArea.removeFromTop (12);

    auto lowerDiagnostics = diagnosticsArea.removeFromTop (190);
    metadataPanel.setBounds (lowerDiagnostics);

    warningStatus.setBounds (warningPanel.getBounds().reduced (18, 24));
    auto reportContent = reportPanel.getBounds().reduced (18, 24);
    reportButton.setBounds (reportContent.removeFromTop (30).removeFromLeft (150));
    reportContent.removeFromTop (8);
    reportStatus.setBounds (reportContent);
    metadataStatus.setBounds (metadataPanel.getBounds().reduced (18, 24));

    auto metersArea = metersTab.getLocalBounds().reduced (16);
    meterPanel.setBounds (metersArea);
    auto meterContent = meterPanel.getBounds().reduced (18, 24);
    constexpr int meterStatusHeight = 26;
    constexpr int meterStatusGap = 6;
    constexpr int maxMeterStripHeight = 320;
    const auto availableMeterStripHeight = std::max (0, meterContent.getHeight() - meterStatusHeight - meterStatusGap);
    const auto aspectMeterStripHeight = static_cast<int> (static_cast<float> (meterContent.getWidth()) * 0.42f);
    const auto cappedMeterStripHeight = std::min (maxMeterStripHeight, aspectMeterStripHeight);
    const auto meterStripHeight = std::min (availableMeterStripHeight, cappedMeterStripHeight);
    const auto meterBlockHeight = meterStripHeight + meterStatusGap + meterStatusHeight;
    meterContent.removeFromTop (std::max (0, (meterContent.getHeight() - meterBlockHeight) / 2));
    meterStrip.setBounds (meterContent.removeFromTop (meterStripHeight));
    meterContent.removeFromTop (meterStatusGap);
    meterStatus.setBounds (meterContent.removeFromTop (meterStatusHeight));
}

void WaveRelayAudioComponent::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    if (source == &deviceManager && ! outputDeviceSwitchInProgress)
        updateDeviceStatus();
}

void WaveRelayAudioComponent::timerCallback()
{
    updatePlaybackStatus();
    updateMeterStatus();
    publishOrbisonicSourceLaneTelemetry();
}

void WaveRelayAudioComponent::sliderValueChanged (juce::Slider* slider)
{
    if (slider == &volumeSlider)
    {
        playbackEngine.setMasterGainOutsideCallback (static_cast<float> (volumeSlider.getValue()));
        updatePlaybackStatus();
    }
    else if (slider == &seekSlider && ! updatingSeekSlider)
    {
        updateSeekProgressDisplay();

        if (! seekDragInProgress)
            seekRuntimeSourceOutsideCallback (static_cast<juce::int64> (seekSlider.getValue()));
    }
}

void WaveRelayAudioComponent::sliderDragStarted (juce::Slider* slider)
{
    if (slider == &seekSlider)
        seekDragInProgress = true;
}

void WaveRelayAudioComponent::sliderDragEnded (juce::Slider* slider)
{
    if (slider != &seekSlider)
        return;

    seekDragInProgress = false;
    seekRuntimeSourceOutsideCallback (static_cast<juce::int64> (seekSlider.getValue()));
}

void WaveRelayAudioComponent::buttonClicked (juce::Button* button)
{
    if (button == &playButton)
    {
        if (runtimeTransportIsAvailable())
        {
            const auto policyState = evaluateCurrentGraphPolicy();
            if (wave_relay::ui::playbackGraphStateIsBlocked (policyState))
            {
                playbackEngine.stopOutsideCallback();
                playbackGraphState = policyState;
                updatePlaybackStatus();
                updateTransportControls();
                return;
            }

            const auto state = playbackEngine.getState();
            if (playbackGraphState == wave_relay::ui::PlaybackGraphState::Ended
                || state.status == wave_relay::rt::OneToOnePlaybackStatus::ended
                || (state.sourceLengthSamples > 0 && state.nextReadPosition >= state.sourceLengthSamples))
            {
                seekRuntimeSourceOutsideCallback (0);
            }

            playbackEngine.startOutsideCallback();
            playbackGraphState = wave_relay::ui::PlaybackGraphState::Playing;
            updatePlaybackStatus();
            updateTransportControls();
        }
        else
        {
            playbackGraphState = wave_relay::ui::PlaybackGraphState::NoSource;
            updatePlaybackStatus();
        }
    }
    else if (button == &pauseButton)
    {
        pauseRuntimeSourceOutsideCallback();
    }
    else if (button == &stopButton)
    {
        stopRuntimeSourceOutsideCallback();
    }
    else if (button == &oneToOneModeButton)
    {
        setOutputModeOutsideCallback (wave_relay::rt::PlaybackOutputMode::oneToOne);
    }
    else if (button == &monoModeButton)
    {
        setOutputModeOutsideCallback (wave_relay::rt::PlaybackOutputMode::monoDownmix);
    }
    else if (button == &reportButton)
    {
        const auto snapshot = buildCurrentReportSnapshot();
        juce::SystemClipboard::copyTextToClipboard (wave_relay::ui::formatValidationReportCsv (snapshot));
        reportStatus.setText (wave_relay::ui::formatValidationReportPreview (snapshot)
                                  + "\nCopied to clipboard.",
                              juce::dontSendNotification);
    }
    else if (button == &openFileButton)
    {
        juce::Component::SafePointer<WaveRelayAudioComponent> safeThis { this };
        sourceOpenCoordinator.chooseSingleAudioFile ([safeThis] (const std::string& path)
                                                     {
                                                         if (auto* self = safeThis.getComponent())
                                                         {
                                                             if (path.empty())
                                                                 return;

                                                             const auto preparing = self->sourcePreparationCoordinator.beginSingleFilePreparation (
                                                                 path,
                                                                 [safeThis] (wave_relay::ui::SourcePreparationSnapshot snapshot)
                                                                 {
                                                                     if (auto* target = safeThis.getComponent())
                                                                         target->applySourcePreparationSnapshot (snapshot);
                                                                 });
                                                             self->applySourcePreparationSnapshot (preparing);
                                                         }
                                                     });
    }
    else if (button == &openFolderButton)
    {
        juce::Component::SafePointer<WaveRelayAudioComponent> safeThis { this };
        sourceOpenCoordinator.chooseMultiMonoFolder ([safeThis] (const std::string& path)
                                                     {
                                                         if (auto* self = safeThis.getComponent())
                                                         {
                                                             if (path.empty())
                                                                 return;

                                                             const auto preparing = self->sourcePreparationCoordinator.beginMultiMonoFolderPreparation (
                                                                 path,
                                                                 [safeThis] (wave_relay::ui::SourcePreparationSnapshot snapshot)
                                                                 {
                                                                     if (auto* target = safeThis.getComponent())
                                                                         target->applySourcePreparationSnapshot (snapshot);
                                                                 });
                                                             self->applySourcePreparationSnapshot (preparing);
                                                         }
                                                     });
    }
}

void WaveRelayAudioComponent::comboBoxChanged (juce::ComboBox* comboBox)
{
    if (comboBox == &appMeterSourceSelector || comboBox == &telemetryOutputSelector)
    {
        meterOutputSettings.appMeterReads = wave_relay::ui::MeterStreamKind::sourceLaneMeters;
        meterOutputSettings.orbisonicTelemetryPublishes = wave_relay::ui::MeterStreamKind::sourceLaneMeters;
        saveMeterOutputSettings();
        updateMeterOutputControls();
        updateMeterOutputStatus();
        return;
    }

    if (comboBox != &outputDeviceSelector || updatingOutputDeviceSelector)
        return;

    const auto selectedId = outputDeviceSelector.getSelectedId();
    const auto selectedIndex = selectedId - 1;

    if (selectedIndex < 0
        || selectedIndex >= static_cast<int> (latestDeviceInput.availableOutputDeviceNames.size()))
        return;

    applySelectedOutputDeviceOutsideCallback (
        juce::String (latestDeviceInput.availableOutputDeviceNames[static_cast<std::size_t> (selectedIndex)]));
}

wave_relay::ui::DeviceStatusInput WaveRelayAudioComponent::collectDeviceStatus()
{
    wave_relay::ui::DeviceStatusInput input;

    if (auto* device = deviceManager.getCurrentAudioDevice())
    {
        input.currentDeviceName = device->getName().toStdString();
        input.currentDeviceType = device->getTypeName().toStdString();
        input.availableOutputChannels = device->getOutputChannelNames().size();
        input.activeOutputChannels = device->getActiveOutputChannels().countNumberOfSetBits();
        input.sampleRate = device->getCurrentSampleRate();
        input.bufferSizeSamples = device->getCurrentBufferSizeSamples();
    }

    for (auto* deviceType : deviceManager.getAvailableDeviceTypes())
    {
        if (deviceType == nullptr)
            continue;

        deviceType->scanForDevices();

        for (const auto& name : deviceType->getDeviceNames (false))
            input.availableOutputDeviceNames.push_back (name.toStdString());
    }

    return input;
}

wave_relay::ui::PlaybackStatusInput WaveRelayAudioComponent::collectPlaybackStatus() const
{
    wave_relay::ui::PlaybackStatusInput input;
    const auto state = playbackEngine.getState();

    input.sourcePrepared = runtimeSourceConnected && state.sourceChannels > 0;
    input.hasOutputDevice = latestDeviceSummary.hasCurrentDevice;
    input.outputMode = currentOutputMode;
    input.masterGain = playbackEngine.getMasterGainTarget();
    input.sourceChannels = state.sourceChannels;
    input.routedChannels = state.routedChannels;
    input.activeOutputChannels = latestDeviceInput.activeOutputChannels;
    input.sourceSampleRate = state.sourceSampleRate;
    input.deviceSampleRate = latestDeviceInput.sampleRate > 0.0 ? latestDeviceInput.sampleRate : playbackEngine.getPreparedSampleRate();
    input.srcActive = false;
    input.srcAvailable = false;
    return input;
}

void WaveRelayAudioComponent::updateDeviceStatus()
{
    latestDeviceInput = collectDeviceStatus();
    latestDeviceSummary = wave_relay::ui::summarizeDeviceStatus (latestDeviceInput);
    updateOutputDeviceSelector();
    updateEngineActiveOutputChannelsOutsideCallback();
    updateGraphStateForCurrentPolicy (true);
    updateDeviceStatusLabel();
    updatePlaybackStatus();
    updateWarningStatus();
    updateReportStatus();
}

void WaveRelayAudioComponent::updateOutputDeviceSelector()
{
    updatingOutputDeviceSelector = true;
    outputDeviceSelector.clear (juce::dontSendNotification);

    auto selectedId = 0;
    auto itemId = 1;

    for (const auto& name : latestDeviceInput.availableOutputDeviceNames)
    {
        outputDeviceSelector.addItem (juce::String (name), itemId);

        if (name == latestDeviceInput.currentDeviceName && selectedId == 0)
            selectedId = itemId;

        ++itemId;
    }

    outputDeviceSelector.setEnabled (! latestDeviceInput.availableOutputDeviceNames.empty());
    outputDeviceSelector.setSelectedId (selectedId, juce::dontSendNotification);
    updatingOutputDeviceSelector = false;
}

void WaveRelayAudioComponent::applySelectedOutputDeviceOutsideCallback (const juce::String& outputDeviceName)
{
    if (outputDeviceName.isEmpty())
        return;

    if (outputDeviceName.toStdString() == latestDeviceInput.currentDeviceName)
    {
        outputDeviceSelectionStatus = "Device selection: already using " + outputDeviceName.toStdString() + ".";
        updateDeviceStatusLabel();
        return;
    }

    const auto priorState = playbackGraphState;
    const auto wasPlaying = priorState == wave_relay::ui::PlaybackGraphState::Playing
                            && playbackEngine.isPlayRequested();
    const auto wasPaused = priorState == wave_relay::ui::PlaybackGraphState::Paused;
    const auto hadRuntimeSource = runtimeSourceConnected;

    outputDeviceSwitchInProgress = true;

    if (hadRuntimeSource)
        detachAudioCallbackIfNeeded();

    playbackEngine.stopOutsideCallback();

    auto setup = deviceManager.getAudioDeviceSetup();
    setup.outputDeviceName = outputDeviceName;
    const auto error = deviceManager.setAudioDeviceSetup (setup, true);

    latestDeviceInput = collectDeviceStatus();
    latestDeviceSummary = wave_relay::ui::summarizeDeviceStatus (latestDeviceInput);
    updateOutputDeviceSelector();

    if (hadRuntimeSource)
        playbackEngine.setActiveOutputChannelsOutsideCallback (latestDeviceInput.activeOutputChannels);

    const auto policyState = evaluateCurrentGraphPolicy();
    const auto switchSucceeded = error.isEmpty();

    if (wave_relay::ui::playbackGraphStateIsBlocked (policyState))
    {
        playbackEngine.stopOutsideCallback();
        playbackGraphState = policyState;
    }
    else if (switchSucceeded && wasPlaying)
    {
        playbackEngine.startOutsideCallback();
        playbackGraphState = wave_relay::ui::PlaybackGraphState::Playing;
    }
    else if (wasPaused || (! switchSucceeded && wasPlaying))
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::Paused;
    }
    else if (policyState == wave_relay::ui::PlaybackGraphState::NoSource)
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::NoSource;
    }
    else
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
    }

    if (hadRuntimeSource)
        attachAudioCallbackIfNeeded();

    outputDeviceSwitchInProgress = false;

    if (switchSucceeded)
    {
        outputDeviceSelectionStatus = "Device selection: switched to "
                                      + latestDeviceInput.currentDeviceName
                                      + (wasPlaying && playbackGraphState == wave_relay::ui::PlaybackGraphState::Playing
                                             ? " and resumed playback."
                                             : ".");
    }
    else
    {
        outputDeviceSelectionStatus = "Device selection failed: " + error.toStdString();
    }

    updateDeviceStatusLabel();
    updatePlaybackStatus();
    updateMeterStatus();
    updateWarningStatus();
    updateReportStatus();
}

void WaveRelayAudioComponent::updateDeviceStatusLabel()
{
    deviceStatus.setText (wave_relay::ui::formatDeviceStatus (latestDeviceInput)
                              + "\n"
                              + outputDeviceSelectionStatus,
                          juce::dontSendNotification);
}

void WaveRelayAudioComponent::applySourcePreparationSnapshot (const wave_relay::ui::SourcePreparationSnapshot& snapshot)
{
    if (! snapshot.isCurrent (sourcePreparationCoordinator.currentRequestId()))
        return;

    if (snapshot.stage == wave_relay::ui::SourcePreparationStage::preparing
        && latestPreparationSnapshot.requestId == snapshot.requestId
        && latestPreparationSnapshot.hasTerminalResult())
    {
        return;
    }

    if (snapshot.stage == wave_relay::ui::SourcePreparationStage::preparing
        || snapshot.stage == wave_relay::ui::SourcePreparationStage::failed
        || snapshot.stage == wave_relay::ui::SourcePreparationStage::cancelled
        || snapshot.stage == wave_relay::ui::SourcePreparationStage::stale)
    {
        clearRuntimeSourceOutsideCallback();
    }

    hasSelectedSource = true;
    latestSourcePath = snapshot.sourcePath;
    latestSourceValidation = snapshot.validation;
    latestPreparedPlayback = snapshot.prepared;
    latestPreparationSnapshot = snapshot;
    latestMetadataSidecar = snapshot.metadata;
    updateMetadataStatus();

    if (snapshot.stage == wave_relay::ui::SourcePreparationStage::completed)
    {
        connectRuntimeSourceOutsideCallback (snapshot);
        updateGraphStateForCurrentPolicy (false);
    }
    else if (snapshot.stage == wave_relay::ui::SourcePreparationStage::preparing)
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::PreparingSource;
    }
    else if (snapshot.stage == wave_relay::ui::SourcePreparationStage::failed)
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::InvalidSource;
    }
    else if (snapshot.stage == wave_relay::ui::SourcePreparationStage::cancelled
             || snapshot.stage == wave_relay::ui::SourcePreparationStage::stale)
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::NoSource;
    }

    updateSourceStatus();
    updatePlaybackStatus();
    updateWarningStatus();
    updateReportStatus();
}

void WaveRelayAudioComponent::clearRuntimeSourceOutsideCallback (bool reattachCallback)
{
    detachAudioCallbackIfNeeded();
    playbackEngine.stopOutsideCallback();
    playbackEngine.clearPreparedSource();
    playbackEngine.setOutputModeOutsideCallback (currentOutputMode);
    runtimeMemorySource.reset();
    runtimeDecodedBuffer.reset();
    runtimeSourceConnected = false;
    runtimeSourceStatus = "Runtime source handoff: disconnected.";
    runtimeSourceLengthSamples = 0;
    transportStatusText = "Transport: stopped";
    playbackGraphState = wave_relay::ui::PlaybackGraphState::NoSource;
    updateTransportControls();
    updateSeekProgressDisplay();

    if (reattachCallback)
        attachAudioCallbackIfNeeded();
}

void WaveRelayAudioComponent::connectRuntimeSourceOutsideCallback (const wave_relay::ui::SourcePreparationSnapshot& snapshot)
{
    detachAudioCallbackIfNeeded();
    playbackEngine.stopOutsideCallback();
    playbackEngine.clearPreparedSource();
    playbackEngine.setOutputModeOutsideCallback (currentOutputMode);
    runtimeMemorySource.reset();
    runtimeDecodedBuffer.reset();
    runtimeSourceConnected = false;
    runtimeSourceLengthSamples = 0;
    transportStatusText = "Transport: stopped";
    playbackGraphState = wave_relay::ui::PlaybackGraphState::ReplacingSource;
    updateTransportControls();
    updateSeekProgressDisplay();

    const auto& decoded = snapshot.decodedMemory;
    runtimeSourceStatus = decoded.statusText;

    if (! decoded.warnings.empty())
    {
        latestPreparationSnapshot.warnings.insert (latestPreparationSnapshot.warnings.end(),
                                                   decoded.warnings.begin(),
                                                   decoded.warnings.end());
    }

    if (! decoded.isDecoded())
    {
        attachAudioCallbackIfNeeded();
        return;
    }

    runtimeDecodedBuffer = decoded.audio;
    runtimeMemorySource = std::make_unique<juce::MemoryAudioSource> (*runtimeDecodedBuffer, false, false);
    runtimeSourceLengthSamples = decoded.sampleFrames;

    if (lastPreparedBlockSize > 0 && lastPreparedSampleRate > 0.0)
        playbackEngine.prepare (lastPreparedBlockSize, lastPreparedSampleRate);

    playbackEngine.setPreparedSource (runtimeMemorySource.get(),
                                      decoded.sourceChannels,
                                      latestDeviceInput.activeOutputChannels,
                                      decoded.sampleRate);
    playbackEngine.setOutputModeOutsideCallback (currentOutputMode);
    playbackEngine.stopOutsideCallback();
    runtimeSourceConnected = true;
    playbackGraphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
    transportStatusText = "Transport: stopped";
    updateTransportControls();
    updateSeekProgressDisplay();
    attachAudioCallbackIfNeeded();
}

bool WaveRelayAudioComponent::runtimeTransportIsAvailable() const noexcept
{
    const auto state = playbackEngine.getState();
    return runtimeSourceConnected
           && runtimeMemorySource != nullptr
           && runtimeSourceLengthSamples > 0
           && playbackEngine.hasPreparedSource()
           && state.sourceChannels > 0
           && state.sourceLengthSamples > 0;
}

wave_relay::ui::PlaybackGraphState WaveRelayAudioComponent::evaluateCurrentGraphPolicy() const
{
    return wave_relay::ui::evaluatePlaybackGraphPolicy (collectPlaybackStatus());
}

void WaveRelayAudioComponent::updateGraphStateForCurrentPolicy (bool preserveActiveTransport)
{
    const auto policyState = evaluateCurrentGraphPolicy();

    if (policyState == wave_relay::ui::PlaybackGraphState::NoSource)
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::NoSource;
        return;
    }

    if (wave_relay::ui::playbackGraphStateIsBlocked (policyState))
    {
        playbackEngine.stopOutsideCallback();
        playbackGraphState = policyState;
        return;
    }

    if (preserveActiveTransport && playbackGraphState == wave_relay::ui::PlaybackGraphState::Playing && playbackEngine.isPlayRequested())
        return;

    if (isStableRuntimeGraphState (playbackGraphState))
        return;

    playbackGraphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
}

void WaveRelayAudioComponent::updateEngineActiveOutputChannelsOutsideCallback()
{
    if (! runtimeSourceConnected)
        return;

    detachAudioCallbackIfNeeded();
    playbackEngine.setActiveOutputChannelsOutsideCallback (latestDeviceInput.activeOutputChannels);
    attachAudioCallbackIfNeeded();
}

void WaveRelayAudioComponent::updateTransportControls()
{
    const auto available = runtimeTransportIsAvailable();
    const auto blocked = wave_relay::ui::playbackGraphStateIsBlocked (playbackGraphState);
    playButton.setEnabled (available);
    pauseButton.setEnabled (available && playbackGraphState == wave_relay::ui::PlaybackGraphState::Playing);
    stopButton.setEnabled (available);
    seekSlider.setEnabled (available && ! blocked);

    const auto rangeEnd = static_cast<double> (std::max<juce::int64> (1, runtimeSourceLengthSamples));
    seekSlider.setRange (0.0, rangeEnd, 1.0);

    if (! available)
    {
        updatingSeekSlider = true;
        seekSlider.setValue (0.0, juce::dontSendNotification);
        updatingSeekSlider = false;
    }

    updateSeekProgressDisplay();
}

void WaveRelayAudioComponent::updateSeekProgressDisplay()
{
    const auto state = playbackEngine.getState();
    const auto length = runtimeTransportIsAvailable() ? std::max<juce::int64> (0, state.sourceLengthSamples) : 0;
    const auto enginePosition = runtimeTransportIsAvailable() ? std::clamp<juce::int64> (state.nextReadPosition, 0, length) : 0;
    const auto displayPosition = seekDragInProgress
                                     ? std::clamp<juce::int64> (static_cast<juce::int64> (seekSlider.getValue()), 0, length)
                                     : enginePosition;

    if (! seekDragInProgress)
    {
        updatingSeekSlider = true;
        seekSlider.setValue (static_cast<double> (displayPosition), juce::dontSendNotification);
        updatingSeekSlider = false;
    }

    seekReadoutLabel.setText (wave_relay::ui::formatPlaybackPosition (displayPosition,
                                                                       length,
                                                                       state.sourceSampleRate),
                              juce::dontSendNotification);
}

void WaveRelayAudioComponent::setOutputModeOutsideCallback (wave_relay::rt::PlaybackOutputMode mode)
{
    const auto priorState = playbackGraphState;
    const auto wasPlaying = priorState == wave_relay::ui::PlaybackGraphState::Playing && playbackEngine.isPlayRequested();
    currentOutputMode = mode;
    if (runtimeSourceConnected)
        detachAudioCallbackIfNeeded();

    playbackEngine.setOutputModeOutsideCallback (mode);

    if (runtimeSourceConnected)
        attachAudioCallbackIfNeeded();

    const auto policyState = evaluateCurrentGraphPolicy();
    if (policyState == wave_relay::ui::PlaybackGraphState::NoSource)
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::NoSource;
    }
    else if (wave_relay::ui::playbackGraphStateIsBlocked (policyState))
    {
        playbackEngine.stopOutsideCallback();
        playbackGraphState = policyState;
    }
    else if (wasPlaying)
    {
        playbackEngine.startOutsideCallback();
        playbackGraphState = wave_relay::ui::PlaybackGraphState::Playing;
    }
    else if (priorState == wave_relay::ui::PlaybackGraphState::Paused)
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::Paused;
    }
    else
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
    }

    updateOutputModeControls();
    updatePlaybackStatus();
    updateWarningStatus();
    updateReportStatus();
}

void WaveRelayAudioComponent::updateOutputModeControls()
{
    oneToOneModeButton.setToggleState (currentOutputMode == wave_relay::rt::PlaybackOutputMode::oneToOne,
                                       juce::dontSendNotification);
    monoModeButton.setToggleState (currentOutputMode == wave_relay::rt::PlaybackOutputMode::monoDownmix,
                                   juce::dontSendNotification);
}

void WaveRelayAudioComponent::pauseRuntimeSourceOutsideCallback()
{
    if (! runtimeTransportIsAvailable())
        return;

    playbackEngine.stopOutsideCallback();
    playbackGraphState = wave_relay::ui::PlaybackGraphState::Paused;
    updatePlaybackStatus();
    updateMeterStatus();
    updateTransportControls();
}

void WaveRelayAudioComponent::stopRuntimeSourceOutsideCallback()
{
    if (! runtimeTransportIsAvailable())
        return;

    detachAudioCallbackIfNeeded();
    playbackEngine.stopOutsideCallback();
    playbackEngine.requestSeekOutsideCallback (0);
    attachAudioCallbackIfNeeded();
    playbackGraphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;

    updatingSeekSlider = true;
    seekSlider.setValue (0.0, juce::dontSendNotification);
    updatingSeekSlider = false;
    updatePlaybackStatus();
    updateMeterStatus();
    updateTransportControls();
}

void WaveRelayAudioComponent::seekRuntimeSourceOutsideCallback (juce::int64 targetSample)
{
    if (! runtimeTransportIsAvailable())
        return;

    if (wave_relay::ui::playbackGraphStateIsBlocked (playbackGraphState))
        return;

    const auto clampedTarget = std::clamp<juce::int64> (targetSample, 0, runtimeSourceLengthSamples);
    const auto returnState = playbackGraphState;
    const auto wasPlaying = returnState == wave_relay::ui::PlaybackGraphState::Playing && playbackEngine.isPlayRequested();
    detachAudioCallbackIfNeeded();
    playbackEngine.requestSeekOutsideCallback (clampedTarget);
    attachAudioCallbackIfNeeded();

    updatingSeekSlider = true;
    seekSlider.setValue (static_cast<double> (clampedTarget), juce::dontSendNotification);
    updatingSeekSlider = false;

    const auto policyState = evaluateCurrentGraphPolicy();
    if (wave_relay::ui::playbackGraphStateIsBlocked (policyState))
    {
        playbackEngine.stopOutsideCallback();
        playbackGraphState = policyState;
    }
    else if (runtimeSourceLengthSamples > 0 && clampedTarget >= runtimeSourceLengthSamples)
    {
        playbackEngine.stopOutsideCallback();
        playbackGraphState = wave_relay::ui::PlaybackGraphState::Ended;
    }
    else if (wasPlaying)
    {
        playbackEngine.startOutsideCallback();
        playbackGraphState = wave_relay::ui::PlaybackGraphState::Playing;
    }
    else if (returnState == wave_relay::ui::PlaybackGraphState::Paused)
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::Paused;
    }
    else
    {
        playbackGraphState = wave_relay::ui::PlaybackGraphState::ReadyStopped;
    }

    updatePlaybackStatus();
    updateMeterStatus();
    updateTransportControls();
}

void WaveRelayAudioComponent::updateSourceStatus()
{
    if (! hasSelectedSource)
    {
        latestSourceValidation.status = wave_relay::ui::SourceValidationStatus::invalid;
        latestSourceValidation.kind = wave_relay::ui::SourceKind::singleFile;
        latestSourceValidation.summary = "No source selected.";
        sourceStatus.setText (wave_relay::ui::formatSourceValidationSummary (latestSourceValidation, {}),
                              juce::dontSendNotification);
        nowPlayingStatus.setText (formatNowPlayingSummary (false,
                                                            {},
                                                            latestSourceValidation,
                                                            latestMetadataSidecar),
                                  juce::dontSendNotification);
        queueStatus.setText (formatQueueSummary (false,
                                                 {},
                                                 latestSourceValidation,
                                                 latestMetadataSidecar),
                             juce::dontSendNotification);
        return;
    }

    sourceStatus.setText (wave_relay::ui::formatSourceValidationSummary (latestSourceValidation, latestSourcePath)
                              + "\n"
                              + wave_relay::ui::formatSourcePreparationStatus (latestPreparationSnapshot)
                              + "\n"
                              + runtimeSourceStatus,
                          juce::dontSendNotification);
    nowPlayingStatus.setText (formatNowPlayingSummary (hasSelectedSource,
                                                        latestSourcePath,
                                                        latestSourceValidation,
                                                        latestMetadataSidecar),
                              juce::dontSendNotification);
    queueStatus.setText (formatQueueSummary (hasSelectedSource,
                                             latestSourcePath,
                                             latestSourceValidation,
                                             latestMetadataSidecar),
                         juce::dontSendNotification);
}

void WaveRelayAudioComponent::updateMetadataStatus()
{
    if (! hasSelectedSource)
    {
        latestMetadataSidecar.status = wave_relay::ui::MetadataSidecarStatus::missing;
        latestMetadataSidecar.format = wave_relay::ui::MetadataSidecarFormat::none;
        latestMetadataSidecar.path.clear();
        latestMetadataSidecar.title.clear();
        latestMetadataSidecar.artist.clear();
        latestMetadataSidecar.album.clear();
        latestMetadataSidecar.notes.clear();
        latestMetadataSidecar.albumArtPath.clear();
        latestMetadataSidecar.declaredChannels = 0;
        latestMetadataSidecar.unknownFieldCount = 0;
        latestMetadataSidecar.albumArtExists = false;
        latestMetadataSidecar.channelLabels.clear();
        latestMetadataSidecar.warnings.clear();
        latestMetadataSidecar.warnings.push_back ("No source selected. Sidecars are display-only and parsed outside the audio callback.");
    }
    metadataStatus.setText (wave_relay::ui::formatMetadataSidecarSummary (latestMetadataSidecar),
                            juce::dontSendNotification);
    albumArtPlaceholder.setText (formatAlbumArtPlaceholder (latestMetadataSidecar),
                                 juce::dontSendNotification);
    nowPlayingStatus.setText (formatNowPlayingSummary (hasSelectedSource,
                                                        latestSourcePath,
                                                        latestSourceValidation,
                                                        latestMetadataSidecar),
                              juce::dontSendNotification);
    queueStatus.setText (formatQueueSummary (hasSelectedSource,
                                             latestSourcePath,
                                             latestSourceValidation,
                                             latestMetadataSidecar),
                         juce::dontSendNotification);
    updateWarningStatus();
    updateReportStatus();
}

void WaveRelayAudioComponent::updatePlaybackStatus()
{
    const auto state = playbackEngine.getState();
    if (runtimeTransportIsAvailable())
    {
        if (state.status == wave_relay::rt::OneToOnePlaybackStatus::ended)
        {
            playbackGraphState = wave_relay::ui::PlaybackGraphState::Ended;
        }
        else if (state.status == wave_relay::rt::OneToOnePlaybackStatus::blockedInsufficientOutputs)
        {
            playbackEngine.stopOutsideCallback();
            playbackGraphState = wave_relay::ui::PlaybackGraphState::BlockedInsufficientOutputs;
        }
        else
        {
            updateGraphStateForCurrentPolicy (true);
        }
    }

    latestPlaybackSummary = wave_relay::ui::summarizePlaybackStatus (collectPlaybackStatus());
    transportStatusText = formatTransportStatus (playbackGraphState, state);
    status.setText (formatRailTruth (playbackGraphState,
                                     latestPlaybackSummary,
                                     latestDeviceInput,
                                     currentOutputMode,
                                     transportStatusText),
                    juce::dontSendNotification);
    playbackStatus.setText (wave_relay::ui::formatPlaybackStatus (latestPlaybackSummary)
                                + "\n"
                                + transportStatusText,
                            juce::dontSendNotification);
    updateTransportControls();
    updateWarningStatus();
    updateReportStatus();
}

void WaveRelayAudioComponent::updateMeterStatus()
{
    const auto snapshot = playbackEngine.readMeterSnapshot();
    meterStrip.setSnapshot (snapshot);
    meterStatus.setText ("RMS source activity, not hardware proof", juce::dontSendNotification);
    railMeterStatus.setText (wave_relay::ui::formatMeterRailSummary (snapshot), juce::dontSendNotification);
}

void WaveRelayAudioComponent::loadMeterOutputSettings()
{
    meterOutputSettings = wave_relay::ui::defaultMeterOutputSettings();

    if (auto* settings = appProperties.getUserSettings())
    {
        meterOutputSettings.appMeterReads = wave_relay::ui::meterStreamKindFromKey (
            settings->getValue ("meterOutputs.appMeterReads").toStdString(),
            meterOutputSettings.appMeterReads);
        meterOutputSettings.orbisonicTelemetryPublishes = wave_relay::ui::meterStreamKindFromKey (
            settings->getValue ("meterOutputs.orbisonicTelemetryPublishes").toStdString(),
            meterOutputSettings.orbisonicTelemetryPublishes);
    }

    if (! wave_relay::ui::meterStreamKindIsImplemented (meterOutputSettings.appMeterReads))
        meterOutputSettings.appMeterReads = wave_relay::ui::MeterStreamKind::sourceLaneMeters;

    if (! wave_relay::ui::meterStreamKindIsImplemented (meterOutputSettings.orbisonicTelemetryPublishes))
        meterOutputSettings.orbisonicTelemetryPublishes = wave_relay::ui::MeterStreamKind::sourceLaneMeters;
}

void WaveRelayAudioComponent::saveMeterOutputSettings()
{
    if (auto* settings = appProperties.getUserSettings())
    {
        settings->setValue ("meterOutputs.appMeterReads",
                            wave_relay::ui::meterStreamKindKey (meterOutputSettings.appMeterReads));
        settings->setValue ("meterOutputs.orbisonicTelemetryPublishes",
                            wave_relay::ui::meterStreamKindKey (meterOutputSettings.orbisonicTelemetryPublishes));
        settings->saveIfNeeded();
    }
}

void WaveRelayAudioComponent::updateMeterOutputControls()
{
    appMeterSourceSelector.setSelectedId (1, juce::dontSendNotification);
    telemetryOutputSelector.setSelectedId (1, juce::dontSendNotification);
}

void WaveRelayAudioComponent::updateMeterOutputStatus()
{
    auto text = wave_relay::ui::formatMeterOutputSettingsSummary (meterOutputSettings);
    text += "\n";
    text += orbisonicTelemetryProvider.status();
    meterOutputStatus.setText (text, juce::dontSendNotification);
}

void WaveRelayAudioComponent::publishOrbisonicSourceLaneTelemetry()
{
    if (meterOutputSettings.orbisonicTelemetryPublishes != wave_relay::ui::MeterStreamKind::sourceLaneMeters)
        return;

    const auto snapshot = playbackEngine.readMeterSnapshot();
    const auto frame = wave_relay::ui::makeSourceLaneTelemetryFrame (
        snapshot,
        lastPreparedSampleRate,
        static_cast<std::uint32_t> (std::max (0, lastPreparedBlockSize)));
    orbisonicTelemetryProvider.publish (frame);
    updateMeterOutputStatus();
}

void WaveRelayAudioComponent::updateWarningStatus()
{
    std::vector<std::string> warnings;

    warnings.insert (warnings.end(), latestDeviceSummary.warnings.begin(), latestDeviceSummary.warnings.end());
    warnings.insert (warnings.end(), latestSourceValidation.warnings.begin(), latestSourceValidation.warnings.end());
    warnings.insert (warnings.end(), latestPreparationSnapshot.warnings.begin(), latestPreparationSnapshot.warnings.end());
    warnings.insert (warnings.end(), latestPlaybackSummary.warnings.begin(), latestPlaybackSummary.warnings.end());

    if (! latestMetadataSidecar.warnings.empty())
        warnings.push_back (latestMetadataSidecar.warnings.front());

    if (warnings.empty())
    {
        warningStatus.setText ("No warnings from current display state.", juce::dontSendNotification);
        railWarningStatus.setText ("Warning: none", juce::dontSendNotification);
    }
    else
    {
        const auto warningText = joinWarnings (warnings);
        warningStatus.setText (warningText, juce::dontSendNotification);
        railWarningStatus.setText (std::string ("Warning:\n") + firstLine (warnings.front()), juce::dontSendNotification);
    }
}

wave_relay::ui::ValidationReportSnapshot WaveRelayAudioComponent::buildCurrentReportSnapshot() const
{
    const auto* source = hasSelectedSource ? &latestSourceValidation : nullptr;
    return wave_relay::ui::makeValidationReportSnapshot (source,
                                                         hasSelectedSource ? latestSourcePath : std::string {},
                                                         latestDeviceInput,
                                                         latestPlaybackSummary,
                                                         latestMetadataSidecar);
}

void WaveRelayAudioComponent::updateReportStatus()
{
    reportStatus.setText (wave_relay::ui::formatValidationReportPreview (buildCurrentReportSnapshot()),
                          juce::dontSendNotification);
}
