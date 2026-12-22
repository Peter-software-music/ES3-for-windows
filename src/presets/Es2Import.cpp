#include "Es2Import.h"

#include <algorithm>
#include <cmath>
#include <cstring>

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

// ---------------------------------------------------------------- Digiwaves
// As ondas do ES2 sao gravacoes da Apple e nao existem no ES3. Para os numeros que aparecem em presets de nome
// sugestivo (orgaos, sinos, cordas...) usa-se uma onda propria da mesma familia; os outros mantem o numero.
struct Digi { int es2; const char* es3; };
const Digi kDigiwaves[] = {
    { 7, "fm2" }, { 9, "reed1" }, { 11, "reed3" }, { 18, "fm5" }, { 19, "stng2" }, { 22, "stng6" }, { 26, "saw5" }, { 30, "stng3" },
    { 32, "stng4" }, { 35, "stng1" }, { 38, "saw6" }, { 42, "orgn3" }, { 43, "orgn2" }, { 44, "orgn4" }, { 45, "glas1" }, { 46, "orgn6" },
    { 50, "glas5" }, { 53, "reed2" }, { 56, "stng5" }, { 57, "fm1" }, { 58, "glas7" }, { 59, "stng3" }, { 65, "fm3" }, { 71, "orgn5" },
    { 73, "orgn2" }, { 75, "reed5" }, { 76, "reed4" }, { 87, "harm2" }, { 98, "glas3" }
};

float digiwaveFor (int es2)
{
    for (const auto& d : kDigiwaves)
        if (d.es2 == es2)
        {
            float v = 1.0f;
            textToValue (P::Osc1Digi, d.es3, v);
            return v;
        }
    return (float) (std::clamp (es2, 0, kNumDigiwaves - 1) + 1);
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
        error = "Este preset é de outro instrumento ou efeito do Logic (código " + std::to_string (f.pluginId) + "), não do ES2.";
        return false;
    }
    if (f.values.size() < 145)
    {
        error = "O arquivo tem só " + std::to_string (f.values.size()) + " parâmetros; um preset do ES2 tem pelo menos 145.";
        return false;
    }

    auto& p = out.preset.patch;
    out.preset.name = name;
    out.preset.comment = "Convertido de um preset do ES2 (.pst).";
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
        const int digi = id (base + 4);
        set (P::osc (o, P::ODigi), digiwaveFor (digi));
        if (wave < 0.5f && digi > 0 && p.on (P::osc (o, P::OOn)))
            note ("Usa Digiwaves. As do ES2 pertencem à Apple; no lugar delas entram ondas próprias do ES3, e o timbre muda.");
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
        if (n == kDiversity) note (where + ": o destino Diversity só existe no modo surround do ES2 e foi desligado.");
        else if (n < 0 || n >= kNumTargetIds) note (where + ": destino desconhecido (" + std::to_string (n) + "), desligado.");
        else if (n >= 39) note (where + ": destino " + targetNames()[(size_t) kTargets[n]] + " deduzido por eliminação; pode não ser exato.");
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
        if (source < 0 || source >= kNumSourceIds) note (where + ": fonte desconhecida (" + std::to_string (source) + "), desligada.");
        set (P::router (r, P::RSource), (float) (int) (source >= 0 && source < kNumSourceIds ? kSources[source] : Source::Off));
        if (via < 0 || via >= kNumViaIds) note (where + ": \"via\" desconhecido (" + std::to_string (via) + "), desligado.");
        else if (viaIsGuess (via)) note (where + ": a fonte \"via\" (" + sourceNames()[(size_t) kVias[via]] + ") foi deduzida; pode não ser exata.");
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
    set (P::VecXTarget, target (id (141), "Vetor, alvo X"));
    set (P::VecXInt, v (142));
    set (P::VecYTarget, target (id (143), "Vetor, alvo Y"));
    set (P::VecYInt, v (144));
    if (v (142) == 0.0f && v (144) == 0.0f) out.notes.resize (notesSoFar);
    const float count = p[P::VecCount];
    for (int i : { (int) P::VecSelected, (int) P::VecSustain, (int) P::VecLoop }) p[i] = std::min (p[i], count);

    // ------------------------------------------------------------ controladores MIDI
    const int cc[kNumCtrlSlots] = { 4, 2, 16, 17, 18, 19 };
    for (int i = 0; i < kNumCtrlSlots; ++i) set (P::CtrlA + i, v (176 + i, (float) cc[i]));
    return true;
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
