// Aviso de versao nova: pergunta a pagina do projeto no GitHub, no maximo uma vez por dia, qual foi a ultima versao
// publicada. A pergunta corre em um thread proprio, nao leva nenhum dado do usuario e pode ser desligada em Avancado.
#pragma once

#include <atomic>
#include <functional>

#include <juce_core/juce_core.h>

#include "Settings.h"

class UpdateNotice final : private juce::Thread
{
public:
    static constexpr const char* kProjectPage = "https://github.com/Peter-software-music/ES3-for-windows";
    static constexpr const char* kDownloadPage = "https://github.com/Peter-software-music/ES3-for-windows/releases/latest";

    UpdateNotice();                                          // use juce::SharedResourcePointer<UpdateNotice>
    ~UpdateNotice() override;

    void look();                                             // chamada quando uma janela do ES3 abre
    juce::String newer() const;                              // a versao publicada, se for mais nova que esta
    bool waiting() const noexcept                            { return ready.load (std::memory_order_acquire); }
    juce::String take();                                     // a versao a mostrar agora: uma vez por dia, em uma janela so
    void ignore (const juce::String& version);               // nao avisar mais desta

    static bool isNewer (const juce::String& candidate, const juce::String& current);

    // Usados pelos testes automaticos: a resposta no lugar da internet, e a espera pelo fim da consulta.
    static std::function<juce::String()>& source();
    void finish()                                            { waitForThreadToExit (4000); }

private:
    struct State { juce::int64 checked = 0, shown = 0; juce::String latest, ignored; };
    void run() override;
    juce::String ask();
    static juce::File file()                                 { return Settings::file().getSiblingFile ("Versao nova.xml"); }
    static State read();
    void write() const;

    juce::SharedResourcePointer<Settings> settings;
    juce::CriticalSection lock;
    State state;
    juce::int64 nextTry = 0;
    std::atomic<bool> ready { false };
    std::unique_ptr<juce::WebInputStream> stream;            // guardado para poder ser interrompido
};
