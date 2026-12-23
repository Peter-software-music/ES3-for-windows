// O programa independente. O JUCE so entra com a entrada do Windows: a janela e os ajustes de som sao do ES3.
#include "Window.h"

namespace standalone
{

class App final : public juce::JUCEApplication
{
public:
    App()
    {
        juce::PropertiesFile::Options o;                    // o mesmo arquivo das versoes anteriores
        o.applicationName = "ES3";
        o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        o.folderName = "~/.config";
       #endif
        properties.setStorageParameters (o);
    }

    const juce::String getApplicationName() override        { return "ES3"; }
    const juce::String getApplicationVersion() override     { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override              { return true; }

    void initialise (const juce::String&) override
    {
        if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) { quit(); return; }
        host = std::make_unique<Host> (properties.getUserSettings());
        window = std::make_unique<Window> (*host);
        window->setVisible (true);
    }

    void shutdown() override
    {
        window.reset();
        host.reset();
        properties.saveIfNeeded();
    }

    void systemRequestedQuit() override
    {
        if (host != nullptr) host->saveSound();
        if (! juce::ModalComponentManager::getInstance()->cancelAllModalComponents()) { quit(); return; }
        juce::Timer::callAfterDelay (100, [] { if (auto* app = juce::JUCEApplicationBase::getInstance()) app->systemRequestedQuit(); });
    }

private:
    juce::ApplicationProperties properties;
    std::unique_ptr<Host> host;
    std::unique_ptr<Window> window;
};

} // namespace standalone

JUCE_CREATE_APPLICATION_DEFINE (standalone::App)
