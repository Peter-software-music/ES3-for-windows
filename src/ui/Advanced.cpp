#include "Advanced.h"

#include "Commands.h"
#include "plugin/UserFolder.h"

namespace ui
{

namespace P = es3::P;
using es3::Quality;

namespace
{
// ---- os tres quadros da pagina
const Rect kSound { 14, 54, 332, 416 }, kLooks { 354, 54, 332, 256 }, kFiles { 354, 320, 332, 150 };
const Rect kTrack { 32, 178, 296, 8 };
const Rect kGroove = kTrack.withSizeKeepingCentre (kTrack.getWidth(), 2.0f);       // a linha do trilho
constexpr es3::Synth kFaces[] { es3::Synth::Es3, es3::Synth::Rx1, es3::Synth::RxM, es3::Synth::RxP, es3::Synth::RxE, es3::Synth::Rfm2 };
constexpr float kWavesRow = 238.0f, kVelocityRow = 281.0f, kLayersRow = 314.0f, kTransposeRow = 341.0f, kVoicesRow = 361.0f, kLoadRow = 381.0f;
constexpr float kSkinRow = 91.0f, kFaceRow = 112.0f, kFollowRow = 131.0f, kBarRow = 151.0f, kLanguageRow = 172.0f, kSizeRow = 193.0f, kNoticesRow = 215.0f, kSpeedRow = 283.0f;
const Rect kVoices { 122, kVoicesRow - 5.5f, 44, 11 }, kLoad { 122, kLoadRow - 5.5f, 44, 11 };
constexpr float kPanicLeft = 212.0f;                       // os dois botoes ao lado delas; a taxa de amostragem cabe no meio

// visores que alteram um parametro
struct Field { int param; Rect area; };
const Field kFields[] {
    { P::VelVolume, { 148, kVelocityRow - 5.5f, 44, 11 } }, { P::VelPan, { 288, kVelocityRow - 5.5f, 44, 11 } },
    { P::LayerTriangle, { 122, kLayersRow - 5.5f, 38, 11 } }, { P::LayerSaw, { 165, kLayersRow - 5.5f, 38, 11 } }, { P::LayerSquare, { 208, kLayersRow - 5.5f, 38, 11 } },
    { P::LayerSub1, { 251, kLayersRow - 5.5f, 38, 11 } }, { P::LayerSub2, { 294, kLayersRow - 5.5f, 38, 11 } },
    { P::Transpose, { 122, kTransposeRow - 5.5f, 44, 11 } }
};

int countWaves (const DigiwaveLibrary::Folder& f)
{
    int n = (int) f.waves.size();
    for (const auto& s : f.folders) n += countWaves (s);
    return n;
}

void padlock (Graphics& g, Point c, Colour colour)
{
    g.setColour (colour);
    g.fillRoundedRectangle (Rect (4.6f, 3.6f).withCentre (c.translated (0.0f, 1.1f)), 0.7f);
    juce::Path shackle;
    shackle.addCentredArc (c.x, c.y - 0.9f, 1.35f, 1.8f, 0.0f, -0.5f * juce::MathConstants<float>::pi, 0.5f * juce::MathConstants<float>::pi, true);
    g.strokePath (shackle, juce::PathStrokeType (0.9f));
}

// 44100 -> "44,1 kHz"
String kiloHertz (int rate)
{
    auto s = String (rate * 0.001, 3).trimCharactersAtEnd ("0").trimCharactersAtEnd (".");
    return (es3::english() ? s : s.replaceCharacter ('.', ',')) + " kHz";
}

void label (Graphics& g, const String& s, float x, float y, float room = 0.0f) { text (g, s, { x, y }, 6.4f, ink (0xff1b3039), Face::Ui, Align::Left, 0.0f, room); }
}

// ==================================================================== opcoes
template <typename E>
void AdvancedPage::choice (int tipKey, Rect area, std::function<String()> caption, E Settings::Values::* field, E value)
{
    options.push_back ({ tipKey, area, false, std::move (caption), [this, field, value] { return services.prefs.*field == value; },
                         [this, field, value] { services.settings->change ([=] (Settings::Values& v) { v.*field = value; }); }, {} });
}

void AdvancedPage::light (int tipKey, Point c, std::function<String()> caption, bool Settings::Values::* field)
{
    options.push_back ({ tipKey, { c.x - 6.0f, c.y - 6.0f, 262.0f, 12.0f }, true, std::move (caption), [this, field] { return services.prefs.*field; },
                         [this, field] { services.settings->change ([=] (Settings::Values& v) { v.*field = ! (v.*field); }); }, {} });
}

void AdvancedPage::button (int tipKey, Rect area, std::function<String()> caption, std::function<void()> action)
{
    options.push_back ({ tipKey, area, false, std::move (caption), {}, std::move (action), {} });
}

// Escolher uma UI nunca muda o som. A de um sintetizador que ainda nao apareceu em nenhum preset espera por um.
void AdvancedPage::chooseFace (es3::Synth s)
{
    const String name (es3::synthInfo (s).name);
    if (services.prefs.unlocked (s)) { services.processor.chooseFace (s); return; }
    services.message (say ("UI do ", "The UI of ") + name,
                      say ("Ela é liberada quando você importa ou abre um preset do ", "It is unlocked when you import or open a preset of the ") + name
                          + say (", recente ou antigo. Basta um.\n\nDepois disso, você pode escolher esta UI quando quiser, também para criar os seus próprios presets.\n\nPara importar, use os botões de Presets e Digiwaves, nesta página, ou arraste os arquivos para a janela do ES3.",
                                 ", recent or old. One is enough.\n\nAfter that you can choose this UI whenever you want, also to create your own presets.\n\nTo import, use the buttons in Presets and Digiwaves, on this page, or drag the files onto the ES3 window."));
}

AdvancedPage::AdvancedPage (Services& s) : ParamControl (s, { 0, 0, kWidth, kHeight }, -1)
{
    addAndMakeVisible (backdrop);
    backdrop.setBounds (getLocalBounds());
    watch (P::Aliasing);
    for (const auto& f : kFields) watch (f.param);
    using V = Settings::Values;
    auto& commands = services.commands();

    // ---- som. A qualidade e deste ES3 (fica no projeto) e tambem passa a ser a das janelas novas
    const std::pair<Quality, const char*> qualities[] { { Quality::Draft, "Draft" }, { Quality::Default, "Default" }, { Quality::HQ, "HQ" } };
    for (int i = 0; i < 3; ++i)
        options.push_back ({ tip::Quality, { 28.0f + 104.0f * (float) i, 98, 96, 16 }, false, [name = qualities[i].second] { return String (name); },
                             [this, q = qualities[i].first] { return services.processor.quality() == q; },
                             [this, q = qualities[i].first] { services.processor.setQuality (q); services.settings->change ([q] (V& v) { v.quality = q; }); }, {} });
    light (tip::HqOffline, { 34, 145 }, [] { return say ("Exportar a música sempre em HQ", "Always export the song in HQ"); }, &V::hqOffline);
    button (tip::Panic, { kPanicLeft, kVoicesRow - 7.5f, 120, 15 }, [] { return say ("Silenciar tudo", "All notes off"); }, [this] { services.processor.silence(); });
    button (tip::Report, { kPanicLeft, kLoadRow - 7.5f, 120, 15 }, [] { return say ("Relatar um problema…", "Report a problem…"); }, [this] { services.showReport(); });

    // as ondas basicas: sem as do ES2 neste computador tocam as do ES3, e a outra opcao espera por elas
    for (bool es2 : { false, true })
        options.push_back ({ tip::OscWaves, { es2 ? 242.0f : 148.0f, kWavesRow - 7.5f, 90, 15 }, false, [es2] { return String (es2 ? "ES2" : "ES3"); },
                             [this, es2] { return es2 == es2Waves(); },
                             [this, es2] { if (seen.basic > 0) services.settings->change ([es2] (V& v) { v.waves = es2 ? Settings::Waves::Es2 : Settings::Waves::Es3; }); },
                             [this, es2] { return ! es2 || seen.basic > 0; } });

    button (tip::SaveDefaults, { 28, 412, 150, 15 }, [] { return say ("Salvar como padrão", "Save as default"); }, [this]
    {
        services.settings->change ([this] (V& v) { for (size_t i = 0; i < Settings::kDefaults.size(); ++i) v.defaults[i] = value (Settings::kDefaults[i]); });
        services.message (say ("Novo padrão salvo", "New default saved"),
                          say ("Os próximos ES3, o Init e o duplo clique em cada controle passam a usar estes valores:\n", "New ES3 instances, Init and a double-click on each control now use these values:\n") + defaultsText());
    });
    button (tip::SaveDefaults, { 182, 412, 150, 15 }, [] { return say ("Voltar aos de fábrica", "Back to factory defaults"); }, [this] { services.settings->change ([] (V& v) { v.defaults = {}; }); });
    options.back().enabled = [this] { return std::any_of (services.prefs.defaults.begin(), services.prefs.defaults.end(), [] (const auto& d) { return d.has_value(); }); };

    // ---- aparencia
    using Skin = Settings::Skin; using Bar = Settings::TopBar; using Lang = Settings::LanguageChoice;
    auto cell = [] (float row, int i, int columns, float left = 448.0f) { const float gap = 3.6f, w = (672.0f - left - gap * (float) (columns - 1)) / (float) columns; return Rect (left + (w + gap) * (float) i, row - 7.5f, w, 15.0f); };
    choice (tip::Skin,     cell (kSkinRow, 0, 3),     [] { return say ("Clássica", "Classic"); },     &V::skin, Skin::Classic);
    choice (tip::Skin,     cell (kSkinRow, 1, 3),     [] { return say ("Escura", "Dark"); },          &V::skin, Skin::Dark);
    choice (tip::Skin,     cell (kSkinRow, 2, 3),     [] { return say ("Moderna", "Modern"); },       &V::skin, Skin::Modern);
    for (int i = 0; i < (int) std::size (kFaces); ++i)
        options.push_back ({ tip::ChooseFace, cell (kFaceRow, i, (int) std::size (kFaces)), false, [i] { return String (es3::synthInfo (kFaces[i]).name); },
                             [this, i] { return services.processor.faceInUse() == kFaces[i]; }, [this, i] { chooseFace (kFaces[i]); }, {}, [this, i] { return ! services.prefs.unlocked (kFaces[i]); } });
    light (tip::FollowPreset, { 374, kFollowRow }, [] { return say ("Mudar UI ao trocar preset", "Change UI when the preset changes"); }, &V::followSynth);
    options.back().area.setWidth (174.0f);
    // os controles da UI escolhida so funcionam todos em um som montado como o daquele sintetizador
    button (tip::ChooseFace, cell (kFollowRow, 1, 2), [this] { return say ("Som inicial do ", "Initial sound of ") + es3::synthInfo (services.processor.faceInUse()).name; }, [&commands] { commands.resetSound(); });
    options.back().shown = [this] { return ! seen.fits; };
    choice (tip::TopBar,   cell (kBarRow, 0, 3),      [] { return say ("Clássica", "Classic"); },     &V::topBar, Bar::Classic);
    choice (tip::TopBar,   cell (kBarRow, 1, 3),      [] { return say ("Moderna", "Modern"); },       &V::topBar, Bar::Modern);
    choice (tip::Language, cell (kLanguageRow, 0, 3), [] { return say ("Automático", "Automatic"); }, &V::language, Lang::Automatic);
    choice (tip::Language, cell (kLanguageRow, 1, 3), [] { return utf8 ("Português"); },              &V::language, Lang::Portuguese);
    choice (tip::Language, cell (kLanguageRow, 2, 3), [] { return String ("English"); },              &V::language, Lang::English);
    for (int i = 0; i < (int) std::size (Commands::kSizes); ++i)
        options.push_back ({ tip::View, cell (kSizeRow, i, (int) std::size (Commands::kSizes)), false, [i] { return String (Commands::kSizes[i]); },
                             [&commands, i] { return commands.currentSize() == Commands::kSizes[i]; }, [this, i] { services.requestScale ((float) Commands::kSizes[i] / 100.0f); }, {} });
    light (tip::TipWindow, { 374, kNoticesRow }, [] { return say ("Janela de ajuda ao parar o mouse sobre um controle", "Help window when the mouse rests on a control"); }, &V::tips);
    light (tip::Animations, { 374, kNoticesRow + 16.0f }, [] { return say ("Animações dos filtros e dos osciladores", "Filter and oscillator animations"); }, &V::animations);
    light (tip::Updates, { 374, kNoticesRow + 32.0f }, [] { return say ("Avisar quando houver uma versão nova do ES3", "Tell me when there is a new version of ES3"); }, &V::updates);
    light (tip::Wheel, { 374, kNoticesRow + 48.0f }, [] { return say ("A roda do mouse altera os controles", "The mouse wheel changes the controls"); }, &V::wheel);
    choice (tip::KnobSpeed, cell (kSpeedRow, 0, 3, 488.0f), [] { return say ("Lenta", "Slow"); },     &V::knobSpeed, 0);
    choice (tip::KnobSpeed, cell (kSpeedRow, 1, 3, 488.0f), [] { return say ("Normal", "Normal"); },  &V::knobSpeed, 1);
    choice (tip::KnobSpeed, cell (kSpeedRow, 2, 3, 488.0f), [] { return say ("Rápida", "Fast"); },    &V::knobSpeed, 2);

    // ---- pastas
    using What = Commands::What;
    const float third = 96.0f, gap = 8.0f, left = 368.0f;
    auto folderRow = [&] (int tipKey, float y, What what, juce::File (*folder)())
    {
        button (tipKey, { left, y, third, 15 }, [] { return say ("Importar pasta…", "Import folder…"); }, [&commands, what] { commands.bringIn (what, true); });
        button (tipKey, { left + third + gap, y, third, 15 }, [] { return say ("Importar arquivos…", "Import files…"); }, [&commands, what] { commands.bringIn (what, false); });
        button (tipKey, { left + 2 * (third + gap), y, third, 15 }, [] { return say ("Mostrar a pasta", "Show the folder"); }, [&commands, folder] { commands.showFolder (folder()); });
    };
    folderRow (tip::Presets, 364, What::Presets, userfolder::presets);
    folderRow (tip::Digiwaves, 402, What::Digiwaves, userfolder::digiwaves);
}

// ==================================================================== atualizacao
void AdvancedPage::refresh()
{
    ParamControl::refresh();
    if (! isVisible()) return;
    auto& processor = services.processor;
    Seen s;
    s.voices = processor.activeVoices();
    s.size = services.commands().currentSize();
    s.rate = juce::roundToInt (processor.getSampleRate());
    s.load = juce::roundToInt (100.0f * processor.cpuLoad());
    s.quality = processor.quality();
    s.presets = (int) std::count_if (processor.presets().entries().begin(), processor.presets().entries().end(), [] (const auto& e) { return ! e.factory && e.original < 0; });
    s.waves = seen.waves;
    s.es2 = seen.es2;
    s.basic = seen.basic;
    if (const int r = processor.digiwaveLibrary().revision(); r != waveRevision)
    {
        waveRevision = r;
        s.waves = countWaves (processor.digiwaveLibrary().tree());
        s.es2 = processor.digiwaveLibrary().hasEs2();
        s.basic = processor.digiwaveLibrary().basicNames().size();
    }
    s.face = processor.faceInUse();
    s.fits = es3::familyFits (s.face, processor.getPatch());

    // presets que ja estavam nas pastas tambem liberam as UIs. Le uns poucos por vez, e so enquanto faltar alguma
    if (std::any_of (std::begin (kFaces), std::end (kFaces), [this] (auto f) { return ! services.prefs.unlocked (f); }))
    {
        std::array<bool, es3::kNumSynths> found {};
        processor.presets().lookForSynths (found, 6);
        services.settings->unlock (found);
    }
    if (s == seen) return;
    seen = s;
    repaint();
}

// ==================================================================== mouse
int AdvancedPage::paramAt (Point p) const
{
    if (kTrack.expanded (8, 10).contains (p)) return P::Aliasing;
    for (const auto& f : kFields) if (f.area.expanded (0, 1).contains (p)) return f.param;
    return -1;
}

float AdvancedPage::travel (int p) const { return p == P::Aliasing ? kTrack.getWidth() : 160.0f; }

Rect AdvancedPage::menuArea (int p) const
{
    for (const auto& f : kFields) if (f.param == p) return f.area;
    return kTrack;
}

int AdvancedPage::tipAt (Point p) const
{
    for (const auto& o : options) if (o.visible() && o.area.contains (p)) return o.tipKey;
    if (Rect (28, kVoices.getY(), 138, 12).contains (p)) return tip::Voices;
    return Rect (28, kLoad.getY(), 138, 12).contains (p) ? (int) tip::Load : paramAt (p);
}

Rect AdvancedPage::tipArea (Point p) const
{
    for (const auto& o : options) if (o.visible() && o.area.contains (p)) return o.area;
    return ParamControl::tipArea (p);
}

// Uma linha por valor que vira padrao
String AdvancedPage::defaultsText() const
{
    String s;
    for (int i : Settings::kDefaults) s << "\n" << spec (i).name << ":  " << textOf (i);
    return s;
}

void AdvancedPage::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    if (! e.mods.isPopupMenu())
    {
        for (const auto& o : options)
            if (o.visible() && o.area.contains (p))
            {
                const auto action = o.action;                                                      // a acao pode redesenhar tudo
                if (! o.enabled || o.enabled()) action();
                return;
            }
        if (paramAt (p) == P::Aliasing)                                                            // o clique leva o botao; arrastar continua dali
            setOnce (P::Aliasing, juce::jlimit (0.0f, 1.0f, (p.x - kTrack.getX()) / kTrack.getWidth()));
    }
    ParamControl::mouseDown (e);
    refresh();
}

