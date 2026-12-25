#include "Es2Import.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "../dsp/DigiwaveImport.h"
#include "../params/Language.h"
#include "../params/Macros.h"

namespace es3
{

namespace
{
constexpr float kTriangleHeight = 1.154701f;        // altura do triangulo de mistura na escala do ES2

// ---------------------------------------------------------------- numeracao do Router do ES2
// 0 a 22, na ordem do arquivo. Conferidas com presets de tutorial documentados: 0-14, 20 e 21.
const Source kSources[] = {
    Source::Lfo1, Source::Lfo2, Source::Env1, Source::Env2, Source::Env3, Source::Max, Source::Kybd, Source::Velo,
    Source::Bender, Source::ModWhl, Source::Touch, Source::CtrlA, Source::CtrlB, Source::PadX, Source::PadY,
    Source::CtrlC, Source::CtrlD, Source::CtrlE, Source::CtrlF, Source::WhlTouch, Source::RndN01, Source::RndN02, Source::SideCh
};
constexpr int kNumSourceIds = (int) std::size (kSources);

// 0 = desligado. Certas: 1-4 e 21; provaveis: 5 e 6; as outras sao pouco usadas e foram deduzidas por analogia.
const Source kVias[] = {
    Source::Off, Source::Kybd, Source::Velo, Source::ModWhl, Source::Touch, Source::CtrlA, Source::CtrlB,
    Source::Lfo1, Source::Lfo2, Source::Env1, Source::Env2, Source::Env3, Source::PadX, Source::PadY, Source::Bender,
    Source::CtrlC, Source::CtrlD, Source::CtrlE, Source::CtrlF, Source::WhlTouch, Source::RndN01, Source::RndN02, Source::SideCh
};
constexpr int kNumViaIds = (int) std::size (kVias);
bool viaIsGuess (int n) { return n >= 7 && n != 21; }

// 0 = desligado. 39 e 40 sao deduzidas por eliminacao; 41 (Diversity) e do modo surround, que o ES3 nao tem.
const Target kTargets[] = {
    Target::Off, Target::Pitch123, Target::Pitch2, Target::Pitch3, Target::Detune, Target::OscWaves, Target::Osc1Wave,
    Target::Osc2Wave, Target::Osc3Wave, Target::SineLev1, Target::OscLScle, Target::Osc1Levl, Target::Osc2Levl, Target::Osc3Levl,
    Target::Cutoff1, Target::Reso1, Target::Cutoff2, Target::Reso2, Target::LpfFm, Target::Cut12, Target::Cut1Inv2,
    Target::Amp, Target::Pan, Target::Lfo1Rate, Target::Env2Dec, Target::Env2Time, Target::Env3Dec, Target::Env3Time,
    Target::Glide, Target::Pitch1, Target::FltBlend, Target::Osc1WaveB, Target::Osc2WaveB, Target::Osc3WaveB, Target::OscWaveB,
    Target::Env2Atck, Target::Env3Atck, Target::Env2Rel, Target::Env3Rel, Target::Lfo1Asym, Target::Lfo1Curve
};
constexpr int kNumTargetIds = (int) std::size (kTargets), kDiversity = 41;

constexpr const char* kConvertedComment = "Convertido de um preset do ES2 (.pst).";

// Ondas proprias que a versao 1.0.0 punha no lugar destes numeros do ES2; os outros numeros eram mantidos.
struct Digi { int es2; const char* es3; };
const Digi kVersion1Digiwaves[] = {
    { 7, "fm2" }, { 9, "reed1" }, { 11, "reed3" }, { 18, "fm5" }, { 19, "stng2" }, { 22, "stng6" }, { 26, "saw5" }, { 30, "stng3" },
    { 32, "stng4" }, { 35, "stng1" }, { 38, "saw6" }, { 42, "orgn3" }, { 43, "orgn2" }, { 44, "orgn4" }, { 45, "glas1" }, { 46, "orgn6" },
    { 50, "glas5" }, { 53, "reed2" }, { 56, "stng5" }, { 57, "fm1" }, { 58, "glas7" }, { 59, "stng3" }, { 65, "fm3" }, { 71, "orgn5" },
    { 73, "orgn2" }, { 75, "reed5" }, { 76, "reed4" }, { 87, "harm2" }, { 98, "glas3" }
};

template <typename T, size_t n> int indexOf (const T (&list)[n], T value)
{
    for (size_t i = 0; i < n; ++i) if (list[i] == value) return (int) i;
    return -1;
}

float signedPosition (float ms) { return ms < 0.0f ? -positionFromTime (-ms) : positionFromTime (ms); }

// 0 = sustentacao infinita; negativo = tempo de queda; positivo = tempo de subida.
float sustainTimePosition (float ms)
{
    if (ms == 0.0f) return 0.0f;
    const float size = std::max (0.011f, 1.0f - positionFromTime (std::fabs (ms)));
    return ms < 0.0f ? -size : size;
}

// Hz, 0 ou -1..-35 (valores de compasso, do mais rapido ao mais lento).
float ratePosition (float v)
{
    if (v < 0.0f) return -positionFromSyncIndex ((int) std::lround (-v) - 1);
    return lfoRatePosition (v);
}
}

bool convertEs2 (const PstFile& f, const std::string& name, Es2Import& out, std::string& error)
{
    out = {};
    if (f.pluginId != kEs2PluginId)
    {
        error = tr ("Este preset é de outro instrumento ou efeito do Logic, não do ES2 (código ", "This preset belongs to another Logic instrument or effect, not to the ES2 (code ") + std::to_string (f.pluginId) + ").";
        return false;
    }
    if (f.values.size() < 145)
    {
        error = tr ("Um preset do ES2 tem pelo menos 145 parâmetros; este arquivo tem ", "An ES2 preset has at least 145 parameters; this file has ") + std::to_string (f.values.size()) + ".";
        return false;
    }

    auto& p = out.preset.patch;
    out.preset.name = name;
    out.preset.comment = tr (kConvertedComment, "Converted from an ES2 preset (.pst).");
    auto note = [&] (const std::string& s) { if (std::find (out.notes.begin(), out.notes.end(), s) == out.notes.end()) out.notes.push_back (s); };

    // parametro "n" do ES2; arquivos antigos tem menos parametros
    auto has = [&] (int n) { return (size_t) n + 1 < f.values.size() && std::isfinite (f.values[(size_t) n + 1]); };
    auto v = [&] (int n, float missing = 0.0f) { return has (n) ? f.values[(size_t) n + 1] : missing; };
    auto id = [&] (int n, int missing = 0) { return (int) std::lround (std::clamp (v (n, (float) missing), -1.0e6f, 1.0e6f)); };
    auto on = [&] (int n) { return v (n) >= 0.5f ? 1.0f : 0.0f; };
    auto set = [&] (int index, float value) { p[index] = constrain (spec (index), value); };

    // ------------------------------------------------------------ gerais
    set (P::Glide, v (0));
    set (P::Analog, v (1));
    set (P::Voices, v (2, 8));
    set (P::KeyMode, v (3));
    set (P::BendUp, v (4, 2));
    set (P::BendDown, v (174, -1));
    set (P::Tune, v (5));
    set (P::Cbd, v (6));
    set (P::Unison, on (119));
    set (P::OscStart, v (153));
    set (P::FltReset, on (152));
    set (P::Volume, v (36));

    // ------------------------------------------------------------ osciladores
    for (int o = 0; o < kNumOscs; ++o)
    {
        const int base = 7 + 5 * o;
        set (P::osc (o, P::OOn), on (120 + o));
        set (P::osc (o, P::OCoarse), v (base));
        set (P::osc (o, P::OFine), v (base + 1));
        const float wave = std::clamp (v (base + 3), 0.0f, 104.0f), from = o == 0 ? kOsc1ContinuousStart : kOsc23ContinuousStart;
        set (P::osc (o, P::OWave), wave <= from ? std::round (wave) : from + (kWaveMax - from) * (wave - from) / (104.0f - from));
        const int digi = std::clamp (id (base + 4), 0, kNumDigiwaves - 1);
        const std::string digiName = es2DigiwaveNames()[(size_t) digi];
        out.preset.digiwaves[(size_t) o] = { kEs2Bank, digiName };
        set (P::osc (o, P::ODigi), (float) (nativeForEs2 (digi) + 1));          // enquanto as do ES2 nao forem importadas
        if (wave < 0.5f && digi > 0 && p.on (P::osc (o, P::OOn)))
            note (tr ("Usa a Digiwave \"", "Uses the ES2 Digiwave \"") + digiName + tr ("\" do ES2. Com as Digiwaves do ES2 importadas, ela é escolhida automaticamente; sem elas, toca a onda nativa mais parecida.",
                      "\". Once the ES2 Digiwaves are imported it is selected automatically; until then the closest native wave plays."));
    }

    // ------------------------------------------------------------ filtros
    set (P::FltOn, on (145) > 0.0f ? 0.0f : 1.0f);
    set (P::FltSeries, on (24) > 0.0f ? 0.0f : 1.0f);
    set (P::FltBlend, v (25));
    set (P::Flt1Mode, v (26));
    set (P::Flt1Cut, v (27));
    set (P::Flt1Res, v (28));
    set (P::FltDrive, v (29));
    set (P::Flt2Slope, v (30));
    set (P::Flt2Fat, on (31));
    set (P::Flt2Cut, v (32));
    set (P::Flt2Res, v (33));
    set (P::Flt2Fm, v (34));
    set (P::SineLevel, v (35));

    // ------------------------------------------------------------ Router
    auto target = [&] (int n, const std::string& where)
    {
        if (n == kDiversity) note (where + tr (": o destino Diversity só existe no modo surround do ES2 e foi desligado.", ": the Diversity target only exists in the ES2 surround mode and was switched off."));
        else if (n < 0 || n >= kNumTargetIds) note (where + tr (": destino desconhecido, desligado: ", ": unknown target, switched off: ") + std::to_string (n) + ".");
        else if (n >= 39) note (where + tr (": destino deduzido por eliminação; pode não ser exato: ", ": target deduced by elimination, may not be exact: ") + targetNames()[(size_t) kTargets[n]] + ".");
        return (float) (int) (n >= 0 && n < kNumTargetIds ? kTargets[n] : Target::Off);
    };
    for (int r = 0; r < kNumRouters; ++r)
    {
        const int base = 37 + 5 * r, source = id (base), via = id (base + 2);
        const float low = v (base + 3), high = v (base + 4);
        const std::string where = "Router " + std::to_string (r + 1);
        const bool active = id (base + 1) != 0 && on (154 + 2 * r) == 0.0f && (low != 0.0f || (via > 0 && high != 0.0f));
        const auto before = out.notes.size();
        set (P::router (r, P::RTarget), target (id (base + 1), where));
        if (source < 0 || source >= kNumSourceIds) note (where + tr (": fonte desconhecida, desligada: ", ": unknown source, switched off: ") + std::to_string (source) + ".");
        set (P::router (r, P::RSource), (float) (int) (source >= 0 && source < kNumSourceIds ? kSources[source] : Source::Off));
        if (via < 0 || via >= kNumViaIds) note (where + tr (": \"via\" desconhecido, desligado: ", ": unknown \"via\", switched off: ") + std::to_string (via) + ".");
        else if (viaIsGuess (via)) note (where + tr (": a fonte \"via\" foi deduzida; pode não ser exata: ", ": the \"via\" source was deduced, may not be exact: ") + sourceNames()[(size_t) kVias[via]] + ".");
        set (P::router (r, P::RVia), (float) (int) (via >= 0 && via < kNumViaIds ? kVias[via] : Source::Off));
        if (! active) out.notes.resize (before);                // ligacao sem efeito: nao ha o que avisar
        set (P::router (r, P::RInt), low);
        set (P::router (r, P::RViaInt), high);
        set (P::router (r, P::RBypass), on (154 + 2 * r));
        set (P::router (r, P::RInv), on (155 + 2 * r));
    }

    // ------------------------------------------------------------ LFOs
    set (P::Lfo1Eg, signedPosition (v (87)));
    set (P::Lfo1Rate, lfoRatePosition (v (89)));
    set (P::Lfo1Wave, v (90));
    set (P::Lfo2Rate, ratePosition (v (91)));
    set (P::Lfo2Wave, v (92));

    // ------------------------------------------------------------ envelopes
    set (P::Env1AtkMax, v (93));            // tempo com velocity minima
    set (P::Env1AtkMin, v (97));            // tempo com velocity maxima
    set (P::Env1Dec, v (94));
    set (P::Env1Release, v (95));
    set (P::Env1Mode, v (96));
    const int env[2][7] = { { 98, 103, 99, 100, 101, 102, 104 }, { 105, 110, 106, 107, 108, 109, 111 } };
    for (int e = 0; e < 2; ++e)
    {
        const auto& n = env[e];
        set (P::env23 (e + 2, P::EAtkMax), v (n[0]));
        set (P::env23 (e + 2, P::EAtkMin), v (n[1]));
        set (P::env23 (e + 2, P::EDec), v (n[2]));
        set (P::env23 (e + 2, P::ESusTime), sustainTimePosition (v (n[3])));
        set (P::env23 (e + 2, P::ESus), v (n[4]));
        set (P::env23 (e + 2, P::ERel), v (n[5]));
        set (P::env23 (e + 2, P::EVel), v (n[6]));
    }

    // ------------------------------------------------------------ efeitos
    set (P::DistAmount, v (112) / kDistortionDb);
    set (P::DistTone, tonePosition (v (113, 20000.0f)));
    set (P::DistHard, on (127));
    set (P::ModFxType, v (114));
    set (P::ModFxSpeed, fxSpeedPosition (v (115, 0.69f)));
    set (P::ModFxIntensity, v (116) / 100.0f);

    // ------------------------------------------------------------ envelope vetorial
    // O bloco "VENV" dos arquivos recentes repete os pontos e acrescenta o 16o.
    auto points = f.points;
    for (const auto& [tag, bytes] : f.chunks)
        if (tag == "VENV" && bytes.size() >= 4 + 16 * 20)
        {
            points.resize (16);
            for (size_t i = 0; i < 16; ++i)
                for (size_t k = 0; k < 5; ++k)
                {
                    const auto* b = bytes.data() + 4 + 20 * i + 4 * k;
                    const std::uint32_t bits = f.bigEndian ? (std::uint32_t) b[3] | (std::uint32_t) b[2] << 8 | (std::uint32_t) b[1] << 16 | (std::uint32_t) b[0] << 24
                                                           : (std::uint32_t) b[0] | (std::uint32_t) b[1] << 8 | (std::uint32_t) b[2] << 16 | (std::uint32_t) b[3] << 24;
                    float value;
                    std::memcpy (&value, &bits, 4);
                    points[i][k] = value;
                }
        }
    auto place = [&] (int i, int field, float a, float b)       // field: PtMixX ou PtPadX
    {
        set (P::point (i, field), a);
        set (P::point (i, field + 1), field == P::PtMixX ? b / kTriangleHeight : b);
    };
    for (size_t i = 0; i < points.size() && i < (size_t) kMaxVectorPoints; ++i)
    {
        place ((int) i, P::PtMixX, points[i][0], points[i][1]);
        place ((int) i, P::PtPadX, points[i][2], points[i][3]);
        set (P::point ((int) i, P::PtTime), i == 0 ? 0.0f : points[i][4]);
    }
    // Na variante mais antiga, o envelope vetorial so tinha "ligado" (1), que move mistura e pad.
    const int mode = f.oldest && id (140) != 0 ? 3 : id (140), selected = std::clamp (id (136), 0, kMaxVectorPoints - 1);
    const bool solo = on (135) > 0.0f, movesMix = mode == 1 || mode == 3, movesPad = mode == 2 || mode == 3;
    // O que nao e movido pelo envelope fica parado na posicao gravada a parte; no ES3, ela mora no ponto 1.
    if (! movesMix) place (0, P::PtMixX, v (22, 2.0f / 3.0f), v (23, 0.57735f));
    if (! movesPad) place (0, P::PtPadX, v (117), v (118));
    if (solo) { place (selected, P::PtMixX, v (22, 2.0f / 3.0f), v (23, 0.57735f)); place (selected, P::PtPadX, v (117), v (118)); }

    set (P::VecCount, (float) (id (151, 2) + 1));
    set (P::VecMode, (float) mode);
    set (P::VecSolo, solo ? 1.0f : 0.0f);
    set (P::VecSelected, (float) (selected + 1));
    set (P::VecSustain, (float) (id (128, 1) + 1));
    set (P::VecLoop, (float) (id (131) + 1));
    set (P::VecEnvMode, v (134));
    set (P::VecCurve, 10.0f + 10.0f * v (175));
    set (P::VecLoopMode, v (129));
    set (P::VecLoopCount, v (130) < 0.5f ? 11.0f : std::min (v (130), 10.0f));
    set (P::VecLoopRate, v (133) == 0.0f ? 0.0f : ratePosition (v (133)));
    set (P::VecTimeScale, std::log10 (std::clamp (v (138, 100.0f), 10.0f, 1000.0f) / 100.0f));
    const auto notesSoFar = out.notes.size();
    set (P::VecXTarget, target (id (141), tr ("Vetor, alvo X", "Vector, X target")));
    set (P::VecXInt, v (142));
    set (P::VecYTarget, target (id (143), tr ("Vetor, alvo Y", "Vector, Y target")));
    set (P::VecYInt, v (144));
    if (v (142) == 0.0f && v (144) == 0.0f) out.notes.resize (notesSoFar);
    const float count = p[P::VecCount];
    for (int i : { (int) P::VecSelected, (int) P::VecSustain, (int) P::VecLoop }) p[i] = std::min (p[i], count);

    // ------------------------------------------------------------ controladores MIDI
    const int cc[kNumCtrlSlots] = { 4, 2, 16, 17, 18, 19 };
    for (int i = 0; i < kNumCtrlSlots; ++i) set (P::CtrlA + i, v (176 + i, (float) cc[i]));
    return true;
}

// ================================================================================================ gravacao em .pst
void recoverEs2Digiwaves (Preset& p)
{
    if (p.comment != kConvertedComment) return;
    for (int o = 0; o < kNumOscs; ++o)
    {
        auto& ref = p.digiwaves[(size_t) o];
        if (! ref.bank.empty()) continue;
        const float value = p.patch[P::osc (o, P::ODigi)];
        int number = -1;
        bool replaced = false;                          // o numero "value - 1" tinha substituta?
        for (const auto& d : kVersion1Digiwaves)
        {
            float v = 0.0f;
            textToValue (P::Osc1Digi, d.es3, v);
            if (v == value && number < 0) number = d.es2;
            replaced |= d.es2 == (int) value - 1;
        }
        if (number < 0 && ! replaced) number = (int) value - 1;
        if (number < 0) continue;
        ref = { kEs2Bank, es2DigiwaveNames()[(size_t) number] };
        p.patch[P::osc (o, P::ODigi)] = (float) (nativeForEs2 (number) + 1);
    }
}

std::vector<std::uint8_t> exportEs2 (const Preset& preset, std::vector<std::string>& notes)
{
    constexpr int kCount = 189;                         // variante mais recente entre os arquivos publicos
    std::vector<float> values ((size_t) kCount, 0.0f);
    auto set = [&] (int n, float v) { values[(size_t) n + 1] = v; };
    auto note = [&] (const std::string& s) { if (std::find (notes.begin(), notes.end(), s) == notes.end()) notes.push_back (s); };

    // os macros vao somados aos controles; o Wave, em uma linha livre do Router
    auto p = preset.patch;
    applyMacros (p);
    if (hasMacros (preset.patch)) note (tr ("Os macros foram somados aos controles que eles alcançam.", "The macros were added to the controls they reach."));
    if (const float wave = p[P::MacroWave]; wave != 0.0f)
    {
        int slot = 0;
        while (slot < kNumRouters && p.i (P::router (slot, P::RTarget)) != (int) Target::Off && p.i (P::router (slot, P::RSource)) != (int) Source::Off
               && (p[P::router (slot, P::RInt)] != 0.0f || p[P::router (slot, P::RViaInt)] != 0.0f)) ++slot;
        if (slot == kNumRouters) note (tr ("O macro Wave não coube no arquivo: as dez linhas do Router estão em uso.", "The Wave macro did not fit in the file: all ten Router slots are in use."));
        else
        {
            for (int f = 0; f < P::kRouterFields; ++f) p[P::router (slot, f)] = 0.0f;
            p[P::router (slot, P::RTarget)] = (float) (int) Target::OscWaves;
            p[P::router (slot, P::RSource)] = (float) (int) Source::Max;
            p[P::router (slot, P::RInt)] = p[P::router (slot, P::RViaInt)] = wave;
        }
    }

    if (p.i (P::Character) != (int) SoundCharacter::Classic)          // a curva do botao Cut do ES2 e a do carater classico
        for (int i : { (int) P::Flt1Cut, (int) P::Flt2Cut }) p[i] = classicKnob (p[i]);
    if (p[P::VelVolume] != 0.0f || p[P::VelPan] != 0.0f)
        note (tr ("O ES2 não tem os ajustes de velocity da página Avançado; eles ficaram de fora.", "The ES2 does not have the velocity settings of the Advanced page; they were left out."));
    if (std::any_of (p.v.begin() + P::LayerTriangle, p.v.begin() + P::LayerTriangle + kNumLayers, [] (float v) { return v > 0.0f; }))
        note (tr ("As camadas do oscilador 1 não existem no ES2 e ficaram de fora.", "The oscillator 1 layers do not exist in the ES2 and were left out."));
    if (p.i (P::Flt1Band) != 0 || p.i (P::Flt2Band) != 0)
        note (tr ("A Banda da ressonância não existe no ES2; lá, ela é sempre um pico no corte.", "The resonance Band does not exist in the ES2; there, resonance is always a peak at the cutoff."));

    // parametros sem significado conhecido: o valor mais comum nos arquivos publicos
    for (auto [n, v] : { std::pair { 132, 500.0f }, { 137, 500.0f }, { 147, 1.0f }, { 150, 500.0f }, { 182, 120.0f }, { 183, 1.0f }, { 184, 0.3f }, { 185, -1.0f }, { 186, 48.0f } })
        set (n, v);

    // ------------------------------------------------------------ gerais
    set (0, p[P::Glide]); set (1, p[P::Analog]); set (2, p[P::Voices]); set (3, p[P::KeyMode]); set (4, p[P::BendUp]);
    set (174, p[P::BendDown]); set (5, p[P::Tune]); set (6, p[P::Cbd]); set (119, p[P::Unison]); set (153, p[P::OscStart]);
    set (152, p[P::FltReset]); set (36, p[P::Volume]);

    // ------------------------------------------------------------ osciladores
    const float transpose = p[P::Transpose];
    for (int o = 0; o < kNumOscs; ++o)
    {
        const int base = 7 + 5 * o;
        const float coarse = p[P::osc (o, P::OCoarse)] + transpose, limited = constrain (spec (P::osc (o, P::OCoarse)), coarse);
        if (limited != coarse) note (tr ("O Transpose passou do limite de afinação do ES2 e foi reduzido.", "Transpose exceeded the ES2 tuning range and was reduced."));
        set (base, limited);
        set (base + 1, p[P::osc (o, P::OFine)]);
        const float wave = p[P::osc (o, P::OWave)], from = o == 0 ? kOsc1ContinuousStart : kOsc23ContinuousStart;
        set (base + 3, wave <= from ? std::round (wave) : from + (104.0f - from) * (wave - from) / (kWaveMax - from));

        const auto& ref = preset.digiwaves[(size_t) o];
        const int own = std::clamp (p.i (P::osc (o, P::ODigi)), 1, kNumDigiwaves) - 1;
        int number = ref.bank == kEs2Bank ? es2DigiwaveNumber (ref.wave) : (ref.bank.empty() ? es2ForNative (own) : 0);
        number = std::max (number, 0);
        set (base + 4, (float) number);
        if (ref.bank != kEs2Bank && wave < 0.5f && p.on (P::osc (o, P::OOn)))
            note (tr ("A Digiwave usada não existe no ES2; no lugar dela vai ", "The Digiwave in use does not exist in the ES2; it was replaced by ") + std::string (es2DigiwaveNames()[(size_t) number]) + ".");
        set (120 + o, p[P::osc (o, P::OOn)]);
    }

    // ------------------------------------------------------------ filtros
    set (145, p.on (P::FltOn) ? 0.0f : 1.0f);
    set (24, p.on (P::FltSeries) ? 0.0f : 1.0f);
    set (25, p[P::FltBlend]); set (26, p[P::Flt1Mode]); set (27, p[P::Flt1Cut]); set (28, p[P::Flt1Res]); set (29, p[P::FltDrive]);
    set (30, p[P::Flt2Slope]); set (31, p[P::Flt2Fat]); set (32, p[P::Flt2Cut]); set (33, p[P::Flt2Res]); set (34, p[P::Flt2Fm]); set (35, p[P::SineLevel]);

    // ------------------------------------------------------------ Router
    auto target = [] (float v) { return (float) std::max (0, indexOf (kTargets, (Target) (int) v)); };
    for (int r = 0; r < kNumRouters; ++r)
    {
        const int base = 37 + 5 * r, source = indexOf (kSources, (Source) p.i (P::router (r, P::RSource)));
        set (base, (float) std::max (0, source));
        set (base + 1, source < 0 ? 0.0f : target (p[P::router (r, P::RTarget)]));       // sem fonte, a linha fica desligada
        const auto via = (Source) p.i (P::router (r, P::RVia));
        const bool always = via == Source::Max;                                            // "via Max" nao existe no ES2: vale a intensidade que ele alcanca
        set (base + 2, (float) std::max (0, indexOf (kVias, via)));
        set (base + 3, p[P::router (r, always && ! p.on (P::router (r, P::RInv)) ? P::RViaInt : P::RInt)]);
        set (base + 4, p[P::router (r, P::RViaInt)]);
        set (154 + 2 * r, p[P::router (r, P::RBypass)]);
        set (155 + 2 * r, p[P::router (r, P::RInv)]);
    }

    // ------------------------------------------------------------ LFOs
    auto signedTime = [] (float pos) { return pos < 0.0f ? -timeFromPosition (-pos) : timeFromPosition (pos); };
    auto rate = [] (float pos) { return pos < 0.0f ? -(float) (syncIndexFromPosition (-pos) + 1) : lfoRateHz (pos); };
    set (87, signedTime (p[P::Lfo1Eg])); set (89, lfoRateHz (p[P::Lfo1Rate])); set (90, p[P::Lfo1Wave]);
    set (91, rate (p[P::Lfo2Rate])); set (92, p[P::Lfo2Wave]);

    // ------------------------------------------------------------ envelopes
    set (93, p[P::Env1AtkMax]); set (97, p[P::Env1AtkMin]); set (94, p[P::Env1Dec]); set (95, p[P::Env1Release]); set (96, p[P::Env1Mode]);
    const int env[2][7] = { { 98, 103, 99, 100, 101, 102, 104 }, { 105, 110, 106, 107, 108, 109, 111 } };
    for (int e = 0; e < 2; ++e)
    {
        const auto& n = env[e];
        auto field = [&] (int f) { return p[P::env23 (e + 2, f)]; };
        const float hold = field (P::ESusTime), ms = std::max (1.0e-6f, timeFromPosition (1.0f - std::fabs (hold)));      // 0 = infinito
        set (n[0], field (P::EAtkMax)); set (n[1], field (P::EAtkMin)); set (n[2], field (P::EDec));
        set (n[3], std::fabs (hold) < 0.01f ? 0.0f : (hold < 0.0f ? -ms : ms));
        set (n[4], field (P::ESus)); set (n[5], field (P::ERel)); set (n[6], field (P::EVel));
    }

    // ------------------------------------------------------------ efeitos
    set (112, p[P::DistAmount] * kDistortionDb); set (113, toneHz (p[P::DistTone])); set (127, p[P::DistHard]);
    set (114, p[P::ModFxType]); set (115, fxSpeedHz (p[P::ModFxSpeed])); set (116, p[P::ModFxIntensity] * 100.0f);

    // ------------------------------------------------------------ envelope vetorial
    std::array<std::array<float, 5>, (size_t) kMaxVectorPoints> points {};
    for (int i = 0; i < kMaxVectorPoints; ++i)
        points[(size_t) i] = { p[P::point (i, P::PtMixX)], p[P::point (i, P::PtMixY)] * kTriangleHeight, p[P::point (i, P::PtPadX)], p[P::point (i, P::PtPadY)],
                               i == 0 ? 0.0f : p[P::point (i, P::PtTime)] };
    const int selected = std::clamp (p.i (P::VecSelected), 1, kMaxVectorPoints) - 1;
    const auto& still = points[p.on (P::VecSolo) ? (size_t) selected : 0];                  // posicao parada
    set (22, still[0]); set (23, still[1]); set (117, still[2]); set (118, still[3]);
    set (151, p[P::VecCount] - 1.0f); set (140, p[P::VecMode]); set (135, p[P::VecSolo]); set (136, (float) selected);
    set (128, p[P::VecSustain] - 1.0f); set (131, p[P::VecLoop] - 1.0f); set (134, p[P::VecEnvMode]); set (175, (p[P::VecCurve] - 10.0f) / 10.0f);
    set (129, p[P::VecLoopMode]); set (130, p[P::VecLoopCount] > 10.0f ? 0.0f : p[P::VecLoopCount]);
    set (133, p[P::VecLoopRate] == 0.0f ? 0.0f : rate (p[P::VecLoopRate])); set (138, 100.0f * std::pow (10.0f, p[P::VecTimeScale]));
    set (141, target (p[P::VecXTarget])); set (142, p[P::VecXInt]); set (143, target (p[P::VecYTarget])); set (144, p[P::VecYInt]);
    for (int i = 0; i < kNumCtrlSlots; ++i) set (176 + i, p[P::CtrlA + i]);

    // ------------------------------------------------------------ arquivo
    std::vector<std::uint8_t> out;
    auto u32 = [&] (std::uint32_t v) { for (int i = 0; i < 4; ++i) out.push_back ((std::uint8_t) (v >> (8 * i))); };
    auto f32 = [&] (float v) { std::uint32_t bits; std::memcpy (&bits, &v, 4); u32 (bits); };
    auto text = [&] (const char* s) { out.insert (out.end(), s, s + std::strlen (s)); };
    constexpr std::uint32_t kPointBytes = 15 * 20, kEmptyBlock = 8, kVectorBlock = 8 + 4 + 16 * 20;
    u32 (24 + 4 * kCount + kPointBytes + kEmptyBlock + kVectorBlock);
    u32 (4);
    u32 (kCount);
    text ("GAMETSPP");
    u32 (kEs2PluginId);
    for (float v : values) f32 (v);
    for (size_t i = 0; i < 15; ++i) for (float v : points[i]) f32 (v);
    text ("LAPN"); u32 (kEmptyBlock);
    text ("VNEV"); u32 (kVectorBlock); u32 (16);
    for (const auto& q : points) for (float v : q) f32 (v);
    return out;
}

std::string es2ParameterName (int n)
{
    static const std::vector<std::string> names = []
    {
        std::vector<std::string> t (189);
        auto put = [&] (int from, std::initializer_list<const char*> list) { for (const char* s : list) t[(size_t) from++] = s; };
        put (0, { "Glide (ms)", "Analog", "Voices", "Keyboard Mode", "Bend Range up", "Tune", "CBD" });
        for (int o = 0; o < 3; ++o)
        {
            const std::string osc = "Osc " + std::to_string (o + 1) + " ";
            t[(size_t) (7 + 5 * o)] = osc + "semitone"; t[(size_t) (8 + 5 * o)] = osc + "cent";
            t[(size_t) (10 + 5 * o)] = osc + "wave"; t[(size_t) (11 + 5 * o)] = osc + "Digiwave";
            t[(size_t) (120 + o)] = osc + "on";
        }
        put (22, { "Triangle X", "Triangle Y", "Filter parallel", "Filter Blend", "Filter 1 mode", "Filter 1 cutoff", "Filter 1 resonance", "Drive",
                   "Filter 2 slope", "Fat", "Filter 2 cutoff", "Filter 2 resonance", "Filter 2 FM", "Sine Level", "Volume (dB)" });
        for (int r = 0; r < 10; ++r)
        {
            const std::string slot = "Router " + std::to_string (r + 1) + " ";
            const char* fields[] = { "source", "target", "via", "intensity", "intensity at via max" };
            for (int k = 0; k < 5; ++k) t[(size_t) (37 + 5 * r + k)] = slot + fields[k];
            t[(size_t) (154 + 2 * r)] = slot + "bypass"; t[(size_t) (155 + 2 * r)] = slot + "via invert";
        }
        put (87, { "LFO 1 EG (ms)", "", "LFO 1 rate (Hz)", "LFO 1 wave", "LFO 2 rate (Hz; < 0 = sync)", "LFO 2 wave",
                   "Env 1 attack at min velocity (ms)", "Env 1 decay/release (ms)", "Env 1 type", "Env 1 trigger", "Env 1 attack at max velocity (ms)",
                   "Env 2 attack at min velocity (ms)", "Env 2 decay (ms)", "Env 2 sustain time (ms)", "Env 2 sustain", "Env 2 release (ms)", "Env 2 attack at max velocity (ms)", "Env 2 velocity",
                   "Env 3 attack at min velocity (ms)", "Env 3 decay (ms)", "Env 3 sustain time (ms)", "Env 3 sustain", "Env 3 release (ms)", "Env 3 attack at max velocity (ms)", "Env 3 velocity",
                   "Distortion (dB)", "Tone (Hz)", "Modulation effect", "Speed (Hz)", "Intensity (%)", "Pad X", "Pad Y", "Unison" });
        put (127, { "Distortion hard", "Vector sustain point", "Vector loop mode", "Vector loop count", "Vector loop point", "", "Vector loop rate", "Vector env mode",
                    "Vector solo point", "Vector selected point", "", "Vector time scaling (%)", "", "Vector mode", "Vector X target", "Vector X intensity", "Vector Y target", "Vector Y intensity",
                    "Filter bypass", "RND", "RND", "RND", "", "", "Vector last point", "Filter reset", "Osc start" });
        put (174, { "Bend Range down", "Vector curve", "Ctrl A", "Ctrl B", "Ctrl C", "Ctrl D", "Ctrl E", "Ctrl F" });
        return t;
    }();
    return n >= 0 && (size_t) n < names.size() ? names[(size_t) n] : std::string();
}

} // namespace es3
