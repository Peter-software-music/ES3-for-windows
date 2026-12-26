#include "Family.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "../dsp/Digiwaves.h"
#include "../dsp/MathUtils.h"
#include "../params/Language.h"

namespace es3
{

const SynthInfo& synthInfo (Synth s)
{
    static const SynthInfo list[] = {
        { "ES3", "", 0, 0 }, { "ES2", "es2", 214, 0 }, { "RX1", "rx1", 189, 0xb39a2188u }, { "RXM", "rxm", 201, 0x5f999d4cu },
        { "RXP", "rxp", 202, 0x7499be5bu }, { "RXE", "rxe", 203, 0x6799a9e4u }, { "RFM2", "rfm2", 219, 0x74486934u }
    };
    return list[std::clamp ((int) s, 0, kNumSynths - 1)];
}

Synth synthFromKey (const std::string& key)
{
    std::uint32_t digest = 2166136261u;                 // FNV-1a: os sons guardados pela 1.5.4 trazem outra chave
    for (char c : key) digest = (digest ^ (std::uint8_t) c) * 16777619u;
    for (int i = 1; i < kNumSynths; ++i)
        if (const auto& info = synthInfo ((Synth) i); key == info.key || (info.before != 0 && digest == info.before)) return (Synth) i;
    return Synth::Es3;
}

Synth synthFromPlugin (std::uint32_t id)
{
    for (int i = 1; i < kNumSynths; ++i) if (id == synthInfo ((Synth) i).plugin) return (Synth) i;
    return Synth::Count;
}

namespace
{
// ---------------------------------------------------------------- pecas comuns a todas as tabelas
// O Router de cada sintetizador usa sempre as mesmas linhas.
enum Slot { LfoSlot, FilterSlot, KeySlot, EnvSlot, LevelSlot, BoostSlot };

void put (Patch& p, int i, float v) { p[i] = constrain (spec (i), v); }

void route (Patch& p, int slot, Target t, Source s, Source via = Source::Off)
{
    put (p, P::router (slot, P::RTarget), (float) (int) t);
    put (p, P::router (slot, P::RSource), (float) (int) s);
    put (p, P::router (slot, P::RVia), (float) (int) via);
}

Target targetOf (const Patch& p, int slot) { return (Target) p.i (P::router (slot, P::RTarget)); }

using Set = std::function<void (Patch&, float)>;
using Get = std::function<float (const Patch&)>;
struct Pair { Set set; Get get; };

Pair direct (int i, float scale = 1.0f)
{
    return { [=] (Patch& p, float v) { put (p, i, v * scale); }, [=] (const Patch& p) { return p[i] / scale; } };
}
Pair amount (int slot, bool high, float scale) { return direct (P::router (slot, high ? P::RViaInt : P::RInt), scale); }

// Um lado do triangulo de mistura. O oscilador 2 fica no canto da esquerda; o 1 e o 3, em cima e embaixo na direita.
Pair mixTwoThree()
{
    return { [] (Patch& p, float v) { const float x = clamp01 (v * 0.01f); put (p, P::point (0, P::PtMixX), x); put (p, P::point (0, P::PtMixY), 0.5f - 0.5f * x); },
             [] (const Patch& p) { return 100.0f * p[P::point (0, P::PtMixX)]; } };
}
// O oscilador 1 inteiro mais um tanto do 3 (de 0 a 1): a proporcao entre os dois.
Pair besideOne (float scale)
{
    return { [=] (Patch& p, float v) { put (p, P::point (0, P::PtMixX), 1.0f); put (p, P::point (0, P::PtMixY), 1.0f / (1.0f + clamp01 (v * scale))); },
             [=] (const Patch& p) { return (1.0f / std::max (0.5f, p[P::point (0, P::PtMixY)]) - 1.0f) / scale; } };
}

// O volume de saida. O desconto deixa os presets dos sintetizadores mais fortes perto do volume dos outros sons do ES3.
Pair output (float below) { return { [=] (Patch& p, float v) { put (p, P::Volume, v - below); }, [=] (const Patch& p) { return p[P::Volume] + below; } }; }

Pair octaves (int lowest) { return { [=] (Patch& p, float v) { put (p, P::Transpose, 12.0f * (std::round (v) + (float) lowest)); }, [=] (const Patch& p) { return std::round (p[P::Transpose] / 12.0f) - (float) lowest; } }; }

// Um unico ADSR para o filtro (Env 2) e o volume (Env 3). Com o volume em "gate", o Env 3 so usa parte dele; a queda, que nao
// se ouve com a sustentacao em 100%, guarda qual dos modos e: 0 ms = ataque, gate e soltura; 1 ms = gate e soltura.
enum class Amp { AttackGate, Full, Gate };
Amp ampOf (const Patch& p) { return p[P::Env3Dec] < 0.5f ? Amp::AttackGate : (p[P::Env3Dec] < 1.5f ? Amp::Gate : Amp::Full); }

void applyAmp (Patch& p, Amp mode)
{
    const float attack = mode == Amp::Gate ? 0.0f : p[P::Env2AtkMin];
    put (p, P::Env3AtkMin, attack); put (p, P::Env3AtkMax, attack);
    put (p, P::Env3Dec, mode == Amp::Full ? std::max (2.0f, p[P::Env2Dec]) : (mode == Amp::Gate ? 1.0f : 0.0f));
    put (p, P::Env3Sus, mode == Amp::Full ? p[P::Env2Sus] : 1.0f);
    put (p, P::Env3Rel, p[P::Env2Rel]);
}
Pair shared (int field, float scale = 1.0f)
{
    return { [=] (Patch& p, float v)
             {
                 const auto mode = ampOf (p);
                 put (p, P::env23 (2, field), v * scale);
                 if (field == P::EAtkMin) put (p, P::Env2AtkMax, v * scale);
                 applyAmp (p, mode);
             },
             [=] (const Patch& p) { return p[P::env23 (2, field)] / scale; } };
}
Pair attackOf (int env) { return { [=] (Patch& p, float v) { put (p, P::env23 (env, P::EAtkMin), v); put (p, P::env23 (env, P::EAtkMax), v); }, [=] (const Patch& p) { return p[P::env23 (env, P::EAtkMin)]; } }; }

// Hz, ou compassos quando o valor e zero ou negativo (como no ES2)
Pair lfoRate()
{
    return { [] (Patch& p, float v) { put (p, P::Lfo2Rate, v > 0.0f ? lfoRatePosition (v) : -positionFromSyncIndex ((int) std::lround (-v) - 1)); },
             [] (const Patch& p) { const float r = p[P::Lfo2Rate]; return r >= 0.0f ? lfoRateHz (r) : -(float) (syncIndexFromPosition (-r) + 1); } };
}

struct Chorus { ModFx type; float intensity, speed; };
Pair chorusList (std::vector<Chorus> kinds)             // 0 = desligado
{
    return { [=] (Patch& p, float v)
             {
                 const int n = std::clamp ((int) std::lround (v), 0, (int) kinds.size());
                 put (p, P::ModFxIntensity, n == 0 ? 0.0f : kinds[(size_t) n - 1].intensity);
                 if (n > 0) { put (p, P::ModFxType, (float) (int) kinds[(size_t) n - 1].type); put (p, P::ModFxSpeed, fxSpeedPosition (kinds[(size_t) n - 1].speed)); }
             },
             [=] (const Patch& p)
             {
                 const float now = p[P::ModFxIntensity];
                 int best = 0;
                 float distance = now;
                 for (size_t i = 0; i < kinds.size(); ++i) if (const float d = std::fabs (now - kinds[i].intensity); d < distance) { distance = d; best = (int) i + 1; }
                 return (float) best;
             } };
}

template <typename E> int indexIn (const std::vector<E>& list, E value)
{
    const auto at = std::find (list.begin(), list.end(), value);
    return at == list.end() ? 0 : (int) (at - list.begin());
}
Pair targets (int slot, std::vector<Target> list)
{
    return { [=] (Patch& p, float v) { put (p, P::router (slot, P::RTarget), (float) (int) list[(size_t) std::clamp ((int) std::lround (v), 0, (int) list.size() - 1)]); },
             [=] (const Patch& p) { return (float) indexIn (list, targetOf (p, slot)); } };
}

constexpr float kVibrato = 0.76f, kWah = 0.4f, kPulseSweep = 0.9f;          // com os controles no maximo: uma oitava, quatro oitavas, quase toda a largura

// A linha do LFO no RX1, que muda de escala conforme o destino: na afinacao, o maximo e uma oitava para cada lado.
float lfoReach (const Patch& p)     { return targetOf (p, LfoSlot) == Target::Pitch123 ? kVibrato : 1.0f; }
Pair lfoAmount (bool high)
{
    const int at = P::router (LfoSlot, high ? P::RViaInt : P::RInt);
    return { [=] (Patch& p, float v) { put (p, at, 0.01f * v * lfoReach (p)); }, [=] (const Patch& p) { return 100.0f * p[at] / lfoReach (p); } };
}
Pair lfoTargets (std::vector<Target> list)
{
    const auto choice = targets (LfoSlot, std::move (list));
    return { [=] (Patch& p, float v)
             {
                 const float before = lfoReach (p);
                 choice.set (p, v);
                 for (int field : { P::RInt, P::RViaInt }) put (p, P::router (LfoSlot, field), p[P::router (LfoSlot, field)] * lfoReach (p) / before);
             }, choice.get };
}

// O controlador MIDI de uma linha do Router. No arquivo: -1 = nenhum, 1 = Mod Wheel, 128 = pressao da tecla, ou o numero de outro
Pair controller (int slot, int field, int spare)
{
    return { [=] (Patch& p, float v)
             {
                 const int n = (int) std::lround (v);
                 if (n > 1 && n < 128) put (p, P::CtrlA + spare, (float) n);
                 put (p, P::router (slot, field), (float) (int) (n < 0 ? Source::Off : n <= 1 ? Source::ModWhl : n >= 128 ? Source::Touch : (Source) ((int) Source::CtrlA + spare)));
             },
             [=] (const Patch& p)
             {
                 const auto s = (Source) p.i (P::router (slot, field));
                 return s == Source::Off ? -1.0f : s == Source::ModWhl ? 1.0f : s == Source::Touch ? 128.0f : p[P::CtrlA + spare];
             } };
}
constexpr float kPulseStart = kOsc23ContinuousStart, kPulseRange = kWaveMax - kOsc23ContinuousStart;

// largura do pulso (0,5 a 1) <-> botao do oscilador 2
float pulseKnob (float width)  { return kPulseStart + kPulseRange * clamp01 ((width - 0.5f) / 0.49f); }
float pulseWidth (float knob)  { return 0.5f + 0.49f * clamp01 ((knob - kPulseStart) / kPulseRange); }

// ---------------------------------------------------------------- harmonicos do RFM2
float intensityForCents (float cents)                    // o inverso de pitchModCents
{
    float low = 0.0f, high = 1.0f;
    for (int i = 0; i < 24; ++i) { const float mid = 0.5f * (low + high); (pitchModCents (mid) < cents ? low : high) = mid; }
    return 0.5f * (low + high);
}
enum { ModPitchSlot = 2, WheelFm = 3, WheelVibrato = 4, ReachOne = 5, ReachTwo = 6, FixedA = 7, FixedB = 8 };

void setRatio (Patch& p, int osc, float ratio)
{
    const float semis = 12.0f * std::log2 (std::max (0.05f, ratio)), reach = std::max (0.0f, semis - 36.0f);
    const float inside = semis - reach, coarse = std::round (inside);
    put (p, P::osc (osc, P::OCoarse), coarse);
    put (p, P::osc (osc, P::OFine), 100.0f * (inside - coarse));
    put (p, P::router (osc == 0 ? ReachOne : ReachTwo, P::RInt), reach > 0.0f ? intensityForCents (100.0f * reach) : 0.0f);
}
float ratioOf (const Patch& p, int osc)
{
    const float semis = p[P::osc (osc, P::OCoarse)] + 0.01f * p[P::osc (osc, P::OFine)] + 0.01f * pitchModCents (p[P::router (osc == 0 ? ReachOne : ReachTwo, P::RInt)]);
    return std::exp2 (semis / 12.0f);
}
// Harmonico 0 vale meio; a afinacao fina soma ate meio harmonico.
float harmonicOf (float ratio)             { return ratio < 0.501f ? 0.0f : std::round (ratio); }
float wholeOf (float harmonic)             { return harmonic < 0.5f ? 0.5f : std::round (harmonic); }
Pair harmonic (int osc)
{
    return { [=] (Patch& p, float v) { const float r = ratioOf (p, osc); setRatio (p, osc, wholeOf (v) + r - wholeOf (harmonicOf (r))); }, [=] (const Patch& p) { return harmonicOf (ratioOf (p, osc)); } };
}
Pair harmonicFine (int osc)
{
    return { [=] (Patch& p, float v) { setRatio (p, osc, wholeOf (harmonicOf (ratioOf (p, osc))) + std::clamp (v, -0.499f, 0.499f)); },
             [=] (const Patch& p) { const float r = ratioOf (p, osc); return r - wholeOf (harmonicOf (r)); } };
}

// A profundidade da FM cresce com o quadrado do botao do oscilador 1; a do RFM2, em linha reta.
float fmIntensity (const Patch& p)         { const float f = clamp01 ((p[P::Osc1Wave] - kOsc1ContinuousStart) / (kWaveMax - kOsc1ContinuousStart)); return f * f; }
float fmEnvelope (const Patch& p)
{
    const float shift = p[P::router (FilterSlot, P::RInt)], base = std::sqrt (fmIntensity (p));
    return shift <= 0.0f ? shift : (shift + base) * (shift + base) - base * base;
}
void setFm (Patch& p, float intensity, float envelope)
{
    const float base = std::sqrt (clamp01 (intensity));
    put (p, P::Osc1Wave, kOsc1ContinuousStart + (kWaveMax - kOsc1ContinuousStart) * base);
    put (p, P::router (FilterSlot, P::RInt), envelope <= 0.0f ? envelope : std::sqrt (base * base + envelope) - base);
}

// As dez formas do modulador, da senoide a mais aspera, com as Digiwaves do ES3.
const std::vector<int>& modulatorWaves()
{
    static const std::vector<int> list = []
    {
        const char* names[] = { "sine", "orgn1", "orgn3", "harm1", "harm2", "reed1", "reed3", "stng1", "saw5", "puls5" };
        std::vector<int> found;
        for (const char* n : names)
        {
            int at = 0;
            for (int i = 0; i < kNumDigiwaves; ++i) if (digiwaveNames()[(size_t) i] == n) at = i + 1;
            found.push_back (at > 0 ? at : (found.empty() ? 1 : found.back()));
        }
        return found;
    }();
    return list;
}

// ---------------------------------------------------------------- construcao das tabelas
struct Table
{
    std::vector<FamilyControl> list;
    FamilyControl& add (const char* name, int position, float min, float max, float start, Reading r, float weight, float likeness, Pair how)
    { return list.emplace_back (FamilyControl { name, position, min, max, start, r, weight, likeness, std::move (how.set), std::move (how.get) }); }
    void percent (const char* name, int position, float start, float weight, float likeness, Pair how) { add (name, position, 0, 100, start, Reading::Percent, weight, likeness, std::move (how)); }
    void both (const char* name, int position, float start, float weight, float likeness, Pair how)    { add (name, position, -100, 100, start, Reading::Percent, weight, likeness, std::move (how)); }
    void time (const char* name, int position, float start, float weight, float likeness, Pair how, float max = 10000.0f) { add (name, position, 0, max, start, Reading::Time, weight, likeness, std::move (how)).skew = 0.25f; }
    void choice (const char* name, int position, float start, float weight, float likeness, Pair how, std::vector<const char*> names)
    { const float last = (float) names.size() - 1.0f; add (name, position, 0, last, start, Reading::Choice, weight, likeness, std::move (how)).choices = std::move (names); }
    void bends (int up, int down, float start)
    {
        add ("Bend Up", up, 0, 24, start, Reading::Semitones, 1, 1, direct (P::BendUp));
        add ("Bend Down", down, -1, 24, -1, Reading::BendDown, 1, 1, direct (P::BendDown));
    }
    void tune (int position) { add ("Tune", position, -20, 20, 0, Reading::Cents, 1, 1, direct (P::Tune)); }
};

constexpr float kCutoffLikeness = 0.85f, kResoLikeness = 0.75f, kEnvLikeness = 0.95f;

std::vector<FamilyControl> rx1Table()
{
    Table t;
    t.tune (1);
    t.time ("Glide", 2, 0, 2, 0.95f, direct (P::Glide), 5000);
    t.percent ("Osc Mix", 3, 47, 8, 0.9f, mixTwoThree());
    t.percent ("Drive", 4, 34, 6, 0.7f, direct (P::FltDrive, 0.01f));
    // negativo: queda; positivo: ataque; no meio, a modulacao fica parada no valor cheio, que so a velocity muda
    t.add ("Mod Env Time", 5, -5000, 5000, 0, Reading::Time, 5, 0.8f,
           { [] (Patch& p, float v)
             {
                 put (p, P::Env1Release, v >= 0.0f ? 1.0f : 0.0f);
                 put (p, P::Env1AtkMin, std::max (0.0f, v)); put (p, P::Env1AtkMax, std::max (0.0f, v));
                 put (p, P::Env1Dec, v >= 0.0f ? 10000.0f : -v);
             },
             [] (const Patch& p) { return p.on (P::Env1Release) ? p[P::Env1AtkMin] : -p[P::Env1Dec]; } }).skew = 0.25f;
    t.percent ("Mod Env Vel Min", 6, 0, 2, 0.7f, amount (EnvSlot, false, 0.01f));
    t.percent ("Mod Env Vel Max", 7, 15.079f, 4, 0.7f, amount (EnvSlot, true, 0.01f));
    t.percent ("Resonance", 8, 37.008f, 10, kResoLikeness, direct (P::Flt2Res, 0.01f));
    t.time ("Release", 9, 4.04f, 5, kEnvLikeness, shared (P::ERel));
    t.time ("Attack", 10, 0.797f, 5, kEnvLikeness, shared (P::EAtkMin));
    t.percent ("Cutoff", 11, 37.795f, 14, kCutoffLikeness, direct (P::Flt2Cut, 0.01f));
    t.time ("Decay", 12, 645, 5, kEnvLikeness, shared (P::EDec));
    t.percent ("Sustain", 13, 37.7f, 5, kEnvLikeness, shared (P::ESus, 0.01f));
    t.both ("ADSR Vel Min", 15, 3.175f, 3, 0.8f, amount (FilterSlot, false, 0.01f));
    t.both ("ADSR Vel Max", 16, 50.794f, 6, 0.8f, amount (FilterSlot, true, 0.01f));
    // 0 triangulo, 1 dente de serra, 2 quadrada; dai em diante o pulso estreita meio ponto por passo, ate 0,5%
    t.add ("Waveform", 17, 0, 101, 1, Reading::Pulse, 12, 0.85f,
           { [] (Patch& p, float v) { v = std::round (v); put (p, P::Osc2Wave, v < 0.5f ? 4.0f : (v < 1.5f ? 5.0f : pulseKnob (0.5f + 0.005f * (v - 2.0f)))); },
             [] (const Patch& p) { const float w = p[P::Osc2Wave]; return w < 4.5f ? 0.0f : (w < 5.5f ? 1.0f : std::round (2.0f + 200.0f * (pulseWidth (w) - 0.5f))); } });
    // Desligado, nada entra no filtro, e ha bumbos feitos so com a ressonancia: um impulso no comeco da nota (Flt Reset) a poe
    // para oscilar. O som de fora (Ext) nao chega aos osciladores do ES3 e fica mudo, como no original sem nada ligado a entrada.
    struct Sub { float wave, coarse; bool on; };
    static const std::vector<Sub> subs { { 6.0f, -12, true }, { 6.0f, -24, true }, { 8.5f, -24, true }, { 8.5f, -12, true }, { 5.0f, -12, true }, { 6.0f, 0, false }, { 1.0f, 0, true }, { 6.0f, -12, false } };
    t.choice ("Sub", 18, 1, 8, 0.7f,
              { [] (Patch& p, float v) { const auto& s = subs[(size_t) std::clamp ((int) std::lround (v), 0, (int) subs.size() - 1)]; put (p, P::Osc3On, s.on ? 1.0f : 0.0f); put (p, P::FltReset, s.on ? 0.0f : 1.0f); put (p, P::Osc3Wave, s.wave); put (p, P::Osc3Coarse, s.coarse); },
                [] (const Patch& p)
                {
                    for (size_t i = 0; i < subs.size(); ++i)
                        if (p.on (P::Osc3On) == subs[i].on && std::fabs (p[P::Osc3Wave] - subs[i].wave) < 0.05f && p[P::Osc3Coarse] == subs[i].coarse) return (float) i;
                    return p.on (P::Osc3On) ? 0.0f : 5.0f;
                } },
              { "Square -1", "Square -2", "Pulse -2", "Pulse -1", "Saw -1", "Off", "Noise", "Ext" });
    t.choice ("Octave", 19, 3, 3, 0.9f, octaves (-2), { "32", "16", "8", "4", "2" });
    static const std::vector<std::pair<float, float>> slopes { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 2, 1 } };
    t.choice ("Slope", 20, 2, 5, 0.75f,
              { [] (Patch& p, float v) { const auto s = slopes[(size_t) std::clamp ((int) std::lround (v), 0, 3)]; put (p, P::Flt2Slope, s.first); put (p, P::Flt2Fat, s.second); },
                [] (const Patch& p) { return p[P::Flt2Slope] + (p.on (P::Flt2Fat) && p[P::Flt2Slope] > 1.5f ? 1.0f : 0.0f); } },
              { "12 dB", "18 dB", "24 dB", "24 dB fat" });
    t.percent ("Key Follow", 21, 50, 3, 0.9f, amount (KeySlot, false, 0.005f));
    t.choice ("Amp Mode", 22, 1, 4, 0.9f, { [] (Patch& p, float v) { applyAmp (p, (Amp) std::clamp ((int) std::lround (v), 0, 2)); }, [] (const Patch& p) { return (float) (int) ampOf (p); } }, { "AGateR", "ADSR", "GateR" });
    // ganho = 1 + (valor - 1): o Router soma ao volume da nota
    auto level = [] (bool high) { return Pair { [=] (Patch& p, float v) { put (p, P::router (LevelSlot, high ? P::RViaInt : P::RInt), 0.01f * v - 1.0f); }, [=] (const Patch& p) { return 100.0f + 100.0f * p[P::router (LevelSlot, high ? P::RViaInt : P::RInt)]; } }; };
    t.percent ("Amp Vel Min", 23, 22.047f, 2, 0.9f, level (false));
    t.percent ("Amp Vel Max", 24, 61.417f, 2, 0.9f, level (true));
    // o ultimo destino e a intensidade do LFO: a linha do LFO passa a ser controlada pelo Env 1, no lugar do Mod Wheel
    static const std::vector<Target> envTargets { Target::Pitch123, Target::Osc2Wave, Target::Osc3Levl, Target::Cutoff2, Target::Reso2, Target::Amp, Target::LpfFm, Target::Off };
    const auto envTarget = targets (EnvSlot, envTargets);
    t.choice ("Mod Env Dest", 25, 6, 4, 0.75f,
              { [envTarget] (Patch& p, float v) { envTarget.set (p, v); put (p, P::router (LfoSlot, P::RVia), (float) (int) (v > 6.5f ? Source::Env1 : Source::ModWhl)); }, envTarget.get },
              { "Pitch", "Pulse Width", "Mix", "Cutoff", "Resonance", "Volume", "Filter FM", "LFO Amp" });
    t.choice ("LFO Dest", 26, 0, 3, 0.8f, lfoTargets ({ Target::Pitch123, Target::Osc2Wave, Target::Osc3Levl, Target::Cutoff2, Target::Reso2, Target::Amp }), { "Pitch", "Pulse Width", "Mix", "Cutoff", "Resonance", "Volume" });
    static const LfoWave waves[] = { LfoWave::Triangle, LfoWave::SawUp, LfoWave::SawDown, LfoWave::SquareBi, LfoWave::RandomStep, LfoWave::RandomSmooth };
    t.choice ("LFO Wave", 27, 0, 3, 0.85f,
              { [] (Patch& p, float v)
                {
                    const int n = std::clamp ((int) std::lround (v), 0, 6);
                    if (n < 6) put (p, P::Lfo2Wave, (float) (int) waves[n]);
                    put (p, P::router (LfoSlot, P::RSource), (float) (int) (n == 6 ? Source::SideCh : Source::Lfo2));
                },
                [] (const Patch& p)
                {
                    if ((Source) p.i (P::router (LfoSlot, P::RSource)) == Source::SideCh) return 6.0f;
                    for (int i = 0; i < 6; ++i) if (p.i (P::Lfo2Wave) == (int) waves[i]) return (float) i;
                    return 0.0f;
                } },
              { "Triangle", "Ramp", "Saw", "Square", "S & H", "S & H Lag", "Ext" });
    t.percent ("LFO Wheel Min", 28, 2.362f, 3, 0.7f, lfoAmount (false));
    t.percent ("LFO Wheel Max", 29, 25.197f, 2, 0.7f, lfoAmount (true));
    t.percent ("Analog", 30, 30, 4, 0.7f, direct (P::Analog, 0.01f));
    t.bends (31, 36, 2);
    t.add ("Out Level", 32, -40, 10, -3, Reading::Decibels, 2, 0.95f, direct (P::Volume));
    // com uma voz so, cada tecla reinicia os envelopes; em Legato, as ligadas nao reiniciam e so elas tem portamento
    t.add ("Voices", 33, 0, 16, 15, Reading::Choice, 1, 0.9f,
           { [] (Patch& p, float v)
             {
                 const int n = (int) std::lround (v);
                 put (p, P::KeyMode, (float) (int) (n >= 16 ? KeyMode::Legato : n == 0 ? KeyMode::Mono : KeyMode::Poly));
                 if (n > 0 && n < 16) put (p, P::Voices, (float) n + 1.0f);
             },
             [] (const Patch& p) { const auto m = (KeyMode) p.i (P::KeyMode); return m == KeyMode::Legato ? 16.0f : m == KeyMode::Mono ? 0.0f : p[P::Voices] - 1.0f; } }).choices =
        { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "Legato" };
    t.choice ("Chorus", 34, 0, 5, 0.6f, chorusList ({ { ModFx::Chorus, 0.35f, 0.5f }, { ModFx::Chorus, 0.55f, 0.8f }, { ModFx::Chorus, 0.8f, 0.3f } }), { "Off", "C1", "C2", "Ens" });
    t.add ("LFO Rate", 35, -35, 24.5f, 7.01f, Reading::Rate, 3, 0.95f, lfoRate());
    t.choice ("Filter Boost", 38, 0, 1, 0.6f, amount (BoostSlot, false, 1.0f), { "Off", "On" });
    return t.list;
}

std::vector<FamilyControl> rxmTable()
{
    Table t;
    t.time ("Glide", 1, 22.6f, 3, 0.95f, direct (P::Glide), 5000);
    t.choice ("Octave", 2, 1, 3, 0.9f, octaves (-2), { "32", "16", "8" });
    t.percent ("Mix", 3, 0, 14, 0.95f, mixTwoThree());
    t.percent ("Cutoff", 4, 34.646f, 14, kCutoffLikeness, direct (P::Flt2Cut, 0.01f));
    t.percent ("Resonance", 5, 50.394f, 12, kResoLikeness, direct (P::Flt2Res, 0.01f));
    t.add ("Filter Decay", 6, 1, 5000, 2400, Reading::Time, 8, 0.9f, { [] (Patch& p, float v) { put (p, P::Env2Dec, v); put (p, P::Env2Rel, v); }, [] (const Patch& p) { return p[P::Env2Dec]; } }).skew = 0.25f;
    t.percent ("Filter Int", 7, 27, 8, 0.8f, amount (FilterSlot, false, 0.01f));
    t.percent ("Filter Velo", 8, 65, 4, 0.85f, direct (P::Env2Vel, 0.01f));
    t.time ("Volume Decay", 9, 6050, 8, 0.9f, direct (P::Env3Dec));
    t.percent ("Volume Velo", 10, 9, 3, 0.85f, direct (P::Env3Vel, 0.01f));
    t.percent ("Overdrive", 11, 0, 7, 0.6f, direct (P::DistAmount, 0.007f));
    t.add ("Volume", 12, -20, 0, 0, Reading::Decibels, 2, 0.95f, output (3.0f));
    t.bends (13, 14, 12);
    t.tune (15);
    return t.list;
}

// vibrato para um lado, wah para o outro
Pair vibratoOrWah()
{
    return { [] (Patch& p, float v)
             {
                 put (p, P::router (LfoSlot, P::RTarget), (float) (int) (v > 0.0f ? Target::Cutoff2 : Target::Pitch123));
                 put (p, P::router (LfoSlot, P::RInt), 0.01f * (v > 0.0f ? v * kWah : -v * kVibrato));
             },
             [] (const Patch& p) { const float x = p[P::router (LfoSlot, P::RInt)]; return targetOf (p, LfoSlot) == Target::Cutoff2 ? 100.0f * x / kWah : -100.0f * x / kVibrato; } };
}

std::vector<FamilyControl> rxpTable()
{
    Table t;
    t.choice ("Octave", 1, 2, 3, 0.9f, octaves (-1), { "16", "8", "4" });
    const char* layers[] = { "Triangle", "Sawtooth", "Square", "-1 Octave", "-2 Octaves" };
    const float starts[] = { 0, 0, 28, 32, 100 };
    for (int l = 0; l < kNumLayers; ++l) t.percent (layers[l], 2 + l, starts[l], 4, 0.9f, direct (P::LayerTriangle + l, 0.01f));
    t.percent ("Noise", 7, 0, 3, 0.8f, besideOne (0.01f));
    t.percent ("Cutoff", 8, 22.047f, 14, kCutoffLikeness, direct (P::Flt2Cut, 0.01f));
    t.percent ("Resonance", 9, 33.071f, 10, kResoLikeness, direct (P::Flt2Res, 0.01f));
    t.percent ("Key Follow", 10, 100, 3, 0.9f, amount (KeySlot, false, 0.005f));
    t.both ("Filter Int", 11, 76, 8, 0.8f, amount (FilterSlot, false, 0.01f));
    t.percent ("Filter Velo", 12, 100, 3, 0.85f, direct (P::Env2Vel, 0.01f));
    t.percent ("Volume Velo", 13, 0, 3, 0.85f, direct (P::Env3Vel, 0.01f));
    t.choice ("Amp Mode", 14, 1, 2, 0.7f, { [] (Patch& p, float v) { applyAmp (p, v > 0.5f ? Amp::Full : Amp::Gate); }, [] (const Patch& p) { return ampOf (p) == Amp::Full ? 1.0f : 0.0f; } }, { "Gate", "ADSR" });
    t.time ("Attack", 15, 0, 4, 0.9f, shared (P::EAtkMin));
    t.time ("Decay", 16, 568, 5, kEnvLikeness, shared (P::EDec));
    t.percent ("Sustain", 17, 0, 5, kEnvLikeness, shared (P::ESus, 0.01f));
    t.time ("Release", 18, 40.3f, 4, kEnvLikeness, shared (P::ERel));
    t.percent ("Overdrive", 19, 36, 7, 0.6f, direct (P::DistAmount, 0.007f));
    t.percent ("Chorus", 20, 0, 5, 0.6f, direct (P::ModFxIntensity, 0.01f));
    t.add ("Volume", 21, -20, 0, 0, Reading::Decibels, 2, 0.95f, output (6.0f));
    t.add ("Speed", 22, 0.02f, 20, 5, Reading::Hertz, 3, 0.95f, lfoRate()).skew = 1.0f / 3.0f;
    t.both ("Vib/Wah", 23, 0, 4, 0.7f, vibratoOrWah());
    t.bends (24, 25, 12);
    t.tune (26);
    return t.list;
}

std::vector<FamilyControl> rxeTable()
{
    Table t;
    t.choice ("Octave", 1, 1, 3, 0.9f, octaves (-1), { "16", "8", "4" });
    // 1 dente de serra; 2 quadrada; dai em diante o pulso estreita meio ponto por passo. O LFO e vibrato na serra e largura no pulso
    t.add ("Wave", 2, 1, 101, 1, Reading::Pulse, 14, 0.85f,
           { [] (Patch& p, float v)
             {
                 v = std::round (v);
                 const bool wasPulse = p[P::Osc2Wave] > 5.5f, isPulse = v > 1.5f;
                 const float depth = p[P::router (LfoSlot, P::RInt)] / (wasPulse ? kPulseSweep : kVibrato);
                 put (p, P::Osc2Wave, isPulse ? pulseKnob (0.5f + 0.005f * (v - 2.0f)) : 5.0f);
                 put (p, P::router (LfoSlot, P::RTarget), (float) (int) (isPulse ? Target::Osc2Wave : Target::Pitch123));
                 put (p, P::router (LfoSlot, P::RInt), depth * (isPulse ? kPulseSweep : kVibrato));
             },
             [] (const Patch& p) { const float w = p[P::Osc2Wave]; return w < 5.5f ? 1.0f : std::round (2.0f + 200.0f * (pulseWidth (w) - 0.5f)); } });
    t.percent ("Cutoff", 3, 35.433f, 14, kCutoffLikeness, direct (P::Flt2Cut, 0.01f));
    t.percent ("Resonance", 4, 6.299f, 10, kResoLikeness, direct (P::Flt2Res, 0.01f));
    t.both ("AR Int", 5, 24, 8, 0.8f, amount (FilterSlot, false, 0.01f));
    t.percent ("Velo Filter", 6, 53, 3, 0.85f, direct (P::Env2Vel, 0.01f));
    t.percent ("Velo Volume", 7, 10, 3, 0.85f, direct (P::Env3Vel, 0.01f));
    t.time ("Attack", 8, 240, 5, kEnvLikeness, shared (P::EAtkMin));
    t.time ("Release", 9, 1280, 5, kEnvLikeness, shared (P::ERel));
    t.choice ("Chorus", 10, 1, 10, 0.6f, chorusList ({ { ModFx::Chorus, 0.4f, 0.5f }, { ModFx::Chorus, 0.65f, 0.7f }, { ModFx::Chorus, 0.9f, 0.35f } }), { "Off", "Chorus I", "Chorus II", "Ensemble" });
    t.add ("Volume", 11, -20, 0, -0.8f, Reading::Decibels, 2, 0.95f, output (3.0f));
    t.add ("Speed", 12, 0.02f, 20, 1, Reading::Hertz, 3, 0.95f, lfoRate()).skew = 1.0f / 3.0f;
    t.percent ("Vib/PWM", 13, 6, 5, 0.75f,
               { [] (Patch& p, float v) { put (p, P::router (LfoSlot, P::RInt), 0.01f * v * (targetOf (p, LfoSlot) == Target::Osc2Wave ? kPulseSweep : kVibrato)); },
                 [] (const Patch& p) { return 100.0f * p[P::router (LfoSlot, P::RInt)] / (targetOf (p, LfoSlot) == Target::Osc2Wave ? kPulseSweep : kVibrato); } });
    t.bends (14, 15, 12);
    t.tune (16);
    return t.list;
}

std::vector<FamilyControl> rfm2Table()
{
    Table t;
    auto unit = [&t] (const char* name, int position, float min, float start, float weight, float likeness, Pair how) -> FamilyControl&
    { return t.add (name, position, min, 1, start, min < 0.0f ? Reading::Signed : Reading::Fraction, weight, likeness, std::move (how)); };
    t.add ("Voices", 2, 0, 16, 16, Reading::Choice, 1, 1,
           { [] (Patch& p, float v) { const int n = (int) std::lround (v); put (p, P::KeyMode, n == 0 ? 1.0f : (n == 1 ? 2.0f : 0.0f)); put (p, P::Voices, (float) std::max (2, n)); },        // com o Unison, duas por nota
             [] (const Patch& p) { const int m = p.i (P::KeyMode); return m == 1 ? 0.0f : (m == 2 ? 1.0f : std::max (2.0f, p[P::Voices])); } }).choices =
        { "Mono", "Legato", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16" };
    t.choice ("Unison", 3, 0, 2, 0.7f, direct (P::Unison), { "Off", "On" });
    t.add ("Transpose", 4, -24, 24, 0, Reading::Semitones, 2, 1, direct (P::Transpose));
    t.add ("Tune", 5, -50, 50, 0, Reading::Cents, 1, 1, direct (P::Tune));
    t.add ("Main Level", 6, -84, 12, -6, Reading::Decibels, 2, 0.95f, direct (P::Volume)).skew = 2.0f;
    unit ("Velocity", 7, 0, 0.64f, 3, 0.85f, direct (P::Env3Vel));
    t.time ("Glide", 9, 0, 2, 0.95f, direct (P::Glide), 5000);
    t.add ("Carrier Harmonic", 11, 0, 36, 1, Reading::Number, 10, 0.95f, harmonic (0));
    t.add ("Carrier Fine", 12, -0.5f, 0.5f, 0, Reading::Signed, 3, 0.95f, harmonicFine (0));
    unit ("FM Intensity", 13, 0, 0.113f, 14, 0.7f, { [] (Patch& p, float v) { setFm (p, v, fmEnvelope (p)); }, fmIntensity });
    t.add ("Stereo Detune", 14, 0, 50, 0, Reading::Cents, 3, 0.6f,
           { [] (Patch& p, float v) { put (p, P::Analog, v / 50.0f); if (v > 0.5f) put (p, P::Unison, 1.0f); }, [] (const Patch& p) { return 50.0f * p[P::Analog]; } });
    // a nota deixa de mudar a afinacao da portadora: o Router tira o que o teclado soma
    t.choice ("Fixed Carrier", 16, 0, 2, 0.6f,
              { [] (Patch& p, float v)
                {
                    put (p, P::router (FixedA, P::RInt), v > 0.5f ? -1.0f : 0.0f);
                    put (p, P::router (FixedB, P::RInt), v > 0.5f ? -intensityForCents (2400.0f) : 0.0f);
                },
                [] (const Patch& p) { return p[P::router (FixedA, P::RInt)] < -0.5f ? 1.0f : 0.0f; } }, { "Off", "On" });
    t.add ("Modulator Harmonic", 19, 1, 36, 1, Reading::Number, 10, 0.95f, harmonic (1));
    t.add ("Modulator Fine", 20, -0.5f, 0.5f, 0, Reading::Signed, 3, 0.95f, harmonicFine (1));
    t.add ("Modulator Wave", 21, 0, 9, 0, Reading::Number, 6, 0.4f,
           { [] (Patch& p, float v) { put (p, P::Osc2Digi, (float) modulatorWaves()[(size_t) std::clamp ((int) std::lround (v), 0, 9)]); },
             [] (const Patch& p) { return (float) indexIn (modulatorWaves(), p.i (P::Osc2Digi)); } });
    unit ("Sub Osc Level", 25, 0, 0, 4, 0.8f, besideOne (0.62f));       // a senoide das Digiwaves e 4 dB mais forte
    t.time ("Mod Attack", 30, 0.033f, 4, 0.9f, attackOf (2));
    t.time ("Mod Decay", 32, 240, 5, 0.9f, direct (P::Env2Dec));
    unit ("Mod Sustain", 33, 0, 0.246f, 5, 0.9f, direct (P::Env2Sus));
    t.time ("Mod Release", 34, 58, 3, 0.9f, direct (P::Env2Rel));
    unit ("Env to FM", 35, -1, 0.63f, 9, 0.7f, { [] (Patch& p, float v) { setFm (p, fmIntensity (p), v); }, fmEnvelope });
    unit ("Env to Pitch", 36, -1, 0, 3, 0.5f, amount (ModPitchSlot, false, 1.0f));
    t.time ("Vol Attack", 41, 0.48f, 4, kEnvLikeness, attackOf (3));
    t.time ("Vol Decay", 43, 500, 4, kEnvLikeness, direct (P::Env3Dec));
    unit ("Vol Sustain", 44, 0, 0.427f, 4, kEnvLikeness, direct (P::Env3Sus));
    t.time ("Vol Release", 45, 72, 4, kEnvLikeness, direct (P::Env3Rel));
    t.add ("LFO Rate", 49, 0.01f, 100, 5, Reading::Hertz, 3, 0.95f, lfoRate()).skew = 0.25f;
    unit ("Vib/FM", 54, -1, 0, 4, 0.6f,
          { [] (Patch& p, float v) { put (p, P::router (LfoSlot, P::RTarget), (float) (int) (v > 0.0f ? Target::Osc1Wave : Target::Pitch123)); put (p, P::router (LfoSlot, P::RInt), 0.5f * std::fabs (v)); },
            [] (const Patch& p) { const float x = 2.0f * p[P::router (LfoSlot, P::RInt)]; return targetOf (p, LfoSlot) == Target::Osc1Wave ? x : -x; } });
    t.add ("FM Controller", 63, -1, 128, 1, Reading::Number, 0.5f, 0.7f, controller (WheelFm, P::RSource, 4));
    unit ("Wheel FM", 64, 0, 0, 1, 0.6f, amount (WheelFm, false, 1.0f));
    t.add ("Vibrato Controller", 65, -1, 128, 1, Reading::Number, 0.5f, 0.7f, controller (WheelVibrato, P::RVia, 5));
    unit ("Wheel Vibrato", 66, 0, 0.2f, 1, 0.6f, amount (WheelVibrato, true, 0.5f));
    t.add ("Bend Range", 69, 0, 24, 2, Reading::Semitones, 1, 1, { [] (Patch& p, float v) { put (p, P::BendUp, v); put (p, P::BendDown, -1.0f); }, [] (const Patch& p) { return p[P::BendUp]; } });
    return t.list;
}

// O que cada sintetizador tem de fixo.
Patch skeleton (Synth s)
{
    Patch p;
    for (int r = 0; r < kNumRouters; ++r) { route (p, r, Target::Off, Source::Off); p[P::router (r, P::RInt)] = p[P::router (r, P::RViaInt)] = 0.0f; }
    p[P::FltSeries] = 1.0f;                             // so o filtro 2, que tem as inclinacoes
    p[P::FltBlend] = 1.0f;
    p[P::Flt2Slope] = 2.0f;
    p[P::Flt2Fat] = 0.0f;
    p[P::Env3Vel] = 0.0f;
    p[P::Env3Dec] = 100.0f;
    p[P::Voices] = 16.0f;
    route (p, LfoSlot, Target::Pitch123, Source::Lfo2);
    route (p, FilterSlot, Target::Cutoff2, Source::Env2);
    route (p, KeySlot, Target::Cutoff2, Source::Kybd);
    p[P::point (0, P::PtMixX)] = 0.0f;                  // oscilador 2 sozinho
    p[P::point (0, P::PtMixY)] = 0.5f;
    p[P::Osc2Wave] = 5.0f;
    p[P::Osc1On] = 0.0f;
    switch (s)
    {
        case Synth::Rx1:
            route (p, LfoSlot, Target::Pitch123, Source::Lfo2, Source::ModWhl);
            route (p, FilterSlot, Target::Cutoff2, Source::Env2, Source::Velo);
            route (p, EnvSlot, Target::Cutoff2, Source::Env1, Source::Velo);
            route (p, LevelSlot, Target::Amp, Source::Max, Source::Velo);
            route (p, BoostSlot, Target::Amp, Source::Max);
            p[P::Env1Mode] = (float) (int) Env1Mode::Poly;
            break;
        case Synth::RxM:
            p[P::KeyMode] = (float) (int) KeyMode::Legato;          // o portamento so acontece entre notas ligadas
            p[P::Osc3Wave] = 6.0f;
            p[P::Osc3Coarse] = -12.0f;
            p[P::Flt2Fat] = 1.0f;                       // a ressonancia nao tira os graves
            p[P::Env2Sus] = p[P::Env3Sus] = 0.0f;
            p[P::Env3Rel] = 50.0f;
            break;
        case Synth::RxP:
        case Synth::RxE:
            if (s == Synth::RxE) { p[P::Osc3On] = 0.0f; p[P::Voices] = 8.0f; p[P::Env2Sus] = 1.0f; p[P::Env3Sus] = 1.0f; break; }
            p[P::Osc1On] = 1.0f;                        // as cinco ondas sao camadas do oscilador 1; o 3 faz o ruido
            p[P::Osc1Wave] = 2.0f;
            p[P::Osc2On] = 0.0f;
            p[P::Osc3Wave] = 1.0f;
            p[P::Voices] = 8.0f;
            p[P::ModFxSpeed] = fxSpeedPosition (0.6f);
            p[P::Flt2Fat] = 1.0f;
            p[P::point (0, P::PtMixX)] = p[P::point (0, P::PtMixY)] = 1.0f;
            break;
        case Synth::Rfm2:
            p[P::FltOn] = 0.0f;
            p[P::Osc1On] = 1.0f;                        // portadora: senoide com FM pelo oscilador 2, que nao se ouve
            p[P::Osc1Wave] = kOsc1ContinuousStart;
            p[P::Osc2Wave] = 0.0f;
            p[P::Osc3Wave] = 0.0f;                      // sub: senoide uma oitava abaixo
            p[P::Osc3Digi] = 1.0f;
            p[P::Osc3Coarse] = -12.0f;
            p[P::point (0, P::PtMixX)] = p[P::point (0, P::PtMixY)] = 1.0f;
            route (p, FilterSlot, Target::Osc1Wave, Source::Env2);
            route (p, ModPitchSlot, Target::Pitch2, Source::Env2);
            route (p, WheelFm, Target::Osc1Wave, Source::ModWhl);
            route (p, WheelVibrato, Target::Pitch123, Source::Lfo2, Source::ModWhl);
            route (p, ReachOne, Target::Pitch1, Source::Max);
            route (p, ReachTwo, Target::Pitch2, Source::Max);
            route (p, FixedA, Target::Pitch1, Source::Kybd);
            route (p, FixedB, Target::Pitch1, Source::Kybd);
            break;
        default: return Patch();
    }
    return p;
}
}

// ================================================================================================ tabelas
const std::vector<FamilyControl>& familyControls (Synth s)
{
    static const std::array<std::vector<FamilyControl>, (size_t) kNumSynths> all { std::vector<FamilyControl>(), std::vector<FamilyControl>(), rx1Table(), rxmTable(), rxpTable(), rxeTable(), rfm2Table() };
    return all[(size_t) std::clamp ((int) s, 0, kNumSynths - 1)];
}

const FamilyControl* familyControl (Synth s, const std::string& name)
{
    for (const auto& c : familyControls (s)) if (name == c.name) return &c;
    return nullptr;
}

Patch familyStart (Synth s)
{
    auto p = skeleton (s);
    for (const auto& c : familyControls (s)) c.set (p, c.start);
    return p;
}

int familyLikeness (Synth s)
{
    float sum = 0.0f, all = 0.0f;
    for (const auto& c : familyControls (s)) { sum += c.weight * c.likeness; all += c.weight; }
    return all > 0.0f ? (int) std::lround (100.0f * sum / all) : 0;
}

// Compara as ligacoes, as chaves e as escolhas que nenhum controle do sintetizador muda. Vozes, afinacao, MIDI e macros nao contam: os controles
// funcionam com qualquer valor deles.
bool familyFits (Synth s, const Patch& p)
{
    static const auto fixed = []
    {
        std::array<std::vector<int>, (size_t) kNumSynths> all;
        for (int n = 0; n < kNumSynths; ++n)
        {
            const auto& controls = familyControls ((Synth) n);
            if (controls.empty()) continue;
            const auto base = familyStart ((Synth) n);
            std::array<bool, (size_t) kNumParams> free {};
            free[P::VecSelected] = true;
            for (const auto& c : controls)
                for (float v : { c.min, c.max, 0.5f * (c.min + c.max), std::clamp (1.0f, c.min, c.max), std::clamp (-1.0f, c.min, c.max) })
                {
                    auto q = base;
                    c.set (q, v);
                    for (int i = 0; i < kNumParams; ++i) if (q[i] != base[i]) free[(size_t) i] = true;
                }
            for (int i = 0; i < kNumParams; ++i)
            {
                const auto group = spec (i).group;
                const bool aside = group == Group::Global || group == Group::Midi || group == Group::Macros || group == Group::Advanced;
                if (! free[(size_t) i] && ! aside && (spec (i).kind != ParamKind::Float || group == Group::Router)) all[(size_t) n].push_back (i);
            }
        }
        return all;
    }();
    if (! isFamily (s)) return true;
    const auto base = familyStart (s);
    const auto& list = fixed[(size_t) s];
    return std::all_of (list.begin(), list.end(), [&] (int i) { return std::fabs (p[i] - base[i]) < 0.001f; });
}

float FamilyControl::place (float v) const
{
    v = std::clamp (v, min, max);
    if (reading == Reading::Rate) return v <= 0.0f ? 0.5f * (35.0f + v) / 34.0f : 0.5f + 0.5f * std::cbrt (v / max);       // compassos a esquerda, Hz a direita
    if (skew == 1.0f) return (v - min) / (max - min);
    if (min < 0.0f && reading == Reading::Time) return 0.5f + 0.5f * (v < 0.0f ? -std::pow (v / min, skew) : std::pow (v / max, skew));
    return std::pow ((v - min) / (max - min), skew);
}

float FamilyControl::valueAt (float x) const
{
    x = clamp01 (x);
    float v;
    if (reading == Reading::Rate) v = x < 0.5f ? std::round (-35.0f + 68.0f * x) : std::max (0.05f, max * std::pow (2.0f * x - 1.0f, 3.0f));
    else if (skew == 1.0f) v = min + (max - min) * x;
    else if (min < 0.0f && reading == Reading::Time) v = x < 0.5f ? min * std::pow (1.0f - 2.0f * x, 1.0f / skew) : max * std::pow (2.0f * x - 1.0f, 1.0f / skew);
    else v = min + (max - min) * std::pow (x, 1.0f / skew);
    return isStepped() || reading == Reading::Number || reading == Reading::Pulse ? std::round (v) : v;
}

std::string FamilyControl::text (float v) const
{
    char b[48];
    auto f = [&] (const char* format, double x) { std::snprintf (b, sizeof b, format, x); return std::string (b); };
    if (std::fabs (v) < 1.0e-4f) v = 0.0f;
    switch (reading)
    {
        case Reading::Percent:   return f ("%.0f %%", std::fabs (v) < 0.5f ? 0.0f : v);
        case Reading::Time:      return v == 0.0f && min < 0.0f ? "Full" : (std::fabs (v) >= 1000.0f ? f ("%.2f s", 0.001 * v) : f (std::fabs (v) < 10.0f ? "%.1f ms" : "%.0f ms", v));
        case Reading::Decibels:  return f ("%.1f dB", v);
        case Reading::Cents:     return f ("%.1f ct", v);
        case Reading::Semitones: return f ("%.0f", v);
        case Reading::BendDown:  return v < 0.0f ? "Linked" : f ("%.0f", v);
        case Reading::Rate:      if (v <= 0.0f) return syncValue ((int) std::lround (-v) - 1).name; [[fallthrough]];
        case Reading::Hertz:     return f (v < 1.0f ? "%.3f Hz" : "%.2f Hz", v);
        case Reading::Number:    return f ("%.0f", v);
        case Reading::Fraction:  return f ("%.3f", v);
        case Reading::Signed:    return f ("%+.3f", v);
        case Reading::Pulse:     return v < 0.5f ? "Triangle" : v < 1.5f ? "Sawtooth" : f ("Pulse %.1f %%", 50.0 - 0.5 * (v - 2.0f));
        case Reading::Choice:
        {
            const int n = (int) std::lround (v - min);
            return n >= 0 && (size_t) n < choices.size() ? choices[(size_t) n] : std::string();
        }
    }
    return {};
}

// ================================================================================================ conversao
namespace
{
bool convertFamily (Synth synth, const PstFile& f, const std::string& name, Es2Import& out, std::string& error)
{
    const auto& info = synthInfo (synth);
    out = {};
    if (f.values.size() < 2)                                // a posicao 0 e reservada
    {
        error = std::string (tr ("Este preset do ", "This ")) + info.name + tr (" está vazio: o arquivo não traz nenhum valor.", " preset is empty: the file carries no values.");
        return false;
    }
    out.preset.name = name;
    out.preset.origin = info.key;
    out.preset.comment = std::string (tr ("Convertido de um preset .pst para o ", "Converted from a .pst preset for the ")) + info.name + tr (". Semelhança estimada: ", ". Estimated similarity: ") + std::to_string (familyLikeness (synth)) + "%.";
    auto& p = out.preset.patch;
    p = familyStart (synth);
    std::string rough;
    for (const auto& c : familyControls (synth))
    {
        if (c.position < 0 || (size_t) c.position >= f.values.size()) continue;      // o controle nao existia naquela versao do Logic: fica o valor inicial
        float v = f.values[(size_t) c.position];
        if (! std::isfinite (v)) v = c.start;
        v = std::clamp (v, c.min, c.max);
        c.set (p, v);
        const bool idle = v == 0.0f && c.min <= 0.0f;
        if (c.likeness <= 0.6f && ! idle) rough += (rough.empty() ? "" : ", ") + std::string (c.name);
    }
    if (! rough.empty()) out.notes.push_back (std::string (tr ("Controles que o ES3 só aproxima: ", "Controls ES3 only approximates: ")) + rough + ".");
    return true;
}
}

bool convertPst (const PstFile& f, const std::string& name, Es2Import& out, std::string& error)
{
    const auto synth = synthFromPlugin (f.pluginId);
    if (synth == Synth::Es2) { const bool ok = convertEs2 (f, name, out, error); out.preset.origin = ok ? synthInfo (synth).key : ""; return ok; }
    if (synth != Synth::Count) return convertFamily (synth, f, name, out, error);
    error = tr ("Este preset é de outro instrumento ou efeito do Logic (código ", "This preset belongs to another Logic instrument or effect (code ") + std::to_string (f.pluginId)
          + tr ("). O ES3 abre os do ES2 e os dos cinco sintetizadores que viram RX1, RXM, RXP, RXE e RFM2.", "). ES3 opens those of the ES2 and of the five synthesizers that become RX1, RXM, RXP, RXE and RFM2.");
    return false;
}

} // namespace es3
