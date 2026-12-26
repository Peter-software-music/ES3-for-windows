// Preferencias do usuario. Valem para todas as janelas e projetos, e ficam em um arquivo proprio (fora dos projetos).
#pragma once

#include <atomic>
#include <optional>

#include <juce_core/juce_core.h>

#include "dsp/MathUtils.h"
#include "params/Parameters.h"
#include "presets/Family.h"

class Settings
{
public:
    enum class LanguageChoice { Automatic, Portuguese, English };
    enum class Skin { Classic, Dark, Modern };
    enum class TopBar { Classic, Modern };
    // De quem sao as ondas basicas dos osciladores, em todos os presets. Es2: as importadas; enquanto nao houver, as do ES3.
    enum class Waves { Es3 = 1, Es2 = 2 };

    // Parametros da pagina Avancado que podem ganhar um novo valor padrao
    static constexpr std::array<int, 5> kDefaults { es3::P::Aliasing, es3::P::VelVolume, es3::P::VelPan, es3::P::Transpose, es3::P::Voices };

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
        Waves waves = Waves::Es2;
        bool updates = true;                            // avisar quando houver uma versao nova
        float scale = 0.0f;                             // tamanho das janelas novas; 0 = automatico
        std::array<std::optional<float>, kDefaults.size()> defaults;       // vazio: o padrao de fabrica
        bool followSynth = true;                        // cada preset traz a UI com que foi salvo
        std::array<bool, es3::kNumSynths> faces {};     // UIs que podem ser escolhidas a mao: as dos sintetizadores de que ja houve um preset
        juce::String welcomed;                          // a instalacao e a versao para as quais as boas-vindas ja apareceram
        bool operator== (const Values&) const = default;

        float defaultOf (int param) const               // o valor padrao em uso, para qualquer parametro
        {
            for (size_t i = 0; i < kDefaults.size(); ++i) if (kDefaults[i] == param && defaults[i]) return *defaults[i];
            return es3::spec (param).def;
        }
        bool unlocked (es3::Synth s) const              { return ! es3::isFamily (s) || faces[(size_t) s]; }
    };

    // Uma unica copia por programa: use juce::SharedResourcePointer<Settings>.
    Settings();

    Values get() const;
    void set (const Values&);                           // grava no disco
    template <typename Change> void change (Change&& c) { auto v = get(); c (v); set (v); }
    std::vector<es3::Synth> unlock (const std::array<bool, es3::kNumSynths>&);        // devolve as UIs que ainda nao estavam liberadas

    int revision() const noexcept   { return counter.load (std::memory_order_acquire); }      // muda quando algo muda; as janelas abertas consultam
    bool hqOffline() const noexcept { return offline.load (std::memory_order_relaxed); }      // pode ser lido pelo audio

    static juce::File file();
    static void setFile (const juce::File&);            // usado pelos testes automaticos
    static juce::String installation();                 // identifica esta instalacao do programa; muda a cada versao e quando ele e instalado de novo

private:
    void read();
    void apply();                                       // idioma e valores consultados pelo audio

    juce::CriticalSection lock;
    Values values;
    std::atomic<int> counter { 0 };
    std::atomic<bool> offline { false };
};
