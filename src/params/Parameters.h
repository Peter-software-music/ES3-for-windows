// ES3 - tabela unica de parametros.
// Esta camada nao depende do JUCE: o motor, os testes e a interface usam a mesma definicao.
// Os IDs (ParamSpec::id) sao estaveis: nunca renomeie um ID ja publicado, pois projetos salvos dependem deles.
#pragma once

#include <array>
#include <string>
#include <vector>

namespace es3
{

constexpr int kNumOscs = 3;
constexpr int kNumRouters = 10;
constexpr int kMaxVectorPoints = 16;
constexpr int kNumCtrlSlots = 6;
constexpr int kNumDigiwaves = 100;
constexpr int kMaxVoices = 32;
constexpr int kNumLayers = 5;

enum class ParamKind { Float, Int, Choice, Toggle };

// Como o valor e exibido e digitado.
enum class Unit
{
    None, Percent, Bipolar, Cents, Semitones, Milliseconds, Decibels, CutNorm,
    LfoRate, Lfo2Rate, LfoEg, SustainTime, Osc1Wave, Osc2Wave, Osc3Wave, Digiwave,
    BendDown, Intensity, LoopRate, LoopCount, TimeScale, Coordinate, CtrlNumber, Voices, Blend,
    Distortion, Tone, FxSpeed, Macro,
    Hundredths, Thousandths, GlideTime          // 0.00 a 1.00, 0.000 a 1.000 e milissegundos com uma casa ate 99
};

// Grupos usados pelo sorteio de sons (RND) e pela organizacao no host.
enum class Group
{
    Global, Oscillators, Mix, Filter, Amp, Lfo, Envelope, Router, Vector, VectorPoints, Effects, Midi, Advanced, Macros
};

struct ParamSpec
{
    std::string id;
    std::string name;
    Group group = Group::Global;
    ParamKind kind = ParamKind::Float;
    float min = 0.0f, max = 1.0f, def = 0.0f;
    float skew = 1.0f;                 // proporcao = ((v-min)/(max-min))^skew
    Unit unit = Unit::None;
    bool smooth = false;               // suavizado pelo motor para evitar "zipper noise"
    std::vector<std::string> choices;  // para Choice
    bool retired = false;              // sem efeito: fica na tabela, preso no padrao, para nao mudar a ordem dos outros no host
};

namespace P
{
enum RouterField : int { RTarget, RSource, RVia, RInv, RBypass, RInt, RViaInt, kRouterFields };
enum PointField : int { PtTime, PtMixX, PtMixY, PtPadX, PtPadY, kPointFields };
enum EnvField : int { EAtkMin, EAtkMax, EDec, ESus, ESusTime, ERel, EVel, kEnvFields };
enum OscField : int { OOn, OCoarse, OFine, OWave, ODigi, kOscFields };

enum Index : int
{
    Tune, Analog, Cbd, Glide, BendUp, BendDown, KeyMode, Voices, Unison, OscStart, FltReset, Volume,

    Osc1On, Osc1Coarse, Osc1Fine, Osc1Wave, Osc1Digi,
    Osc2On, Osc2Coarse, Osc2Fine, Osc2Wave, Osc2Digi,
    Osc3On, Osc3Coarse, Osc3Fine, Osc3Wave, Osc3Digi,

    FltOn, FltSeries, FltBlend, FltDrive,
    Flt1Mode, Flt1Cut, Flt1Res,
    Flt2Slope, Flt2Fat, Flt2Cut, Flt2Res, Flt2Fm,
    SineLevel,

    Lfo1Eg, Lfo1Rate, Lfo1Wave, Lfo2Rate, Lfo2Wave,

    Env1AtkMin, Env1AtkMax, Env1Dec, Env1Release, Env1Mode,
    Env2AtkMin, Env2AtkMax, Env2Dec, Env2Sus, Env2SusTime, Env2Rel, Env2Vel,
    Env3AtkMin, Env3AtkMax, Env3Dec, Env3Sus, Env3SusTime, Env3Rel, Env3Vel,

    DistAmount, DistHard, DistTone, ModFxType, ModFxIntensity, ModFxSpeed,

