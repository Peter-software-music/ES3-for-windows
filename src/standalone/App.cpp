// O programa independente. O JUCE so entra com a entrada do Windows: a janela e os ajustes de som sao do ES3.
#include "Window.h"

#if JUCE_WINDOWS
 #define NOMINMAX
 #define WIN32_LEAN_AND_MEAN
 #include <windows.h>
 #include <shellapi.h>
 #include <shlobj.h>
#endif

namespace standalone
{

// O Windows guarda a figura de cada programa pelo caminho do arquivo e nao percebe que ela mudou em uma versao nova: a barra de tarefas e o
// Gerenciador de Tarefas continuariam com a antiga. Na primeira vez de cada versao, o ES3 pede que ela seja lida de novo. A ordem importa: o
// aviso geral vem por ultimo, porque a barra do Windows 11 so busca as figuras quando ele chega. O instalador faz o mesmo (installer/ES3.iss).
void renewIcon (juce::PropertySet* settings)
{
    if (settings == nullptr || settings->getValue ("iconOf") == JucePlugin_VersionString) return;
    settings->setValue ("iconOf", JucePlugin_VersionString);
   #if JUCE_WINDOWS
    juce::Thread::launch ([path = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName()]      // sem atrasar a abertura
    {
        const bool com = SUCCEEDED (CoInitializeEx (nullptr, COINIT_APARTMENTTHREADED));
        SHFILEINFOW info {};
        if (SHGetFileInfoW (path.toWideCharPointer(), 0, &info, sizeof (info), SHGFI_SYSICONINDEX) != 0)
            SHUpdateImageW (path.toWideCharPointer(), 0, 0, info.iIcon);
        SHChangeNotify (SHCNE_UPDATEITEM, SHCNF_PATHW | SHCNF_FLUSH, path.toWideCharPointer(), nullptr);
        SHChangeNotify (SHCNE_ASSOCCHANGED, SHCNF_IDLIST | SHCNF_FLUSH, nullptr, nullptr);
        if (com) CoUninitialize();
    });
   #endif
}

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
        renewIcon (properties.getUserSettings());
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
