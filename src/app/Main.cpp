#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_data_structures/juce_data_structures.h>

#include "WebUI.h"
#include "Updater.h"

namespace ad
{
static juce::PropertiesFile::Options settingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "AudioDiagnostica";
    o.filenameSuffix = ".settings";
    o.folderName = "AudioDiagnostica";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}

class MainWindow final : public juce::DocumentWindow
{
public:
    explicit MainWindow (Updater& updaterToUse)
        : juce::DocumentWindow ("Audio Diagnostica", juce::Colour (0xff0e1013), juce::DocumentWindow::allButtons),
          updater (updaterToUse)
    {
        setUsingNativeTitleBar (true);

        WebUIHost host;
        host.mode = "app";
        host.call = [this] (const juce::String& command, const juce::var&) -> juce::var
        {
            if (command == "update")
                return updater.status();

            if (command == "installUpdate")
            {
                const auto launched = updater.install();

                if (launched)
                    juce::MessageManager::callAsync ([] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); });

                return launched;
            }

            return {};
        };

        setContentOwned (new WebUI (std::move (host)), false);
        setResizable (true, true);
        setResizeLimits (640, 480, 16000, 16000);

        // Prima apertura: grande quanto serve, ma mai oltre lo schermo su cui si trova.
        const auto area = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
        const auto w = juce::jmin (1360, juce::roundToInt (area.getWidth() * 0.92f));
        const auto h = juce::jmin (900, juce::roundToInt (area.getHeight() * 0.92f));
        centreWithSize (w, h);

        juce::PropertiesFile settings (settingsOptions());
        const auto saved = settings.getValue ("window");

        if (saved.isNotEmpty())
            restoreWindowStateFromString (saved);

        setVisible (true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

    void saveBounds()
    {
        juce::PropertiesFile settings (settingsOptions());
        settings.setValue ("window", getWindowStateAsString());
        settings.saveIfNeeded();
    }

private:
    Updater& updater;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
};

class Application final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override       { return "Audio Diagnostica"; }
    const juce::String getApplicationVersion() override    { return AD_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override             { return false; }

    void initialise (const juce::String&) override
    {
        window = std::make_unique<MainWindow> (updater);
        updater.check (true);   // l'app scarica da sola gli aggiornamenti
    }

    void shutdown() override
    {
        if (window != nullptr)
            window->saveBounds();

        window.reset();
    }

    void systemRequestedQuit() override    { quit(); }

    void anotherInstanceStarted (const juce::String&) override
    {
        if (window != nullptr)
            window->toFront (true);
    }

private:
    Updater updater;
    std::unique_ptr<MainWindow> window;
};
}

START_JUCE_APPLICATION (ad::Application)
