#include <JuceHeader.h>

#include "BuildInfo.h"
#include "WaveRelayAudioComponent.h"

class MainWindow final : public juce::DocumentWindow
{
public:
    explicit MainWindow (juce::String name)
        : DocumentWindow (std::move (name),
                          juce::Desktop::getInstance().getDefaultLookAndFeel()
                              .findColour (juce::ResizableWindow::backgroundColourId),
                          DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (std::make_unique<WaveRelayAudioComponent>().release(), true);
        centreWithSize (getWidth(), getHeight());
        setResizable (true, true);
        setResizeLimits (980, 700, 2200, 1500);
        setVisible (true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }
};

class WaveRelayApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Wave Relay"; }
    const juce::String getApplicationVersion() override { return wave_relay::app::buildLabel(); }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise (const juce::String&) override
    {
        mainWindow.reset (new MainWindow (getApplicationName()));
    }

    void shutdown() override
    {
        mainWindow = nullptr;
    }

    void systemRequestedQuit() override
    {
        quit();
    }

    void anotherInstanceStarted (const juce::String&) override {}

private:
    std::unique_ptr<MainWindow> mainWindow;
};

START_JUCE_APPLICATION (WaveRelayApplication)
