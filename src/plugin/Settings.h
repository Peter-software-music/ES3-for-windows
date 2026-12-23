// Preferencias do usuario. Valem para todas as janelas e projetos, e ficam em um arquivo proprio (fora dos projetos).
#pragma once

#include <atomic>

#include <juce_core/juce_core.h>

#include "dsp/MathUtils.h"

class Settings
{
public:
    enum class LanguageChoice { Automatic, Portuguese, English };
    enum class Skin { Classic, Dark };
    enum class TopBar { Classic, Modern };

    struct Values
    {
        LanguageChoice language = LanguageChoice::Automatic;
        Skin skin = Skin::Classic;
        TopBar topBar = TopBar::Classic;
        bool tips = true;                               // janela de ajuda ao parar o mouse sobre um controle
        bool animations = true;
        bool wheel = true;                              // a roda do mouse altera os controles
        int knobSpeed = 1;                              // 0 = lento, 1 = normal, 2 = rapido
        es3::Quality quality = es3::Quality::Default;   // com que as janelas novas do ES3 comecam
        bool hqOffline = false;                         // exportar sempre em HQ
        bool basicWaves = true;                         // ondas basicas importadas (sine, saw...) no lugar das do ES3
        bool updates = true;                            // avisar quando houver uma versao nova
        float scale = 0.0f;                             // tamanho das janelas novas; 0 = automatico
        bool operator== (const Values&) const = default;
    };

    // Uma unica copia por programa: use juce::SharedResourcePointer<Settings>.
    Settings();

    Values get() const;
    void set (const Values&);                           // grava no disco
    template <typename Change> void change (Change&& c) { auto v = get(); c (v); set (v); }

    int revision() const noexcept   { return counter.load (std::memory_order_acquire); }      // muda quando algo muda; as janelas abertas consultam
    bool hqOffline() const noexcept { return offline.load (std::memory_order_relaxed); }      // pode ser lido pelo audio

    static juce::File file();
    static void setFile (const juce::File&);            // usado pelos testes automaticos

private:
    void read();
    void apply();                                       // idioma e valores consultados pelo audio

    juce::CriticalSection lock;
    Values values;
    std::atomic<int> counter { 0 };
    std::atomic<bool> offline { false };
};
