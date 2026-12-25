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
// Gerenciador de Tarefas continuariam com a antiga. Sao so estes dois avisos, nesta ordem: perguntar antes qual e a figura faz o Windows 11
// guardar outra vez a antiga.
void renewIcon()
{
   #if JUCE_WINDOWS
    const auto path = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
    SHUpdateImageW (path.toWideCharPointer(), 0, 0, 0);
    SHChangeNotify (SHCNE_ASSOCCHANGED, SHCNF_IDLIST | SHCNF_FLUSH, nullptr, nullptr);
   #endif
}

// Com a janela atras das outras ou minimizada, o botao dela na barra de tarefas pisca ate alguem olhar.
void callAttention (juce::Component& window)
{
   #if JUCE_WINDOWS
    if (const auto handle = static_cast<HWND> (window.getWindowHandle()); handle != nullptr && GetForegroundWindow() != handle)
    {
        FLASHWINFO flash { sizeof (FLASHWINFO), handle, FLASHW_TRAY | FLASHW_TIMERNOFG, 0, 0 };
        FlashWindowEx (&flash);
    }
   #else
    juce::ignoreUnused (window);
   #endif
}

// O instalador abre o ES3 so para isto: dados pelo processo dele, os mesmos avisos nao mudam a barra de tarefas (conferido no servidor de testes).
constexpr const char* kRenewIcon = "--renovar-figura";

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

    void initialise (const juce::String& commandLine) override
    {
        if (commandLine.contains (kRenewIcon))
        {
            static juce::WaitableEvent done;
            juce::Thread::launch ([] { renewIcon(); done.signal(); });
            done.wait (5000);                               // um Explorador travado nao pode prender o instalador
            quit();
            return;
        }
        if (juce::Desktop::getInstance().getDisplays().displays.isEmpty()) { quit(); return; }
        host = std::make_unique<Host> (properties.getUserSettings());
        window = std::make_unique<Window> (*host);
        window->editor().getPanel().callAttention = [this] { callAttention (*window); };
        window->setVisible (true);

        // cada usuario do computador tem as proprias figuras guardadas, e o pacote portatil nao tem instalador: a primeira abertura
        // de cada versao tambem avisa, sem atrasar a janela
        if (auto* s = properties.getUserSettings(); s != nullptr && s->getValue ("iconOf") != JucePlugin_VersionString)
        {
            s->setValue ("iconOf", JucePlugin_VersionString);
            juce::Thread::launch ([] { renewIcon(); });
        }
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
