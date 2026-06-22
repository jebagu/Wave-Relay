#pragma once

#include <JuceHeader.h>

#include "rt/AudioKernel.h"
#include "rt/PlaybackEngine.h"
#include "ui/DeviceStatusModel.h"
#include "ui/MetadataSidecar.h"
#include "ui/MeterDisplayModel.h"
#include "ui/MeterOutputSettings.h"
#include "ui/MeterStripComponent.h"
#include "ui/OrbisonicSourceLaneTelemetry.h"
#include "ui/PlaybackPreparation.h"
#include "ui/PlaybackStatusModel.h"
#include "ui/SourceValidation.h"
#include "ui/ValidationReport.h"

#include <memory>

class WaveRelayAudioComponent final : public juce::Component,
                                      public juce::AudioSource,
                                      private juce::ChangeListener,
                                      private juce::Timer,
                                      private juce::Slider::Listener,
                                      private juce::Button::Listener,
                                      private juce::ComboBox::Listener
{
public:
    WaveRelayAudioComponent();
    ~WaveRelayAudioComponent() override;

    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void resized() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;
    void timerCallback() override;
    void sliderValueChanged (juce::Slider* slider) override;
    void sliderDragStarted (juce::Slider* slider) override;
    void sliderDragEnded (juce::Slider* slider) override;
    void buttonClicked (juce::Button* button) override;
    void comboBoxChanged (juce::ComboBox* comboBox) override;

    wave_relay::ui::DeviceStatusInput collectDeviceStatus();
    wave_relay::ui::PlaybackStatusInput collectPlaybackStatus() const;
    void updateDeviceStatus();
    void updateOutputDeviceSelector();
    void applySelectedOutputDeviceOutsideCallback (const juce::String& outputDeviceName);
    void updateDeviceStatusLabel();
    void applySourcePreparationSnapshot (const wave_relay::ui::SourcePreparationSnapshot& snapshot);
    void updateSourceStatus();
    void updateMetadataStatus();
    void updatePlaybackStatus();
    void updateMeterStatus();
    void loadMeterOutputSettings();
    void saveMeterOutputSettings();
    void updateMeterOutputControls();
    void updateMeterOutputStatus();
    void publishOrbisonicSourceLaneTelemetry();
    void updateWarningStatus();
    wave_relay::ui::ValidationReportSnapshot buildCurrentReportSnapshot() const;
    void updateReportStatus();
    void attachAudioCallbackIfNeeded();
    void detachAudioCallbackIfNeeded();
    void clearRuntimeSourceOutsideCallback (bool reattachCallback = true);
    void connectRuntimeSourceOutsideCallback (const wave_relay::ui::SourcePreparationSnapshot& snapshot);
    bool runtimeTransportIsAvailable() const noexcept;
    wave_relay::ui::PlaybackGraphState evaluateCurrentGraphPolicy() const;
    void updateGraphStateForCurrentPolicy (bool preserveActiveTransport);
    void updateEngineActiveOutputChannelsOutsideCallback();
    void updateTransportControls();
    void updateSeekProgressDisplay();
    void setOutputModeOutsideCallback (wave_relay::rt::PlaybackOutputMode mode);
    void updateOutputModeControls();
    void pauseRuntimeSourceOutsideCallback();
    void stopRuntimeSourceOutsideCallback();
    void seekRuntimeSourceOutsideCallback (juce::int64 targetSample);

    juce::Label title;
    juce::Label buildLabel;
    juce::Label status;
    juce::GroupComponent transportRailPanel;
    juce::Label albumArtPlaceholder;
    juce::Label nowPlayingStatus;
    juce::Label railWarningStatus;
    juce::Label railMeterStatus;
    juce::TabbedComponent workspaceTabs { juce::TabbedButtonBar::TabsAtTop };
    juce::Component filesQueueTab;
    juce::Component metersTab;
    juce::Component settingsTab;
    juce::Component diagnosticsTab;
    juce::GroupComponent devicePanel;
    juce::GroupComponent sourcePanel;
    juce::GroupComponent playbackPanel;
    juce::GroupComponent meterOutputPanel;
    juce::GroupComponent metadataPanel;
    juce::GroupComponent meterPanel;
    juce::GroupComponent warningPanel;
    juce::GroupComponent reportPanel;
    juce::GroupComponent queuePanel;
    juce::Label queueStatus;
    juce::ComboBox outputDeviceSelector;
    juce::Label deviceStatus;
    juce::TextButton openFileButton;
    juce::TextButton openFolderButton;
    juce::Label sourceStatus;
    juce::Label volumeLabel;
    juce::Slider volumeSlider;
    juce::TextButton playButton;
    juce::TextButton pauseButton;
    juce::TextButton stopButton;
    juce::Label outputModeLabel;
    juce::TextButton oneToOneModeButton;
    juce::TextButton monoModeButton;
    juce::Label seekLabel;
    juce::Slider seekSlider;
    juce::Label seekReadoutLabel;
    juce::Label playbackStatus;
    juce::Label appMeterSourceLabel;
    juce::ComboBox appMeterSourceSelector;
    juce::Label telemetryOutputLabel;
    juce::ComboBox telemetryOutputSelector;
    juce::Label meterOutputStatus;
    juce::Label metadataStatus;
    wave_relay::ui::MeterStripComponent meterStrip;
    juce::Label meterStatus;
    juce::Label warningStatus;
    juce::TextButton reportButton;
    juce::Label reportStatus;
    juce::AudioDeviceManager deviceManager;
    juce::AudioSourcePlayer audioSourcePlayer;
    juce::ApplicationProperties appProperties;
    wave_relay::ui::SourceOpenCoordinator sourceOpenCoordinator;
    wave_relay::ui::BackgroundSourcePreparationCoordinator sourcePreparationCoordinator;
    wave_relay::rt::AudioKernel kernel;
    wave_relay::rt::PlaybackEngine playbackEngine;
    wave_relay::ui::DeviceStatusInput latestDeviceInput;
    wave_relay::ui::DeviceStatusSummary latestDeviceSummary;
    bool hasSelectedSource = false;
    std::string latestSourcePath;
    wave_relay::ui::SourceValidationResult latestSourceValidation;
    wave_relay::ui::PreparedPlaybackState latestPreparedPlayback;
    wave_relay::ui::SourcePreparationSnapshot latestPreparationSnapshot;
    wave_relay::ui::PlaybackStatusSummary latestPlaybackSummary;
    wave_relay::ui::MetadataSidecarResult latestMetadataSidecar;
    wave_relay::ui::MeterOutputSettings meterOutputSettings;
    wave_relay::ui::OrbisonicSourceLaneTelemetryProvider orbisonicTelemetryProvider;
    std::shared_ptr<juce::AudioBuffer<float>> runtimeDecodedBuffer;
    std::unique_ptr<juce::MemoryAudioSource> runtimeMemorySource;
    bool audioCallbackAttached = false;
    int lastPreparedBlockSize = 0;
    double lastPreparedSampleRate = 0.0;
    bool runtimeSourceConnected = false;
    std::string runtimeSourceStatus;
    std::string transportStatusText = "Transport: stopped";
    juce::int64 runtimeSourceLengthSamples = 0;
    bool updatingSeekSlider = false;
    bool seekDragInProgress = false;
    bool updatingOutputDeviceSelector = false;
    bool outputDeviceSwitchInProgress = false;
    std::string outputDeviceSelectionStatus = "Device selection: current system/default output.";
    wave_relay::ui::PlaybackGraphState playbackGraphState = wave_relay::ui::PlaybackGraphState::NoSource;
    wave_relay::rt::PlaybackOutputMode currentOutputMode = wave_relay::rt::PlaybackOutputMode::oneToOne;
};