void AdvancedPage::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int p = paramAt (at (e));
    if (p >= 0 && p != P::Aliasing) typeValue (p, menuArea (p)); else ParamControl::mouseDoubleClick (e);
}

// ==================================================================== desenho
void AdvancedPage::drawBackdrop (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    pageMetal (g, Rect (0, kHeader, kWidth, kHeight - kHeader), 47);

    // ---- som
    card (g, kSound, say ("Som", "Sound"));
    label (g, say ("Qualidade", "Quality"), 28, 88);
    label (g, "Aliasing", 28, 163);
    text (g, say ("os sons \"dobrados\" dos osciladores digitais", "the folded sounds of the digital oscillators"), { 68, 163 }, 6.0f, ink (0xff4a626c), Face::Ui, Align::Left);
    const auto groove = kTrack.expanded (7, 5);
    g.setColour (metal (0xfff4f8f9).withAlpha (0.8f)); g.fillRoundedRectangle (groove.translated (0.0f, one), 9);
    g.setColour (metal (0xff6d8892)); g.fillRoundedRectangle (groove, 9);
    g.setColour (metal (0xff9db2b9)); g.fillRoundedRectangle (groove.reduced (one), 9);
    g.setColour (darkSkin() ? look().glassRim : modernSkin() ? look().box : Colour (0xff10222a));
    g.fillRect (px (kGroove));
    for (int i = 0; i <= 10; ++i)
    {
        const float tx = px.mid (kTrack.getX() + kTrack.getWidth() * 0.1f * (float) i);
        g.setColour (ink (0xff37515b));
        g.fillRect (Rect (tx - 0.5f * one, px (kTrack.getBottom() + 7.0f), one, i % 10 == 0 || i == juce::roundToInt (10.0f * spec (P::Aliasing).def) ? 5.0f : 3.0f));
    }
    const float under = kTrack.getBottom() + 17.0f;
    text (g, say ("0%  mais limpo", "0%  cleanest"), { kTrack.getX() - 6.0f, under }, 6.0f, ink (0xff1b3039), Face::Ui, Align::Left);
    const float usual = spec (P::Aliasing).def;
    text (g, String (juce::roundToInt (100.0f * usual)) + say ("%  padrão", "%  default"), { kTrack.getX() + kTrack.getWidth() * usual, under }, 6.0f, ink (0xff1b3039), Face::Ui);
    text (g, say ("100%  mais áspero", "100%  harshest"), { kTrack.getRight() + 6.0f, under }, 6.0f, ink (0xff1b3039), Face::Ui, Align::Right);
    label (g, say ("Ondas dos osciladores", "Oscillator waves"), 28, kWavesRow, 114);
    label (g, say ("Velocidade da tecla  >  volume", "Key velocity  >  volume"), 28, kVelocityRow, 116);
    label (g, say (">  panorama", ">  pan"), 200, kVelocityRow, 84);
    label (g, say ("Camadas do Osc 1", "Osc 1 layers"), 28, kLayersRow, 90);
    const String layers[] { say ("Triâng.", "Triangle"), say ("Serra", "Saw"), say ("Quadr.", "Square"), "Sub -1", "Sub -2" };
    for (int i = 0; i < es3::kNumLayers; ++i) text (g, layers[i], { kFields[2 + i].area.getCentreX(), kLayersRow - 11.5f }, 5.2f, ink (0xff3c5661), Face::Ui, Align::Centre, 0.0f, 42);
    const auto& transpose = kFields[std::size (kFields) - 1].area;
    label (g, say ("Transposição", "Transpose"), 28, transpose.getCentreY());
    label (g, say ("todas as notas, em semitons", "every note, in semitones"), transpose.getRight() + 8.0f, transpose.getCentreY());
    for (const auto& f : kFields) lcd (g, f.area);
    label (g, say ("Vozes soando", "Voices sounding"), 28, kVoices.getCentreY());
    lcd (g, kVoices);
    label (g, say ("Processador", "CPU"), 28, kLoad.getCentreY());
    lcd (g, kLoad);
    paragraph (g, say ("Guarda Aliasing, velocidade, transposição e número de vozes como o ponto de partida dos novos ES3 e do Init.",
                       "Keeps Aliasing, velocity, transpose and number of voices as the starting point of new ES3 instances and of Init."),
               { 28, 433, 304, 0 }, 6.0f, 11.6f, ink (0xff3c5661));

    // ---- aparencia
    card (g, kLooks, say ("Aparência, avisos e mouse", "Appearance, notices and mouse"));
    label (g, "Skin", 368, kSkinRow);
    label (g, "UI", 368, kFaceRow);
    label (g, say ("Barra superior", "Top bar"), 368, kBarRow, 76);
    label (g, say ("Idioma", "Language"), 368, kLanguageRow);
    label (g, say ("Tamanho (%)", "Size (%)"), 368, kSizeRow, 76);
    label (g, say ("Velocidade dos botões", "Knob speed"), 368, kSpeedRow, 114);

    // ---- pastas
    card (g, kFiles, say ("Presets e Digiwaves", "Presets and Digiwaves"));
    text (g, say ("Ou arraste arquivos, pastas e ZIPs para a janela do ES3.", "Or drag files, folders and ZIPs onto the ES3 window."), { 368, 430 }, 6.0f, ink (0xff3c5661), Face::Ui, Align::Left, 0.0f, 304);
    paragraph (g, say ("Ondas básicas: arquivos chamados sine, triangle, saw, square e pulse tomam o lugar das ondas do ES3 em todos os presets.",
                       "Basic waves: files called sine, triangle, saw, square and pulse take the place of the ES3 waves in every preset."),
               { 368, 438, 304, 0 }, 6.0f, 11.6f, ink (0xff3c5661));

    text (g, "ES3 " JucePlugin_VersionString, { 16, 484 }, 6.4f, ink (0xff1b3039), Face::UiBold, Align::Left);
    paragraph (g, say ("Projeto independente, gratuito e sem vínculo com a Apple. ES2 e Logic são marcas da Apple Inc. Licença GNU AGPL versão 3. As ondas nativas e os presets são do próprio ES3, e as telas são desenhadas por código.",
                       "Independent, free project, not affiliated with Apple. ES2 and Logic are trademarks of Apple Inc. GNU AGPL version 3 licence. The native waves and presets are ES3's own, and the screens are drawn by code."),
               { 72, 478, 600, 0 }, 6.0f, 11.6f, ink (0xff3c5661));
}

