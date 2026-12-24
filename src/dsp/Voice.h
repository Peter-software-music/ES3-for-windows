// Uma voz: osciladores, filtros, envelopes, LFO 1, envelope vetorial e modulacao.
#pragma once

#include "Envelopes.h"
#include "Filters.h"
#include "Lfo.h"
#include "VectorEnvelope.h"

namespace es3
{

// Valores escolhidos por aproximacao; o manual do ES2 descreve o efeito, mas nao publica numeros.
namespace tuning
{
constexpr float voiceGain = 0.30f;          // folga para acordes
constexpr float analogCents = 50.0f;        // desafinacao maxima do botao Analog
constexpr float analogCutoff = 0.05f;       // desvio maximo do corte (em 10 oitavas)
constexpr float unisonPan = 0.6f;
constexpr float fmIndex = 8.0f;             // desvio de frequencia maximo do FM, em multiplos da nota
constexpr float detuneCents = 1.0f;

// Osc Start: quanto do volume a nota ja tem na primeira amostra (o resto entra em um passo de controle). O degrau da onda
// e o que se ouve como clique. No Hard, um reforco curto o destaca ate das bordas de uma dente de serra. Um ataque do
// ENV 3 a partir de 1 ms cobre o clique, como no ES2.
constexpr float freeOpening = 0.8f, hardOpening = 1.0f, hardPunch = 1.0f, punchSeconds = 0.001f, clickAttack = 0.001f;
}

// Uma linha do Router pronta para uso. Para alvos de afinacao, lo e hi ja estao em cents.
struct Route
{
    Target target = Target::Off;
    Source source = Source::Off, via = Source::Off;
    bool viaInverted = false;
    float lo = 0.0f, hi = 0.0f;         // intensidade com "via" no minimo e no maximo
};

// Tudo o que as vozes leem do motor. Atualizado uma vez por passo de controle.
struct Shared
{
    double sampleRate = 44100.0;
    std::array<float, (size_t) kNumParams> p {};         // parametros (os continuos ja suavizados)
    std::array<float, (size_t) kNumSources> source {};   // fontes globais: LFO 2, controladores...
    std::array<float, 128> polyTouch {};
    Route routes[kNumRouters + 3];                       // mais os dois do quadrado XY e o macro Wave
    int numRoutes = 0;
    bool oscScaleRouted = false;                         // ha um "OscLScle" em uso no Router
    bool globalEnv1 = false;                             // ENV 1 nos modos Mono e Retrig
    double bend = 0.0;                                   // semitons
    double lfo1Hz = 0.0;
    bool classic = true;                                 // carater do som (SoundCharacter)
    float cut[2] { 1.0f, 1.0f };                         // botoes Cut ja em cutNorm
    float analogCut = 0.0f;                              // desvio maximo do corte dos filtros pelo botao Analog
    OscillatorBank::Wave waves[kNumOscs] {};
    BlepKernel kernel;
    float digiLimit = 0.6f;
    WaveTables tables;
    int tick = kTick;                                    // passo de controle da qualidade em uso
    bool twice = false;                                  // HQ: filtros e saida das vozes no dobro da taxa
    VectorSettings vector;
    bool vectorMix = false, vectorXY = false, solo = false;
    int soloPoint = 0;

    bool on (int i) const         { return p[(size_t) i] >= 0.5f; }
    int integer (int i) const     { const float v = p[(size_t) i]; return (int) (v + (v < 0.0f ? -0.5f : 0.5f)); }
    float operator[] (int i) const { return p[(size_t) i]; }
};

struct NoteStart
{
    int note = 60;
    float velocity = 1.0f;
    bool glide = false;
    double glideFrom = 60.0;
    float detune = 0.0f;        // posicao no leque do unison, -1..1
    float pan = 0.0f;
    float random = 0.0f;        // sorteio do parametro Analog, comum as vozes da mesma nota
    float randomCut = 0.0f;
};

class Voice
{
public:
    void prepare (std::uint32_t seed);
    void start (const Shared&, const NoteStart&);
    void retrigger (const Shared&, int note, float velocity, bool glide);   // modo Mono
    void slideTo (const Shared&, int note, bool glide);                     // legato
    void release();
    void kill (const Shared&);                          // desvanece em ~3 ms, ao ceder o lugar a outra nota
    void stop()                 { state = State::Free; }

    void control (const Shared&, int n);                // prepara as proximas n amostras
    // Geram n amostras (2n em HQ) e as somam a saida. Os filtros trabalham com quatro vozes por vez.
    static void render (const Shared&, Voice* const* voices, int count, float* left, float* right, int n);
    void resetRate()            { up.clear(); }         // a taxa interna mudou

    bool active() const         { return state != State::Free; }
    bool dying() const          { return state == State::Dying; }
    bool released() const       { return isReleased; }
    int note() const            { return currentNote; }
    double pitch() const        { return pitchNow; }
    float level() const         { return env3.value(); }
    std::uint64_t age = 0;      // ordem de entrada, para o roubo de vozes
    bool pedalHeld = false;     // tecla solta, mas o pedal de sustain esta pressionado

    const VectorEnvelope& vectorEnvelope() const { return vector; }

private:
    struct Scratch { alignas (16) float x[2 * kMaxTick], sine[2 * kMaxTick]; bool useSine; };
    void oscillate (const Shared&, Scratch&, int n);
    void amplify (const Scratch&, float* left, float* right, int n);
    void evaluate (const Shared&);                      // fontes -> soma das modulacoes por alvo
    void makeTargets (const Shared&);
    void setPitchTarget (const Shared&, int note, bool glide, bool newNote);
    float click (const Shared&, bool newVoice);         // comeco da nota conforme o Osc Start; devolve o volume inicial
    EnvTimes times (const Shared&, int which) const;
    float mod (Target t) const  { return m[(size_t) t]; }

    enum class State { Free, Playing, Dying };
    State state = State::Free;
    bool isReleased = false;

    OscillatorBank oscs;
    HalfbandUp up;
    FilterSection filters;
    Envelope1 env1;
    Envelope23 env2, env3;
    Lfo lfo1;
    VectorEnvelope vector;
    Random rng;

    struct Tuned { double note = -1.0e9, hz = 0.0; };
    Tuned tuned[kNumOscs];                              // ultima nota convertida em frequencia: a conta e cara e quase sempre se repete
    OscTargets oscTarget;
    FilterTargets filterTarget;
    struct Amp { float left = 0.0f, right = 0.0f, sine = 0.0f; };
    Amp amp, ampGoal, ampStep, ampTarget;               // atual, fim da rampa, passo por amostra e valor calculado

    std::array<float, (size_t) kNumTargets> m {};       // modulacao acumulada em cada alvo
    std::array<float, (size_t) kNumSources> source {};

    NoteStart info;
    int currentNote = 60;
    double pitchNow = 60.0, glideLeft = 0.0;
    float velocity = 1.0f, lfoAge = 0.0f;
    float random1 = 0.0f, random2 = 0.0f, random2Target = 0.0f;
    float fade = 1.0f, fadeStep = 0.0f;
    float opening = 0.0f;                               // volume inicial de uma nota que ainda nao soou
    bool settling = false;                              // os filtros ainda vao receber a primeira amostra
    float punch = 0.0f, punchStep = 0.0f;               // reforco do Osc Start Hard e quanto resta dele a cada amostra
};

} // namespace es3
