#include "Parameters.h"

#include "../dsp/Digiwaves.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace es3
{

// ================================================================= nomes de fontes e alvos
const std::vector<std::string>& targetNames()
{
    static const std::vector<std::string> names {
        "- off -",
        "Pitch 123", "Pitch 1", "Pitch 2", "Pitch 3", "Detune",
        "OscWaves", "Osc1Wave", "Osc2Wave", "Osc3Wave",
        "OscWaveB", "Osc1WaveB", "Osc2WaveB", "Osc3WaveB",
        "SineLev1", "OscLScle", "Osc1Levl", "Osc2Levl", "Osc3Levl",
        "Cutoff 1", "Reso 1", "Cutoff 2", "Reso 2", "LPF FM", "Cut 1+2", "Cut1inv2", "FltBlend",
        "Amp", "Pan", "Lfo1Asym", "Lfo1Curve",
        "LFO1Rate", "Env2Atck", "Env2Dec", "Env2Rel", "Env2Time", "Env3Atck", "Env3Dec", "Env3Rel", "Env3Time", "Glide"
    };
    return names;
}

const std::vector<std::string>& sourceNames()
{
    static const std::vector<std::string> names {
        "- off -",
        "LFO1", "LFO2", "ENV1", "ENV2", "ENV3", "Pad-X", "Pad-Y", "Max", "Kybd", "Velo", "Bender", "ModWhl", "Touch", "Whl+To",
        "Ctrl A", "Ctrl B", "Ctrl C", "Ctrl D", "Ctrl E", "Ctrl F", "RndN01", "RndN02", "SideCh"
    };
    return names;
}

bool isSourceBipolar (Source s)
{
    switch (s)
    {
        case Source::Lfo1: case Source::Lfo2: case Source::PadX: case Source::PadY: case Source::Kybd:
        case Source::Bender: case Source::RndN01: case Source::RndN02: return true;
        default: return false;
    }
}

bool isPitchTarget (Target t)  { return t >= Target::Pitch123 && t <= Target::Detune; }
bool isScaledTarget (Target t) { return t >= Target::Lfo1Rate && t <= Target::Glide; }

// ================================================================= construcao da tabela
namespace
{
std::vector<ParamSpec> buildTable()
{
    std::vector<ParamSpec> t ((size_t) kNumParams);

    auto flt = [&] (int i, std::string id, std::string name, Group g, float mn, float mx, float df, Unit u, bool smooth = false, float skew = 1.0f)
    { t[(size_t) i] = { std::move (id), std::move (name), g, ParamKind::Float, mn, mx, df, skew, u, smooth, {} }; };
    auto integer = [&] (int i, std::string id, std::string name, Group g, int mn, int mx, int df, Unit u)
    { t[(size_t) i] = { std::move (id), std::move (name), g, ParamKind::Int, (float) mn, (float) mx, (float) df, 1.0f, u, false, {} }; };
    auto choice = [&] (int i, std::string id, std::string name, Group g, std::vector<std::string> c, int df)
    { const float mx = (float) c.size() - 1.0f; t[(size_t) i] = { std::move (id), std::move (name), g, ParamKind::Choice, 0.0f, mx, (float) df, 1.0f, Unit::None, false, std::move (c) }; };
    auto toggle = [&] (int i, std::string id, std::string name, Group g, bool df)
    { t[(size_t) i] = { std::move (id), std::move (name), g, ParamKind::Toggle, 0.0f, 1.0f, df ? 1.0f : 0.0f, 1.0f, Unit::None, false, {} }; };
    auto time = [&] (int i, std::string id, std::string name, Group g, float dfMs)
    { flt (i, std::move (id), std::move (name), g, 0.0f, kMaxTimeMs, dfMs, Unit::Milliseconds, false, 0.25f); };

    using namespace P;

    // As curvas dos botoes (posicao ao quadrado, ao cubo, a quarta potencia) sao as do ES2: os valores gravados
    // em presets reais caem exatamente nessas grades. Veja docs/PRESETS.md.

    // ---- global
    flt     (Tune,      "tune",       "Tune",       Group::Global, -50.0f, 50.0f, 0.0f, Unit::Cents);
    flt     (Analog,    "analog",     "Analog",     Group::Global, 0.0f, 1.0f, 0.0f, Unit::Thousandths, false, 0.5f);
    choice  (Cbd,       "cbd",        "CBD",        Group::Global, { "Off", "25%", "50%", "75%", "100%" }, 0);
    flt     (P::Glide,  "glide",      "Glide",      Group::Global, 0.0f, 5000.0f, 0.0f, Unit::GlideTime, false, 1.0f / 3.0f);
    integer (BendUp,    "bend_up",    "Bend Range Up",   Group::Global, 0, 36, 2, Unit::Semitones);
    integer (BendDown,  "bend_down",  "Bend Range Down", Group::Global, -1, 36, -1, Unit::BendDown);
    choice  (P::KeyMode,"key_mode",   "Keyboard Mode", Group::Global, { "Poly", "Mono", "Legato" }, 0);
    integer (Voices,    "voices",     "Voices",     Group::Global, 1, kMaxVoices, 8, Unit::Voices);
    toggle  (Unison,    "unison",     "Unison",     Group::Global, false);
    choice  (P::OscStart,"osc_start", "Osc Start",  Group::Global, { "free", "soft", "hard" }, 0);
    toggle  (FltReset,  "flt_reset",  "Flt Reset",  Group::Global, false);
    flt     (Volume,    "volume",     "Volume",     Group::Amp, -60.0f, 6.0f, 0.0f, Unit::Decibels, true, 1.913f);      // 0 dB cai em +90 graus, como no manual

    // ---- osciladores
    for (int o = 0; o < kNumOscs; ++o)
    {
        const auto n = std::to_string (o + 1);
        toggle  (osc (o, OOn),     "osc" + n + "_on",     "Osc " + n + " On",       Group::Oscillators, true);
        integer (osc (o, OCoarse), "osc" + n + "_coarse", "Osc " + n + " Semitone", Group::Oscillators, -36, 36, 0, Unit::Semitones);
        flt     (osc (o, OFine),   "osc" + n + "_fine",   "Osc " + n + " Cent",     Group::Oscillators, -50.0f, 50.0f, 0.0f, Unit::Cents);
        flt     (osc (o, OWave),   "osc" + n + "_wave",   "Osc " + n + " Wave",     Group::Oscillators, 0.0f, kWaveMax,
                 o == 0 ? 2.0f : 5.0f, o == 0 ? Unit::Osc1Wave : (o == 1 ? Unit::Osc2Wave : Unit::Osc3Wave));
        integer (osc (o, ODigi),   "osc" + n + "_digiwave", "Osc " + n + " Digiwave", Group::Oscillators, 1, kNumDigiwaves, 1, Unit::Digiwave);
    }

    // ---- filtros
    toggle (FltOn,     "flt_on",     "Filter On",      Group::Filter, true);
    choice (FltSeries, "flt_config", "Filter Config",  Group::Filter, { "parallel", "series" }, 1);
    flt    (P::FltBlend, "flt_blend", "Filter Blend",  Group::Filter, -1.0f, 1.0f, 0.0f, Unit::Blend, true);
    flt    (FltDrive,  "flt_drive",  "Filter Drive",   Group::Filter, 0.0f, 1.0f, 0.0f, Unit::Hundredths, true);
    choice (Flt1Mode,  "flt1_mode",  "Filter 1 Mode",  Group::Filter, { "Lo", "Hi", "Peak", "BR", "BP" }, 0);
    flt    (Flt1Cut,   "flt1_cutoff","Filter 1 Cutoff",Group::Filter, 0.0f, 1.0f, 1.0f, Unit::CutNorm, true);
    flt    (Flt1Res,   "flt1_res",   "Filter 1 Resonance", Group::Filter, 0.0f, 1.0f, 0.0f, Unit::Hundredths, true);
    choice (Flt2Slope, "flt2_slope", "Filter 2 Slope", Group::Filter, { "12dB", "18dB", "24dB" }, 2);
    toggle (Flt2Fat,   "flt2_fat",   "Filter 2 Fat",   Group::Filter, true);
    flt    (Flt2Cut,   "flt2_cutoff","Filter 2 Cutoff",Group::Filter, 0.0f, 1.0f, 1.0f, Unit::CutNorm, true);
    flt    (Flt2Res,   "flt2_res",   "Filter 2 Resonance", Group::Filter, 0.0f, 1.0f, 0.0f, Unit::Hundredths, true);
    flt    (Flt2Fm,    "flt2_fm",    "Filter 2 FM",    Group::Filter, 0.0f, 1.0f, 0.0f, Unit::Hundredths, true);
    flt    (SineLevel, "sine_level", "Sine Level",     Group::Amp, 0.0f, 1.0f, 0.0f, Unit::Thousandths, true, 0.5f);

    // ---- LFOs
    const std::vector<std::string> lfoWaves { "Triangle", "Saw Down", "Saw Up", "Square +", "Square +/-", "Random", "Random Smooth" };
    flt    (Lfo1Eg,    "lfo1_eg",    "LFO 1 EG",    Group::Lfo, -1.0f, 1.0f, 0.0f, Unit::LfoEg);
    flt    (P::Lfo1Rate, "lfo1_rate", "LFO 1 Rate", Group::Lfo, 0.0f, 1.0f, lfoRatePosition (5.0f), Unit::LfoRate);
    choice (Lfo1Wave,  "lfo1_wave",  "LFO 1 Wave",  Group::Lfo, lfoWaves, 0);
    flt    (Lfo2Rate,  "lfo2_rate",  "LFO 2 Rate",  Group::Lfo, -1.0f, 1.0f, lfoRatePosition (1.0f), Unit::Lfo2Rate);
    choice (Lfo2Wave,  "lfo2_wave",  "LFO 2 Wave",  Group::Lfo, lfoWaves, 0);

    // ---- envelopes
    time   (Env1AtkMin,  "env1_attack_max_vel", "Env 1 Attack (max vel)", Group::Envelope, 0.0f);
    time   (Env1AtkMax,  "env1_attack_min_vel", "Env 1 Attack (min vel)", Group::Envelope, 0.0f);
    time   (Env1Dec,     "env1_decay",   "Env 1 Decay/Release", Group::Envelope, 170.0f);
    choice (Env1Release, "env1_type",    "Env 1 Type",          Group::Envelope, { "Decay", "Release" }, 0);
    choice (P::Env1Mode, "env1_trigger", "Env 1 Trigger",       Group::Envelope, { "Poly", "Mono", "Retrig" }, 0);
    for (int e : { 2, 3 })
    {
        const auto n = std::to_string (e);
        time (env23 (e, EAtkMin), "env" + n + "_attack_max_vel", "Env " + n + " Attack (max vel)", Group::Envelope, 0.0f);
        time (env23 (e, EAtkMax), "env" + n + "_attack_min_vel", "Env " + n + " Attack (min vel)", Group::Envelope, 0.0f);
        time (env23 (e, EDec),    "env" + n + "_decay",   "Env " + n + " Decay",   Group::Envelope, e == 2 ? 330.0f : 450.0f);
        flt  (env23 (e, ESus),    "env" + n + "_sustain", "Env " + n + " Sustain", Group::Envelope, 0.0f, 1.0f, e == 2 ? 0.0f : 1.0f, Unit::Percent, true, 0.5f);
        flt  (env23 (e, ESusTime),"env" + n + "_sustain_time", "Env " + n + " Sustain Time", Group::Envelope, -1.0f, 1.0f, 0.0f, Unit::SustainTime);
        time (env23 (e, ERel),    "env" + n + "_release", "Env " + n + " Release", Group::Envelope, e == 2 ? 110.0f : 14.0f);
        flt  (env23 (e, EVel),    "env" + n + "_velocity","Env " + n + " Velocity",Group::Envelope, 0.0f, 1.0f, e == 2 ? 0.0f : 0.5f, Unit::Percent);
    }

    // ---- efeitos
    flt    (DistAmount, "fx_distortion", "Distortion",      Group::Effects, 0.0f, 1.0f, 0.0f, Unit::Distortion, true);
    choice (DistHard,   "fx_dist_type",  "Distortion Type", Group::Effects, { "Soft", "Hard" }, 0);
    flt    (DistTone,   "fx_tone",       "Distortion Tone", Group::Effects, 0.0f, 1.0f, 1.0f, Unit::Tone, true);
    choice (ModFxType,  "fx_mod_type",   "Modulation Effect", Group::Effects, { "Chorus", "Flanger", "Phaser" }, 0);
    flt    (ModFxIntensity, "fx_mod_intensity", "Modulation Intensity", Group::Effects, 0.0f, 1.0f, 0.0f, Unit::Percent, true);
    flt    (ModFxSpeed, "fx_mod_speed",  "Modulation Speed", Group::Effects, 0.0f, 1.0f, fxSpeedPosition (0.69f), Unit::FxSpeed, true);

    // ---- controladores MIDI (padroes iguais aos do painel de referencia)
    const int ctrlDefaults[] = { 4, 2, 16, 17, 18, 19 };
    for (int c = 0; c < kNumCtrlSlots; ++c)
    {
        const std::string letter (1, (char) ('A' + c));
        const std::string lower (1, (char) ('a' + c));
        integer (CtrlA + c, "ctrl_" + lower, "Ctrl " + letter + " Assign", Group::Midi, 0, 127, ctrlDefaults[c], Unit::CtrlNumber);
    }

    // ---- vector
    choice  (VecMode,       "vec_mode",        "Vector Mode",        Group::Vector, { "Off", "Mix", "XY", "Mix+XY" }, 0);
    toggle  (VecSolo,       "vec_solo_point",  "Vector Solo Point",  Group::Vector, false);
    integer (VecSelected,   "vec_point",       "Vector Selected Point", Group::Vector, 1, kMaxVectorPoints, 1, Unit::None);
    integer (VecCount,      "vec_count",       "Vector Point Count", Group::Vector, 3, kMaxVectorPoints, 3, Unit::None);
    integer (VecSustain,    "vec_sustain",     "Vector Sustain Point", Group::Vector, 1, kMaxVectorPoints, 2, Unit::None);
    integer (VecLoop,       "vec_loop_point",  "Vector Loop Point",  Group::Vector, 1, kMaxVectorPoints, 1, Unit::None);
    choice  (VecEnvMode,    "vec_env_mode",    "Vector Env Mode",    Group::Vector, { "Normal", "Finish" }, 0);
    {
        std::vector<std::string> curves { "hold+step" };
        for (int i = 9; i >= 1; --i) curves.push_back ("concv" + std::to_string (i));
        curves.push_back ("linear");
        for (int i = 1; i <= 9; ++i) curves.push_back ("convx" + std::to_string (i));
        curves.push_back ("step+hold");
        choice (VecCurve, "vec_curve", "Vector Curve", Group::Vector, curves, 10);
    }
    choice  (VecLoopMode,   "vec_loop_mode",   "Vector Loop Mode",   Group::Vector, { "Off", "Forward", "Backward", "Alternate" }, 0);
    flt     (VecLoopRate,   "vec_loop_rate",   "Vector Loop Rate",   Group::Vector, -1.0f, 1.0f, 0.0f, Unit::LoopRate);
    integer (VecLoopCount,  "vec_loop_count",  "Vector Loop Count",  Group::Vector, 1, 11, 11, Unit::LoopCount);
    time    (VecLoopSmooth, "vec_loop_smooth", "Vector Loop Smooth", Group::Vector, 0.0f);
    flt     (VecTimeScale,  "vec_time_scale",  "Vector Time Scaling",Group::Vector, -1.0f, 1.0f, 0.0f, Unit::TimeScale);
    choice  (VecXTarget,    "vec_x_target",    "Vector X Target",    Group::Vector, targetNames(), 0);
    flt     (VecXInt,       "vec_x_int",       "Vector X Intensity", Group::Vector, -1.0f, 1.0f, 0.0f, Unit::Intensity);
    choice  (VecYTarget,    "vec_y_target",    "Vector Y Target",    Group::Vector, targetNames(), 0);
    flt     (VecYInt,       "vec_y_int",       "Vector Y Intensity", Group::Vector, -1.0f, 1.0f, 0.0f, Unit::Intensity);

    // ---- avancado (nao aparece no painel principal)
    integer (Transpose, "transpose", "Transpose", Group::Advanced, -24, 24, 0, Unit::Semitones);
    flt     (Aliasing,  "aliasing",  "Aliasing",  Group::Advanced, 0.0f, 1.0f, 0.4f, Unit::Percent);

    // ---- router
    // Quatro ligacoes usuais ja vem montadas, como no comportamento descrito pelo manual para vibrato,
    // envelope de filtro e envelope de pitch; as intensidades neutras nao alteram o som inicial.
    struct Slot { Target t; Source s; Source via; float lo, hi; };
    const Slot defaults[kNumRouters] = {
        { Target::Pitch123, Source::Lfo1, Source::ModWhl, 0.0f, 0.14f },
        { Target::Cut12,    Source::Env2, Source::Velo,   0.0f, 0.0f },
        { Target::Cut12,    Source::Kybd, Source::Off,    0.0f, 0.0f },
        { Target::Pitch2,   Source::Env1, Source::Off,    0.0f, 0.0f },
        {}, {}, {}, {}, {}, {}
    };
    for (int r = 0; r < kNumRouters; ++r)
    {
        const auto n = std::to_string (r + 1), id = "mod" + n + "_", nm = "Router " + n + " ";
        const auto& d = defaults[r];
        choice (router (r, RTarget), id + "target", nm + "Target", Group::Router, targetNames(), (int) d.t);
        choice (router (r, RSource), id + "source", nm + "Source", Group::Router, sourceNames(), (int) d.s);
        choice (router (r, RVia),    id + "via",    nm + "Via",    Group::Router, sourceNames(), (int) d.via);
        toggle (router (r, RInv),    id + "via_inv",nm + "Via Inv",Group::Router, false);
        toggle (router (r, RBypass), id + "bypass", nm + "Bypass", Group::Router, false);
        flt    (router (r, RInt),    id + "int",    nm + "Intensity",     Group::Router, -1.0f, 1.0f, d.lo, Unit::Intensity, true);
        flt    (router (r, RViaInt), id + "via_int",nm + "Via Intensity", Group::Router, -1.0f, 1.0f, d.hi, Unit::Intensity, true);
    }

    // ---- pontos do vector envelope
    for (int p = 0; p < kMaxVectorPoints; ++p)
    {
        const auto n = std::to_string (p + 1), id = "vp" + n + "_", nm = "Point " + n + " ";
        time (point (p, PtTime), id + "time", nm + "Time", Group::VectorPoints, p == 0 ? 0.0f : 200.0f);
        flt  (point (p, PtMixX), id + "mix_x", nm + "Mix X", Group::VectorPoints, 0.0f, 1.0f, 2.0f / 3.0f, Unit::Coordinate, true);      // centro: um terco de cada
        flt  (point (p, PtMixY), id + "mix_y", nm + "Mix Y", Group::VectorPoints, 0.0f, 1.0f, 0.5f, Unit::Coordinate, true);
        flt  (point (p, PtPadX), id + "pad_x", nm + "Pad X", Group::VectorPoints, -1.0f, 1.0f, 0.0f, Unit::Bipolar, true);
        flt  (point (p, PtPadY), id + "pad_y", nm + "Pad Y", Group::VectorPoints, -1.0f, 1.0f, 0.0f, Unit::Bipolar, true);
    }

    // ---- macros
    const char* const macros[][2] = { { "detune", "Detune" }, { "wave", "Wave" }, { "cutoff", "Cutoff" }, { "reso", "Reso" }, { "mod", "Mod" },
                                      { "attack", "Attack" }, { "decay", "Decay" }, { "sustain", "Sustain" }, { "release", "Release" } };
    for (int m = 0; m < (int) std::size (macros); ++m)
        flt (MacroDetune + m, std::string ("macro_") + macros[m][0], std::string ("Macro ") + macros[m][1], Group::Macros, -1.0f, 1.0f, 0.0f, Unit::Macro, true);

    // ---- 1.5.4
    choice (RetiredCharacter, "sound_character", "Sound Character", Group::Advanced, { "Classic", "ES3 1.5.3" }, 0);
    t[RetiredCharacter].retired = true;
    flt    (VelVolume, "vel_volume", "Velocity to Volume", Group::Advanced, 0.0f, 1.0f, 0.0f, Unit::Percent);
    flt    (VelPan,    "vel_pan",    "Velocity to Pan",    Group::Advanced, -1.0f, 1.0f, 0.0f, Unit::Macro);
    const char* const layers[][2] = { { "triangle", "Triangle" }, { "saw", "Sawtooth" }, { "square", "Square" }, { "sub1", "Square -1 Oct" }, { "sub2", "Square -2 Oct" } };
    for (int l = 0; l < kNumLayers; ++l)
        flt (LayerTriangle + l, std::string ("osc1_layer_") + layers[l][0], std::string ("Osc 1 Layer ") + layers[l][1], Group::Oscillators, 0.0f, 1.0f, 0.0f, Unit::Percent, true);

    // ---- 1.5.6
    for (int f : { 0, 1 })
        choice (Flt1Band + f, "flt" + std::to_string (f + 1) + "_band", "Filter " + std::to_string (f + 1) + " Resonance Band", Group::Filter, { "Auto", "Wide Peak", "Narrow Peak", "High Shelf" }, 0);

    return t;
}
} // namespace

const std::vector<ParamSpec>& paramTable()
{
    static const std::vector<ParamSpec> table = buildTable();
    return table;
}

const ParamSpec& spec (int index) { return paramTable()[(size_t) index]; }

int findParam (const std::string& id)
{
    static const auto map = []
    {
        std::unordered_map<std::string, int> m;
        const auto& t = paramTable();
        for (size_t i = 0; i < t.size(); ++i) m[t[i].id] = (int) i;
        return m;
    }();
    const auto it = map.find (id);
    return it == map.end() ? -1 : it->second;
}

float constrain (const ParamSpec& s, float v)
{
    if (! std::isfinite (v) || s.retired) return s.def;
    if (s.kind != ParamKind::Float) v = std::round (v);
    return std::clamp (v, s.min, s.max);
}

float toNormalised (const ParamSpec& s, float value)
{
    const float p = std::clamp ((value - s.min) / (s.max - s.min), 0.0f, 1.0f);
    return s.skew == 1.0f ? p : std::pow (p, s.skew);
}

float fromNormalised (const ParamSpec& s, float n)
{
    n = std::clamp (n, 0.0f, 1.0f);
    if (s.skew != 1.0f) n = std::pow (n, 1.0f / s.skew);
    return constrain (s, s.min + n * (s.max - s.min));
}

Patch::Patch()
{
    const auto& t = paramTable();
    for (size_t i = 0; i < t.size(); ++i) v[i] = t[i].def;
}

void Patch::useOldVolume() { (*this)[P::Volume] = -3.0f; }

void Patch::convertOldCut (bool first, bool second)
{
    if (first)  (*this)[P::Flt1Cut] = knobFromCut ((*this)[P::Flt1Cut]);
    if (second) (*this)[P::Flt2Cut] = knobFromCut ((*this)[P::Flt2Cut]);
}

void Patch::useOldAliasing() { (*this)[P::Aliasing] = 0.5f; }

void Patch::useOldMix()
{
    for (int i = 0; i < kMaxVectorPoints; ++i) (*this)[P::point (i, P::PtMixX)] = (*this)[P::point (i, P::PtMixY)] = 1.0f;
}

// ================================================================= conversoes
float timeFromPosition (float p) { p = std::clamp (p, 0.0f, 1.0f); return kMaxTimeMs * p * p * p * p; }
float positionFromTime (float ms) { return std::pow (std::clamp (ms / kMaxTimeMs, 0.0f, 1.0f), 0.25f); }

// Escala medida no painel de referencia: 0,500 Hz a 42,7% do curso, coerente com 0,01..100 Hz logaritmico (42,5%).
float lfoRateHz (float pos)
{
    if (pos <= 0.001f) return 0.0f;
    return 0.01f * std::pow (10.0f, 4.0f * std::min (pos, 1.0f));
}
float lfoRatePosition (float hz)
{
    if (hz <= 0.0f) return 0.0f;
    return std::clamp (std::log10 (hz / 0.01f) / 4.0f, 0.002f, 1.0f);
}

const SyncValue& syncValue (int index)
{
    // Do mais rapido (junto ao centro do slider) ao mais lento (32 compassos, na ponta); em cada figura, tercina,
    // normal e pontuada, como nas listas de outros instrumentos do Logic. Conferidos: 1/2 e 8 bars pela posicao dos
    // controles na imagem de referencia, 2 bars por um preset de tutorial do ES2. Os compassos inteiros acima de 2 sao
    // inferidos (35 posicoes ao todo, 4 bars na 25a).
    static const SyncValue list[kNumSyncValues] = {
        { "1/64T", 1.0 / 24 }, { "1/64", 1.0 / 16 }, { "1/64.", 3.0 / 32 },
        { "1/32T", 1.0 / 12 }, { "1/32", 1.0 / 8 },  { "1/32.", 3.0 / 16 },
        { "1/16T", 1.0 / 6 },  { "1/16", 1.0 / 4 },  { "1/16.", 3.0 / 8 },
        { "1/8T", 1.0 / 3 },   { "1/8", 1.0 / 2 },   { "1/8.", 3.0 / 4 },
        { "1/4T", 2.0 / 3 },   { "1/4", 1.0 },       { "1/4.", 1.5 },
        { "1/2T", 4.0 / 3 },   { "1/2", 2.0 },       { "1/2.", 3.0 },
        { "1 bar T", 8.0 / 3 },   { "1 bar", 4.0 },  { "1 bar .", 6.0 },
        { "2 bars T", 16.0 / 3 }, { "2 bars", 8.0 },
        { "3 bars", 12.0 },  { "4 bars", 16.0 },  { "5 bars", 20.0 },  { "6 bars", 24.0 },
        { "8 bars", 32.0 },  { "10 bars", 40.0 }, { "12 bars", 48.0 },
        { "16 bars", 64.0 }, { "20 bars", 80.0 }, { "24 bars", 96.0 }, { "28 bars", 112.0 }, { "32 bars", 128.0 }
    };
    return list[std::clamp (index, 0, kNumSyncValues - 1)];
}
int syncIndexFromPosition (float m) { return std::clamp ((int) std::lround (m * kNumSyncValues) - 1, 0, kNumSyncValues - 1); }
float positionFromSyncIndex (int i) { return (float) (std::clamp (i, 0, kNumSyncValues - 1) + 1) / (float) kNumSyncValues; }

float toneHz (float p)            { return 2000.0f * std::pow (10.0f, std::clamp (p, 0.0f, 1.0f)); }
float tonePosition (float hz)     { return std::clamp (std::log10 (std::max (hz, 1.0f) / 2000.0f), 0.0f, 1.0f); }
float fxSpeedHz (float p)         { return 0.1f * std::pow (100.0f, std::clamp (p, 0.0f, 1.0f)); }
float fxSpeedPosition (float hz)  { return std::clamp (std::log10 (std::max (hz, 1.0e-3f) / 0.1f) * 0.5f, 0.0f, 1.0f); }

// Manual do ES2: 0-8 em passos de 1,25 c; 8-20 de 3,33 c; 20-28 de 6,25 c; 28-36 de 12,5 c; 36-76 de 25 c; 76-100 de 100 c.
float pitchModCents (float intensity)
{
    const float x = std::min (std::fabs (intensity), 1.0f) * 100.0f;
    float c;
    if      (x <= 8.0f)  c = x * 1.25f;
    else if (x <= 20.0f) c = 10.0f + (x - 8.0f) * (40.0f / 12.0f);
    else if (x <= 28.0f) c = 50.0f + (x - 20.0f) * 6.25f;
    else if (x <= 36.0f) c = 100.0f + (x - 28.0f) * 12.5f;
    else if (x <= 76.0f) c = 200.0f + (x - 36.0f) * 25.0f;
    else                 c = 1200.0f + (x - 76.0f) * 100.0f;
    return intensity < 0.0f ? -c : c;
}

// Manual do ES2: 0 = sem mudanca, +1 = multiplica por 10, -1 = multiplica por 0,04.
float scaledTargetFactor (float m)
{
    if (m == 0.0f) return 1.0f;          // o caso comum: nada modula este destino
    m = std::clamp (m, -1.0f, 1.0f);
    return m >= 0.0f ? std::pow (10.0f, m) : std::pow (0.04f, -m);
}

double cutoffHz (float c) { return 20.0 * std::exp2 (10.0 * (double) c); }

// No ES2 do Logic Platinum, o botao em 0,400 corta onde o ES3 cortava em 0,608: o comeco do curso anda depressa e o fim,
// devagar. Uma potencia passa por esse ponto e pelos dois extremos.
static constexpr float kCutCurve = 0.543f;
float cutFromKnob (float knob)    { return knob <= 0.0f ? 0.0f : std::pow (std::min (knob, 1.0f), kCutCurve); }
float knobFromCut (float cut)     { return cut <= 0.0f ? 0.0f : std::pow (std::min (cut, 1.0f), 1.0f / kCutCurve); }

const char* ccName (int cc)
{
    switch (cc)
    {
        case 0: return "Bank";     case 1: return "ModWhl";  case 2: return "Breath";  case 4: return "Foot";
        case 5: return "PortTime"; case 6: return "Data";    case 7: return "Volume";  case 8: return "Balance";
        case 10: return "Pan";     case 11: return "Express"; case 12: return "FX1";   case 13: return "FX2";
        case 16: return "GP1";     case 17: return "GP2";    case 18: return "GP3";    case 19: return "GP4";
        case 32: return "BankLSB"; case 64: return "Sustain"; case 65: return "Portam"; case 66: return "Sostn";
        case 67: return "SoftPed"; case 68: return "Legato"; case 69: return "Hold2";  case 70: return "Variat";
        case 71: return "Timbre";  case 72: return "Release"; case 73: return "Attack"; case 74: return "Bright";
        case 80: return "GP5";     case 81: return "GP6";    case 82: return "GP7";    case 83: return "GP8";
        case 84: return "PortaCt"; case 91: return "Reverb"; case 92: return "Tremolo"; case 93: return "Chorus";
        case 94: return "Celeste"; case 95: return "Phaser";
        default: return "";
    }
}

// ================================================================= texto
namespace
{
std::string fmt (const char* f, double x)
{
    char b[64];
    std::snprintf (b, sizeof b, f, x);
    std::string s (b);
    if (x < 0.0 && s.find_first_of ("123456789") == std::string::npos) s.erase (s.find ('-'), 1);          // "-0.00" e zero
    return s;
}

std::string msText (float ms)
{
    const float size = std::fabs (ms);
    if (size < 0.005f) return "0.0 ms";
    return fmt (size < 0.095f ? "%.2f ms" : (size < 9.95f ? "%.1f ms" : "%.0f ms"), ms);
}

std::string hzText (float hz)
{
    if (hz < 9.9995f) return fmt ("%.3f Hz", hz);
    return fmt ("%.2f Hz", hz);
}

std::string lower (std::string s)
{
    std::transform (s.begin(), s.end(), s.begin(), [] (unsigned char c) { return (char) std::tolower (c); });
    return s;
}

std::string trim (const std::string& s)
{
    const auto a = s.find_first_not_of (" \t"), b = s.find_last_not_of (" \t");
    return a == std::string::npos ? std::string() : s.substr (a, b - a + 1);
}

bool contains (const std::string& s, const char* w) { return s.find (w) != std::string::npos; }

// numero em qualquer posicao do texto, aceitando virgula decimal; independente do "locale" do sistema
bool parseNumber (const std::string& text, float& out)
{
    size_t i = 0;
    while (i < text.size() && ! (std::isdigit ((unsigned char) text[i])
           || ((text[i] == '-' || text[i] == '+' || text[i] == '.' || text[i] == ',') && i + 1 < text.size()
               && (std::isdigit ((unsigned char) text[i + 1]) || text[i + 1] == '.' || text[i + 1] == ',')))) ++i;
    if (i >= text.size()) return false;
    double sign = 1.0, value = 0.0, scale = 0.0;
    if (text[i] == '-') { sign = -1.0; ++i; } else if (text[i] == '+') ++i;
    bool any = false;
    for (; i < text.size(); ++i)
    {
        const char c = text[i];
        if (std::isdigit ((unsigned char) c)) { any = true; if (scale == 0.0) value = value * 10.0 + (c - '0'); else { value += (c - '0') * scale; scale *= 0.1; } }
        else if ((c == '.' || c == ',') && scale == 0.0) scale = 0.1;
        else break;
    }
    if (! any) return false;
    out = (float) (sign * value);
    return true;
}

std::string wave1Text (float v)
{
    static const char* n[] = { "Digiwave", "Triangle", "Sawtooth", "Square", "Pulse" };
    if (v < kOsc1ContinuousStart - 0.5f) return n[(int) (v + 0.5f)];
    const float fm = std::clamp ((v - kOsc1ContinuousStart) / (kWaveMax - kOsc1ContinuousStart), 0.0f, 1.0f);
    return fm < 0.005f ? std::string ("Sine") : fmt ("FM %.0f%%", fm * 100.0);
}

std::string wave23Text (float v, bool isOsc3)
{
    const char* n[] = { "Digiwave", isOsc3 ? "Noise" : "Ring", "Saw Sync", "Square Sync", "Triangle", "Sawtooth" };
    if (v < kOsc23ContinuousStart - 0.5f) return n[(int) (v + 0.5f)];
    const float pw = std::clamp ((v - kOsc23ContinuousStart) / (kWaveMax - kOsc23ContinuousStart), 0.0f, 1.0f);
    return pw < 0.005f ? std::string ("Square") : fmt ("Pulse %.0f%%", 50.0 - pw * 49.0);
}
} // namespace

std::string valueToText (int index, float v)
{
    const auto& s = spec (index);
    if (s.kind == ParamKind::Choice) return s.choices[(size_t) std::clamp ((int) std::lround (v), 0, (int) s.choices.size() - 1)];
    if (s.kind == ParamKind::Toggle) return v >= 0.5f ? "On" : "Off";

    switch (s.unit)
    {
        case Unit::Percent:      return fmt (v > 0.0f && v < 0.0995f && s.skew != 1.0f ? "%.1f%%" : "%.0f%%", v * 100.0);
        case Unit::Distortion:   return v <= 0.0f ? std::string ("off") : fmt ("%.1f dB", v * kDistortionDb);
        case Unit::Tone:         return fmt ("%.0f Hz", std::round (toneHz (v) / 10.0f) * 10.0f);
        case Unit::FxSpeed:      return fmt ("%.2f Hz", fxSpeedHz (v));
        case Unit::Bipolar:
        case Unit::Blend:        return fmt ("%.2f", std::fabs (v) < 0.005f ? 0.0 : v);
        case Unit::Macro:        { const double percent = std::round (v * 100.0); return percent == 0.0 ? std::string ("0%") : fmt ("%+.0f%%", percent); }
        case Unit::Hundredths:   return fmt ("%.2f", v);
        case Unit::GlideTime:    return fmt (v < 99.0f ? "%.1f ms" : "%.0f ms", v);
        case Unit::Thousandths:
        case Unit::Coordinate:   return fmt ("%.3f", v);
        case Unit::Cents:        return fmt ("%.0f c", v);
        case Unit::Semitones:    return fmt ("%.0f s", v);
        case Unit::Milliseconds: return msText (v);
        case Unit::Decibels:     return v <= s.min + 0.01f ? std::string ("-inf dB") : fmt ("%.1f dB", v);
        case Unit::CutNorm:      return fmt ("%.3f", v);
        case Unit::LfoRate:      { const float hz = lfoRateHz (v); return hz <= 0.0f ? std::string ("DC") : hzText (hz); }
        case Unit::Lfo2Rate:
            if (std::fabs (v) <= 0.001f) return "DC";
            return v > 0.0f ? hzText (lfoRateHz (v)) : std::string (syncValue (syncIndexFromPosition (-v)).name);
        case Unit::LfoEg:
            if (std::fabs (v) < 0.01f) return "OFF";
            return msText (v > 0 ? timeFromPosition (v) : -timeFromPosition (-v));
        case Unit::SustainTime:
            if (std::fabs (v) < 0.01f) return "INF";
            return (v > 0 ? "rise " : "fall ") + msText (timeFromPosition (1.0f - std::fabs (v)));
        case Unit::Osc1Wave:     return wave1Text (v);
        case Unit::Osc2Wave:     return wave23Text (v, false);
        case Unit::Osc3Wave:     return wave23Text (v, true);
        case Unit::BendDown:     return v < 0.0f ? std::string ("link") : fmt ("%.0f s", v);
        case Unit::Intensity:    return fmt ("%.3f", v);
        case Unit::LoopRate:
            if (std::fabs (v) <= 0.02f) return "as set";
            return v > 0.0f ? hzText (lfoRateHz (v)) : std::string (syncValue (syncIndexFromPosition (-v)).name);
        case Unit::LoopCount:    return v > 10.5f ? std::string ("infinite") : fmt ("%.0f", v);
        case Unit::TimeScale:    return fmt ("%.0f%%", 100.0 * std::pow (10.0, (double) v));
        case Unit::CtrlNumber:   { const int cc = (int) std::lround (v); const std::string n = ccName (cc); return std::to_string (cc) + (n.empty() ? "" : " " + n); }
        case Unit::Digiwave:     return digiwaveNames()[(size_t) std::clamp ((int) std::lround (v), 1, kNumDigiwaves) - 1];
        case Unit::Voices:
        case Unit::None:         break;
    }
    return s.kind == ParamKind::Int ? fmt ("%.0f", v) : fmt ("%.3f", v);
}

bool textToValue (int index, const std::string& input, float& result)
{
    const auto& s = spec (index);
    const auto text = lower (trim (input));
    if (text.empty()) return false;
    auto done = [&] (float v) { result = constrain (s, v); return true; };

    if (s.kind == ParamKind::Choice)
    {
        for (size_t i = 0; i < s.choices.size(); ++i)
            if (lower (s.choices[i]) == text) return done ((float) i);
        float n; return parseNumber (text, n) ? done (n) : false;
    }
    if (s.kind == ParamKind::Toggle)
    {
        if (text == "on" || text == "true" || text == "sim" || text == "1")   return done (1.0f);
        if (text == "off" || text == "false" || text == "nao" || text == "0") return done (0.0f);
        return false;
    }

    float n = 0.0f;
    const bool hasNumber = parseNumber (text, n);
    const bool seconds = hasNumber && ! contains (text, "ms") && ! text.empty() && text.back() == 's';
    const float ms = seconds ? n * 1000.0f : n;

    auto syncFromText = [&] (float& pos)
    {
        for (int i = 0; i < kNumSyncValues; ++i)
            if (lower (syncValue (i).name) == text) { pos = -positionFromSyncIndex (i); return true; }
        return false;
    };

    switch (s.unit)
    {
        case Unit::Percent:
        case Unit::Macro:        return hasNumber ? done (n / 100.0f) : false;
        case Unit::Decibels:     if (contains (text, "inf")) return done (s.min); return hasNumber ? done (n) : false;
        case Unit::Distortion:   if (text == "off") return done (0.0f); return hasNumber ? done (contains (text, "%") ? n / 100.0f : n / kDistortionDb) : false;
        case Unit::Tone:         return hasNumber ? done (contains (text, "%") ? n / 100.0f : tonePosition (contains (text, "k") ? n * 1000.0f : n)) : false;
        case Unit::FxSpeed:      return hasNumber ? done (contains (text, "%") ? n / 100.0f : fxSpeedPosition (n)) : false;
        case Unit::Hundredths:
        case Unit::Thousandths:  return hasNumber ? done (contains (text, "%") ? n / 100.0f : n) : false;
        case Unit::GlideTime:
        case Unit::Milliseconds: return hasNumber ? done (ms) : false;
        case Unit::CutNorm:      if (hasNumber && contains (text, "hz")) return done (knobFromCut ((float) std::log2 (std::max (20.0, (double) n * (contains (text, "khz") ? 1000.0 : 1.0)) / 20.0) / 10.0f));
                                 return hasNumber ? done (n) : false;
        case Unit::LfoRate:      if (text == "dc") return done (0.0f); return hasNumber ? done (lfoRatePosition (n)) : false;
        case Unit::Lfo2Rate:     { if (text == "dc") return done (0.0f); float p; if (syncFromText (p)) return done (p); return hasNumber ? done (lfoRatePosition (n)) : false; }
        case Unit::LoopRate:     { if (text == "as set") return done (0.0f); float p; if (syncFromText (p)) return done (p); return hasNumber ? done (std::max (0.021f, lfoRatePosition (n))) : false; }
        case Unit::LfoEg:        if (text == "off") return done (0.0f); return hasNumber ? done (ms >= 0 ? positionFromTime (ms) : -positionFromTime (-ms)) : false;
        case Unit::SustainTime:
            if (contains (text, "inf") || text == "off") return done (0.0f);
            if (! hasNumber) return false;
            { const float mag = std::max (0.011f, 1.0f - positionFromTime (std::fabs (ms))); return done (contains (text, "fall") || n < 0 ? -mag : mag); }
        case Unit::Osc1Wave:
            for (int i = 0; i < 6; ++i) if (lower (wave1Text ((float) i)) == text) return done ((float) i);
            if (contains (text, "fm") && hasNumber) return done (kOsc1ContinuousStart + n / 100.0f * (kWaveMax - kOsc1ContinuousStart));
            return hasNumber ? done (n) : false;
        case Unit::Osc2Wave:
        case Unit::Osc3Wave:
            for (int i = 0; i < 7; ++i) if (lower (wave23Text ((float) i, s.unit == Unit::Osc3Wave)) == text) return done ((float) i);
            if (contains (text, "pulse") && hasNumber) return done (kOsc23ContinuousStart + (50.0f - n) / 49.0f * (kWaveMax - kOsc23ContinuousStart));
            return hasNumber ? done (n) : false;
        case Unit::BendDown:     if (contains (text, "link")) return done (-1.0f); return hasNumber ? done (n) : false;
        case Unit::LoopCount:    if (contains (text, "inf")) return done (11.0f); return hasNumber ? done (n) : false;
        case Unit::Digiwave:
            for (int i = 0; i < kNumDigiwaves; ++i) if (lower (digiwaveNames()[(size_t) i]) == text) return done ((float) i + 1);
            return hasNumber && text.find_first_not_of ("0123456789") == std::string::npos ? done (n) : false;
        case Unit::TimeScale:    return hasNumber && n > 0 ? done (std::log10 (n / 100.0f)) : false;
        default:                 return hasNumber ? done (n) : false;
    }
}

} // namespace es3