void AdvancedPage::drawOptions (Graphics& g)
{
    const auto clip = g.getClipBounds().toFloat();
    for (const auto& o : options)
    {
        if (! o.visible() || ! o.area.expanded (4.0f).intersects (clip)) continue;
        const bool lit = o.lit && o.lit();
        if (o.isLight)
        {
            const Point c (o.area.getX() + 6.0f, o.area.getCentreY());
            radio (g, c, lit);
            label (g, o.caption(), c.x + 10.0f, c.y);
        }
        else if (o.locked && o.locked())
        {
            bevelButton (g, o.area, {}, false, false);
            const float w = textWidth (o.caption(), 5.6f, Face::UiBold), left = o.area.getCentreX() - 0.5f * (w + 7.0f);
            const auto dim = ink (0xff0f171b).withMultipliedAlpha (0.5f);
            padlock (g, { left + 2.3f, o.area.getCentreY() }, dim);
            text (g, o.caption(), { left + 7.0f, o.area.getCentreY() }, 5.6f, dim, Face::UiBold, Align::Left);
        }
        else bevelButton (g, o.area, o.caption(), lit, ! o.enabled || o.enabled());
    }

    // ---- o que cada qualidade faz
    const char* about[3][2] = { { "Usa menos processador. Os agudos mais altos ficam um pouco menos limpos.", "Uses less CPU. The highest frequencies are slightly less clean." },
                                { "Equilibrado: o som completo do ES3 com pouco processador.", "Balanced: the full ES3 sound with little CPU." },
                                { "O mais limpo e detalhado. Usa cerca de uma vez e meia o processador do Default.", "The cleanest and most detailed. Uses about one and a half times the CPU of Default." } };
    const auto& line = about[(size_t) juce::jlimit (0, 2, (int) services.processor.quality())];
    text (g, say (line[0], line[1]), { 28, 128 }, 6.0f, ink (0xff3c5661), Face::Ui, Align::Left, 0.0f, 306);

    // ---- Aliasing, visores e vozes
    g.setColour (look().value);
    g.fillRect (Pixels (g) (kGroove.withWidth (kTrack.getWidth() * value (P::Aliasing))));
    sliderThumb (g, { kTrack.getX() + kTrack.getWidth() * value (P::Aliasing), kTrack.getCentreY() }, 7.0f);
    text (g, textOf (P::Aliasing), { 332, 163 }, 6.4f, ink (0xff10262f), Face::UiBold, Align::Right);
    for (const auto& f : kFields) text (g, textOf (f.param), f.area.getCentre(), 7.0f, col::lcdText(), Face::Lcd, Align::Centre, 0.0f, f.area.getWidth() - 3.0f);
    text (g, String (seen.voices), kVoices.getCentre(), 7.0f, col::lcdText(), Face::Lcd);
    if (seen.rate > 0) label (g, kiloHertz (seen.rate), kVoices.getRight() + 8.0f, kVoices.getCentreY(), kPanicLeft - kVoices.getRight() - 12.0f);
    text (g, String (seen.load) + "%", kLoad.getCentre(), 7.0f, col::lcdText(), Face::Lcd);

    // ---- o que a escolha das ondas esta fazendo
    const auto names = services.processor.digiwaveLibrary().basicNames();
    const auto waveLine = names.isEmpty() ? say ("Tocando as do ES3. A opção ES2 espera as ondas importadas.", "Playing the ES3 ones. The ES2 option waits for imported waves.")
                        : ! es2Waves()    ? say ("Tocando as do ES3 em todos os presets.", "Playing the ES3 ones in every preset.")
                                          : say ("Importadas: ", "Imported: ") + names.joinIntoString (", ") + (names.size() < es3::kNumBasicWaves ? say (". As outras são do ES3.", ". The others are ES3's.") : String ("."));
    text (g, waveLine, { 28, kWavesRow + 16.0f }, 6.0f, ink (0xff3c5661), Face::Ui, Align::Left, 0.0f, 304);

    // ---- pastas
    const auto presets = seen.presets == 0 ? say ("Seus presets: nenhum ainda", "Your presets: none yet") : say ("Seus presets: ", "Your presets: ") + String (seen.presets);
    label (g, presets, 368, 354, 304);
    const auto waves = seen.es2 ? say ("Digiwaves do ES2 importadas: são as padrão  (", "ES2 Digiwaves imported: they are the default ones  (") + String (seen.waves) + ")"
                     : seen.waves > 0 ? say ("Digiwaves importadas: ", "Imported Digiwaves: ") + String (seen.waves)
                                      : say ("Digiwaves: só as nativas do ES3", "Digiwaves: only the native ES3 ones");
    label (g, waves, 368, 392, 304);
}

} // namespace ui