    CtrlA, CtrlB, CtrlC, CtrlD, CtrlE, CtrlF,

    VecMode, VecSolo, VecSelected, VecCount, VecSustain, VecLoop, VecEnvMode, VecCurve,
    VecLoopMode, VecLoopRate, VecLoopCount, VecLoopSmooth, VecTimeScale,
    VecXTarget, VecXInt, VecYTarget, VecYInt,

    Transpose, Aliasing,

    Router0,
    Point0 = Router0 + kNumRouters * kRouterFields,

    // macros (Macros.h)
    MacroDetune = Point0 + kMaxVectorPoints * kPointFields,
    MacroWave, MacroCutoff, MacroReso, MacroMod, MacroAttack, MacroDecay, MacroSustain, MacroRelease,

    // 1.5.4: resposta a velocidade e camadas do oscilador 1 (docs/OSCILADORES.md). O primeiro escolhia o som da 1.5.3 e saiu na 1.5.7
    RetiredCharacter, VelVolume, VelPan,
    LayerTriangle, LayerSaw, LayerSquare, LayerSub1, LayerSub2,

    // 1.5.6: o formato da ressonancia de cada filtro, no menu do botao Res
    Flt1Band, Flt2Band,
    Count
};

constexpr int router (int slot, int field) { return Router0 + slot * kRouterFields + field; }
constexpr int point (int index, int field) { return Point0 + index * kPointFields + field; }
constexpr int osc (int index, int field)   { return Osc1On + index * kOscFields + field; }
constexpr int env23 (int which, int field) { return (which == 2 ? Env2AtkMin : Env3AtkMin) + field; }
constexpr int bandOf (int resonance)       { return resonance == Flt1Res ? Flt1Band : (resonance == Flt2Res ? Flt2Band : -1); }      // -1: nao e uma ressonancia
} // namespace P

constexpr int kNumParams = P::Count;

// ---------------------------------------------------------------- enumeracoes usadas pelo motor
enum class KeyMode { Poly, Mono, Legato };
enum class OscStart { Free, Soft, Hard };
enum class Filter1Mode { Lo, Hi, Peak, BR, BP };
enum class ResonanceBand { Auto, Wide, Narrow, Shelf };    // Auto: um pico no corte; com o corte no maximo, um shelf de 8,5 a 20 kHz
enum class Env1Mode { Poly, Mono, Retrig };
enum class VectorMode { Off, Mix, XY, MixXY };
enum class VectorLoop { Off, Forward, Backward, Alternate };
enum class ModFx { Chorus, Flanger, Phaser };

enum class LfoWave { Triangle, SawDown, SawUp, SquareUni, SquareBi, RandomStep, RandomSmooth };

// Formas de onda na ordem do botao giratorio, em sentido horario a partir de "6 horas".
enum class Osc1Shape { Digi, Triangle, Saw, Square, Pulse, Sine };                      // Sine..FM e continuo
enum class Osc23Shape { Digi, Special, SyncSaw, SyncSquare, Triangle, Saw, Pulse };     // Square..Pulse e continuo

// O parametro "wave" vale 0..11 e o angulo do botao e 180 + 30 * valor graus (medido no painel original:
// as formas ficam a cada 30 graus; o trecho final e continuo ate "5 horas").
constexpr float kWaveMax = 11.0f;
constexpr float kOsc1ContinuousStart = 5.0f;    // Sine -> FM
constexpr float kOsc23ContinuousStart = 6.0f;   // Square -> Pulse fino

enum class Target
{
    Off,
    Pitch123, Pitch1, Pitch2, Pitch3, Detune,
    OscWaves, Osc1Wave, Osc2Wave, Osc3Wave,
    OscWaveB, Osc1WaveB, Osc2WaveB, Osc3WaveB,
    SineLev1, OscLScle, Osc1Levl, Osc2Levl, Osc3Levl,
    Cutoff1, Reso1, Cutoff2, Reso2, LpfFm, Cut12, Cut1Inv2, FltBlend,
    Amp, Pan, Lfo1Asym, Lfo1Curve,
    // alvos escalados
    Lfo1Rate, Env2Atck, Env2Dec, Env2Rel, Env2Time, Env3Atck, Env3Dec, Env3Rel, Env3Time, Glide,
    kCount
};

enum class Source
{
    Off,
    Lfo1, Lfo2, Env1, Env2, Env3, PadX, PadY, Max, Kybd, Velo, Bender, ModWhl, Touch, WhlTouch,
    CtrlA, CtrlB, CtrlC, CtrlD, CtrlE, CtrlF, RndN01, RndN02, SideCh,
    kCount
};

constexpr int kNumTargets = (int) Target::kCount;
constexpr int kNumSources = (int) Source::kCount;

const std::vector<std::string>& targetNames();
const std::vector<std::string>& sourceNames();
bool isSourceBipolar (Source);
bool isPitchTarget (Target);
bool isScaledTarget (Target);

// ---------------------------------------------------------------- tabela
const std::vector<ParamSpec>& paramTable();
const ParamSpec& spec (int index);
int findParam (const std::string& id);          // -1 se nao existir

float toNormalised (const ParamSpec&, float value);
float fromNormalised (const ParamSpec&, float normalised);
float constrain (const ParamSpec&, float value);

// texto <-> valor; usados pela interface, pelo host e pela entrada numerica
std::string valueToText (int index, float value);
bool textToValue (int index, const std::string& text, float& result);

// ---------------------------------------------------------------- conversoes compartilhadas motor/interface
constexpr float kMaxTimeMs = 10000.0f;

float timeFromPosition (float pos01);       // 0..1 -> 0..10000 ms (curva de 4a potencia)
float positionFromTime (float ms);
float lfoRateHz (float pos01);              // 0 = DC, depois 0,01..100 Hz
float lfoRatePosition (float hz);

struct SyncValue { const char* name; double quarters; };                 // quarters considera compasso 4/4
constexpr int kNumSyncValues = 35;
const SyncValue& syncValue (int index);
int syncIndexFromPosition (float magnitude01);   // 0+ = mais rapido (perto do centro), 1 = 32 bars
float positionFromSyncIndex (int index);

// Efeitos: faixas do ES2, com o botao de 0 a 1 percorrendo cada uma.
constexpr float kDistortionDb = 20.0f;      // 0..20 dB
float toneHz (float pos01);                 // 2..20 kHz, logaritmico
float tonePosition (float hz);
float fxSpeedHz (float pos01);              // 0,1..10 Hz, logaritmico
float fxSpeedPosition (float hz);

float pitchModCents (float intensity);      // tabela oficial do manual (0..1 -> 0..3600 cents, com sinal)
float scaledTargetFactor (float mod);       // +1 = x10, -1 = x0,04
double cutoffHz (float cutNorm);            // 0..1 -> 20..20480 Hz (10 oitavas)
float cutFromKnob (float knob);             // posicao do botao Cut -> cutNorm, na curva do ES2 (0,400 -> 0,608)
float knobFromCut (float cutNorm);          // o contrario

const char* ccName (int cc);                // nome curto do controlador MIDI, no estilo do painel

// Valores "crus" de todos os parametros, em unidades reais.
struct Patch
{
    std::array<float, (size_t) kNumParams> v {};

    Patch();   // valores padrao
    void useOldVolume(); // ate a versao 1.5.3, o volume inicial era de -3 dB
    void convertOldCut (bool first = true, bool second = true);   // ate a 1.5.3, o botao Cut era o proprio cutNorm: ele muda de lugar para o corte ficar onde estava
    void useOldMix();   // ate a versao 1.5.0, o padrao do triangulo de mistura era o oscilador 1 sozinho
    void useOldAliasing();      // ate a versao 1.5.4, o padrao era 50%
    float operator[] (int i) const { return v[(size_t) i]; }
    float& operator[] (int i)      { return v[(size_t) i]; }
    bool on (int i) const          { return v[(size_t) i] >= 0.5f; }
    int  i (int idx) const         { return (int) (v[(size_t) idx] + (v[(size_t) idx] >= 0 ? 0.5f : -0.5f)); }
};

} // namespace es3
