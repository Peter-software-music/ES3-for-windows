// Motor de audio do ES3: distribui as notas entre as vozes, mantem as fontes globais de modulacao e
// soma tudo na saida estereo. Independente do JUCE e da interface.
//
// Depois de prepare(), nenhuma funcao desta classe aloca memoria, usa travas ou acessa arquivos.
#pragma once

#include <atomic>

#include "Effects.h"
#include "Voice.h"

namespace es3
{

class Engine
{
public:
    Engine();

    void prepare (double sampleRate);
    void reset();                                   // silencio imediato

    // ---- chamadas pelo thread de audio, entre trechos de render()
    void setPatch (const Patch&);
    void setTempo (double bpm);
    void setQuality (Quality q)                     { wantedQuality = q; }      // a troca leva um instante de silencio
    void setBank (int osc, const DigiwaveBank* b)   { shared.tables.digi[(size_t) osc] = b != nullptr ? b : &DigiwaveBank::native(); }
    void setBasicWaves (const BasicWaves* b)        { shared.tables.basic = b; }     // nullptr = as ondas do proprio ES3

    void noteOn (int note, float velocity01);
    void noteOff (int note);
    void controller (int cc, int value);            // inclui sustain (64), all notes off (123) etc.
    void pitchBend (float value);                   // -1 .. +1
    void channelPressure (float value01);
    void polyPressure (int note, float value01);
    void allNotesOff();                             // solta as teclas (respeita o release)
    void allSoundOff();                             // corta com uma rampa curta

    // Escreve n amostras (substitui o conteudo). O side chain e opcional.
    void render (float* left, float* right, int n, const float* sideLeft = nullptr, const float* sideRight = nullptr);

    // ---- informacoes para a interface (podem ser lidas de qualquer thread)
    int activeVoices() const            { return voicesPlaying.load (std::memory_order_relaxed); }
    int lastController() const          { return lastCc.load (std::memory_order_relaxed); }     // para "Learn"; -1 = nenhum
    void clearLastController()          { lastCc.store (-1, std::memory_order_relaxed); }

    const Voice& voice (int i) const    { return voices[(size_t) i]; }       // usado pelos testes
    static constexpr int kPhysicalVoices = kMaxVoices + 16;                  // reserva para desvanecer vozes roubadas

private:
    void globalTick();
    void changeQuality();
    void updateShared();
    void updateRoutes();

    void startNote (int note, float velocity);
    void releaseVoices (int note);
    Voice& takeVoice();
    void makeRoom (int needed);
    void startGroup (int note, float velocity, int stack, bool glide, double from);
    bool monophonic() const { return keyMode != KeyMode::Poly; }

    // teclas presas, em ordem de chegada
    void pushKey (int note, float velocity);
    void removeKey (int note);

    Patch target;                       // valores pedidos pelo host ou pela interface
    Shared shared;
    std::array<Voice, (size_t) kPhysicalVoices> voices;
    std::vector<int> smoothed;          // indices dos parametros suavizados
    bool snapParameters = true;

    double fs = 44100.0, bpm = 120.0;
    int tickPosition = 0;
    std::uint64_t clock = 0;

    KeyMode keyMode = KeyMode::Poly;
    bool unison = false;
    int maxVoices = 8;
    struct Key { int note; float velocity; bool down; };
    std::array<Key, 128> keys {};
    int numKeys = 0;
    bool pedal = false;
    double lastPitch = 60.0;
    bool hasLastPitch = false;

    std::array<float, 128> cc {}, ccSmooth {};
    float bendTarget = 0.0f, bendNow = 0.0f, touchTarget = 0.0f, touchNow = 0.0f;
    float sideLevel = 0.0f, sidePeak = 0.0f;
    float volume = 0.0f, volumeStep = 0.0f, volumeGoal = 0.0f;
    Quality quality = Quality::Default, wantedQuality = Quality::Default;
    int muteTicks = 0;                  // passos em silencio durante a troca de qualidade
    std::array<float, 2 * (size_t) kMaxTick> busLeft {}, busRight {};           // soma das vozes no dobro da taxa (HQ)
    std::array<HalfbandDown, 2> down;
    Effects effects;
    Lfo lfo2;
    Envelope1 env1;
    float env1Velocity = 1.0f;
    Random rng;

    std::atomic<int> voicesPlaying { 0 }, lastCc { -1 };
};

} // namespace es3
