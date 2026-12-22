#include "Advanced.h"

#include "Commands.h"
#include "plugin/UserFolder.h"

namespace ui
{

namespace P = es3::P;
using es3::Quality;

namespace
{
// ---- os quatro quadros da pagina
const Rect kSound { 14, 54, 332, 246 }, kLooks { 354, 54, 332, 246 }, kMouse { 14, 310, 332, 160 }, kFiles { 354, 310, 332, 160 };
const Rect kTrack { 32, 187, 296, 8 }, kTranspose { 122, 230, 44, 11 }, kVoices { 122, 250, 44, 11 }, kLoad { 122, 270, 44, 11 };
const Rect kGroove = kTrack.withSizeKeepingCentre (kTrack.getWidth(), 2.0f);       // a linha do trilho

int countWaves (const DigiwaveLibrary::Folder& f)
{
    int n = (int) f.waves.size();
    for (const auto& s : f.folders) n += countWaves (s);
    return n;
}

void card (Graphics& g, Rect r, const String& title)
{
    const Pixels px (g);
    const auto area = px (r);
    const float one = px.line (1.0f);
    g.setColour (metal (0xfff6f9fa).withAlpha (0.8f));
    g.fillRoundedRectangle (area.translated (0.0f, one), 6.0f);
    g.setColour (metal (0xff7b969f));
    g.fillRoundedRectangle (area, 6.0f);
    juce::ColourGradient fill (metal (0xffc9d5d9), 0, area.getY(), metal (0xffb1c1c7), 0, area.getBottom(), false);
    g.setGradientFill (fill);
    g.fillRoundedRectangle (area.reduced (one), 6.0f - one);
    text (g, title, { r.getX() + 14.0f, r.getY() + 14.0f }, 9.0f, ink (0xff10262f), Face::Heavy, Align::Left);
    g.setColour (metal (0xff7b969f));
    g.fillRect (px (Rect (r.getX() + 14.0f, r.getY() + 23.0f, r.getWidth() - 28.0f, one)));
}

void label (Graphics& g, const String& s, float x, float y, float room = 0.0f) { text (g, s, { x, y }, 6.4f, ink (0xff1b3039), Face::Vector, Align::Left, 0.0f, room); }
}

// ==================================================================== opcoes
template <typename E>
void AdvancedPage::choice (int tipKey, Rect area, std::function<String()> caption, E Settings::Values::* field, E value)
{
    options.push_back ({ tipKey, area, false, std::move (caption), [this, field, value] { return services.prefs.*field == value; },
                         [this, field, value] { services.settings->change ([=] (Settings::Values& v) { v.*field = value; }); } });
}

void AdvancedPage::light (int tipKey, Point c, std::function<String()> caption, bool Settings::Values::* field)
{
    options.push_back ({ tipKey, { c.x - 6.0f, c.y - 6.0f, 262.0f, 12.0f }, true, std::move (caption), [this, field] { return services.prefs.*field; },
                         [this, field] { services.settings->change ([=] (Settings::Values& v) { v.*field = ! (v.*field); }); } });
}

void AdvancedPage::button (int tipKey, Rect area, std::function<String()> caption, std::function<void()> action)
{
    options.push_back ({ tipKey, area, false, std::move (caption), {}, std::move (action) });
}

AdvancedPage::AdvancedPage (Services& s) : ParamControl (s, { 0, 0, kWidth, kHeight }, -1)
{
    addAndMakeVisible (backdrop);
    backdrop.setBounds (getLocalBounds());
    watch (P::Aliasing);
    watch (P::Transpose);
    using V = Settings::Values;
    auto& commands = services.commands();

    // ---- som. A qualidade e deste ES3 (fica no projeto) e tambem passa a ser a das janelas novas
    const std::pair<Quality, const char*> qualities[] { { Quality::Draft, "Draft" }, { Quality::Default, "Default" }, { Quality::HQ, "HQ" } };
    for (int i = 0; i < 3; ++i)
        options.push_back ({ tip::Quality, { 28.0f + 104.0f * (float) i, 98, 96, 16 }, false, [name = qualities[i].second] { return String (name); },
                             [this, q = qualities[i].first] { return services.processor.quality() == q; },
                             [this, q = qualities[i].first] { services.processor.setQuality (q); services.settings->change ([q] (V& v) { v.quality = q; }); } });
    light (tip::HqOffline, { 34, 150 }, [] { return say ("Exportar a música sempre em HQ", "Always export the song in HQ"); }, &V::hqOffline);
    button (tip::Panic, { 232, 268, 100, 15 }, [] { return say ("Silenciar tudo", "All notes off"); }, [this] { services.processor.silence(); });

    // ---- aparencia
    using Skin = Settings::Skin; using Bar = Settings::TopBar; using Lang = Settings::LanguageChoice;
    const float x = 448.0f, w = 72.0f, step = 76.0f;
    choice (tip::Skin,     { x, 88, w, 15 },             [] { return say ("Clássica", "Classic"); },   &V::skin, Skin::Classic);
    choice (tip::Skin,     { x + step, 88, w, 15 },      [] { return say ("Escura", "Dark"); },        &V::skin, Skin::Dark);
    choice (tip::TopBar,   { x, 109, w, 15 },            [] { return say ("Clássica", "Classic"); },   &V::topBar, Bar::Classic);
    choice (tip::TopBar,   { x + step, 109, w, 15 },     [] { return say ("Moderna", "Modern"); },     &V::topBar, Bar::Modern);
    choice (tip::Language, { x, 130, w, 15 },            [] { return say ("Automático", "Automatic"); }, &V::language, Lang::Automatic);
    choice (tip::Language, { x + step, 130, w, 15 },     [] { return utf8 ("Português"); },            &V::language, Lang::Portuguese);
    choice (tip::Language, { x + 2 * step, 130, w, 15 }, [] { return String ("English"); },            &V::language, Lang::English);
    for (int i = 0; i < (int) std::size (Commands::kSizes); ++i)
        options.push_back ({ tip::View, { 368.0f + 38.3f * (float) i, 172, 35, 15 }, false, [i] { return String (Commands::kSizes[i]) + "%"; },
                             [&commands, i] { return commands.currentSize() == Commands::kSizes[i]; }, [this, i] { services.requestScale ((float) Commands::kSizes[i] / 100.0f); } });
    light (tip::TipWindow, { 374, 206 }, [] { return say ("Janela de ajuda ao parar o mouse sobre um controle", "Help window when the mouse rests on a control"); }, &V::tips);
    light (tip::Animations, { 374, 224 }, [] { return say ("Animações dos filtros e dos osciladores", "Filter and oscillator animations"); }, &V::animations);

    // ---- mouse
    light (tip::Wheel, { 34, 346 }, [] { return say ("A roda do mouse altera os controles", "The mouse wheel changes the controls"); }, &V::wheel);
    choice (tip::KnobSpeed, { 148, 360, 56, 15 }, [] { return say ("Lenta", "Slow"); },   &V::knobSpeed, 0);
    choice (tip::KnobSpeed, { 208, 360, 56, 15 }, [] { return say ("Normal", "Normal"); }, &V::knobSpeed, 1);
    choice (tip::KnobSpeed, { 268, 360, 56, 15 }, [] { return say ("Rápida", "Fast"); },  &V::knobSpeed, 2);

    // ---- pastas
    using What = Commands::What;
    const float third = 96.0f, gap = 8.0f, left = 368.0f;
    auto folderRow = [&] (int tipKey, float y, What what, juce::File (*folder)())
    {
        button (tipKey, { left, y, third, 15 }, [] { return say ("Importar pasta…", "Import folder…"); }, [&commands, what] { commands.bringIn (what, true); });
        button (tipKey, { left + third + gap, y, third, 15 }, [] { return say ("Importar arquivos…", "Import files…"); }, [&commands, what] { commands.bringIn (what, false); });
        button (tipKey, { left + 2 * (third + gap), y, third, 15 }, [] { return say ("Mostrar a pasta", "Show the folder"); }, [&commands, folder] { commands.showFolder (folder()); });
    };
    folderRow (tip::Presets, 362, What::Presets, userfolder::presets);
    folderRow (tip::Digiwaves, 418, What::Digiwaves, userfolder::digiwaves);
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
    s.presets = (int) std::count_if (processor.presets().entries().begin(), processor.presets().entries().end(), [] (const auto& e) { return ! e.factory; });
    s.waves = seen.waves;
    s.es2 = seen.es2;
    if (const int r = processor.digiwaveLibrary().revision(); r != waveRevision)
    {
        waveRevision = r;
        s.waves = countWaves (processor.digiwaveLibrary().tree());
        s.es2 = processor.digiwaveLibrary().hasEs2();
    }
    if (s == seen) return;
    seen = s;
    repaint();
}

// ==================================================================== mouse
int AdvancedPage::paramAt (Point p) const
{
    if (kTrack.expanded (8, 10).contains (p)) return P::Aliasing;
    return kTranspose.contains (p) ? (int) P::Transpose : -1;
}

float AdvancedPage::travel (int p) const { return p == P::Aliasing ? kTrack.getWidth() : 160.0f; }
Rect AdvancedPage::menuArea (int p) const { return p == P::Transpose ? kTranspose : kTrack; }

int AdvancedPage::tipAt (Point p) const
{
    for (const auto& o : options) if (o.area.contains (p)) return o.tipKey;
    if (Rect (28, kVoices.getY(), 190, 12).contains (p)) return tip::Voices;
    return Rect (28, kLoad.getY(), 190, 12).contains (p) ? (int) tip::Load : paramAt (p);
}

void AdvancedPage::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    if (! e.mods.isPopupMenu())
    {
        for (const auto& o : options)
            if (o.area.contains (p)) { const auto action = o.action; action(); return; }          // a acao pode redesenhar tudo
        if (paramAt (p) == P::Aliasing)                                                            // o clique leva o botao; arrastar continua dali
            setOnce (P::Aliasing, juce::jlimit (0.0f, 1.0f, (p.x - kTrack.getX()) / kTrack.getWidth()));
    }
    ParamControl::mouseDown (e);
    refresh();
}

void AdvancedPage::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int p = paramAt (at (e));
    if (p == P::Transpose) typeValue (p, kTranspose); else ParamControl::mouseDoubleClick (e);
}

// ==================================================================== desenho
void AdvancedPage::drawBackdrop (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const Rect page (0, kHeader, kWidth, kHeight - kHeader);
    g.setGradientFill (juce::ColourGradient (metal (0xffc3cfd3), 0, page.getY(), metal (0xff8ea5ad), 0, page.getBottom(), false));
    g.fillRect (Rect (0, 0, kWidth, kHeight));
    brushed (g, page, darkSkin() ? 0.03f : 0.05f, 47);

    // ---- som
    card (g, kSound, say ("Som", "Sound"));
    label (g, say ("Qualidade", "Quality"), 28, 88);
    label (g, "Aliasing", 28, 170);
    text (g, say ("os agudos \"dobrados\" dos osciladores digitais", "the folded highs of the digital oscillators"), { 68, 170 }, 6.0f, ink (0xff4a626c), Face::Vector, Align::Left);
    const auto groove = kTrack.expanded (7, 5);
    g.setColour (metal (0xfff4f8f9).withAlpha (0.8f)); g.fillRoundedRectangle (groove.translated (0.0f, one), 9);
    g.setColour (metal (0xff6d8892)); g.fillRoundedRectangle (groove, 9);
    g.setColour (metal (0xff9db2b9)); g.fillRoundedRectangle (groove.reduced (one), 9);
    g.setColour (darkSkin() ? look().glassRim : Colour (0xff10222a));
    g.fillRect (px (kGroove));
    for (int i = 0; i <= 10; ++i)
    {
        const float tx = px.mid (kTrack.getX() + kTrack.getWidth() * 0.1f * (float) i);
        g.setColour (ink (0xff37515b));
        g.fillRect (Rect (tx - 0.5f * one, px (kTrack.getBottom() + 7.0f), one, i % 5 == 0 ? 5.0f : 3.0f));
    }
    const float under = kTrack.getBottom() + 18.0f;
    text (g, say ("0%  mais limpo", "0%  cleanest"), { kTrack.getX() - 6.0f, under }, 6.0f, ink (0xff1b3039), Face::Vector, Align::Left);
    text (g, say ("50%  ES2 (padrão)", "50%  ES2 (default)"), { kTrack.getCentreX(), under }, 6.0f, ink (0xff1b3039), Face::Vector);
    text (g, say ("100%  mais áspero", "100%  harshest"), { kTrack.getRight() + 6.0f, under }, 6.0f, ink (0xff1b3039), Face::Vector, Align::Right);
    label (g, say ("Transposição", "Transpose"), 28, kTranspose.getCentreY());
    label (g, say ("todas as notas, em semitons", "every note, in semitones"), kTranspose.getRight() + 8.0f, kTranspose.getCentreY());
    lcd (g, kTranspose);
    label (g, say ("Vozes soando", "Voices sounding"), 28, kVoices.getCentreY());
    lcd (g, kVoices);
    label (g, say ("Processador", "CPU"), 28, kLoad.getCentreY());
    lcd (g, kLoad);

    // ---- aparencia
    card (g, kLooks, say ("Aparência", "Appearance"));
    label (g, "Skin", 368, 95.5f);
    label (g, say ("Barra superior", "Top bar"), 368, 116.5f);
    label (g, say ("Idioma", "Language"), 368, 137.5f);
    label (g, say ("Tamanho da janela", "Window size"), 368, 162);
    paragraph (g, say ("Você também pode arrastar o canto inferior direito da janela. O idioma muda os menus, os ajustes e as mensagens; o painel do sintetizador continua como no original.",
                       "You can also drag the bottom right corner of the window. The language changes the menus, settings and messages; the synthesizer panel stays as in the original."),
               { 368, 236, 304, 0 }, 6.0f, 11.6f, ink (0xff3c5661));

    // ---- mouse
    card (g, kMouse, "Mouse");
    label (g, say ("Velocidade dos botões", "Knob speed"), 28, 367.5f);
    paragraph (g, say ("Arraste para cima ou para baixo. Shift: ajuste fino. Duplo clique: valor padrão; nos visores, digita o valor. Botão direito: digitar, copiar e colar.\n"
                       "Vector: Shift + clique cria um ponto, Alt + clique apaga. A tarja de cima escolhe a sustentação (S); a de baixo, o início do loop (L).",
                       "Drag up or down. Shift: fine control. Double-click: default value; on the displays, type the value. Right-click: type, copy and paste.\n"
                       "Vector: Shift + click adds a point, Alt + click deletes it. The upper strip sets the sustain (S); the lower one, the loop start (L)."),
               { 28, 384, 304, 0 }, 6.0f, 11.6f, ink (0xff3c5661));

    // ---- pastas
    card (g, kFiles, say ("Presets e Digiwaves", "Presets and Digiwaves"));
    text (g, say ("Ou arraste arquivos, pastas e ZIPs para a janela do ES3.", "Or drag files, folders and ZIPs onto the ES3 window."), { 368, 448 }, 6.0f, ink (0xff3c5661), Face::Vector, Align::Left, 0.0f, 304);

    text (g, "ES3 " JucePlugin_VersionString, { 16, 484 }, 6.4f, ink (0xff1b3039), Face::VectorBold, Align::Left);
    paragraph (g, say ("Projeto independente, gratuito e sem vínculo com a Apple. ES2 e Logic são marcas da Apple Inc. Licença GNU AGPL versão 3. As ondas nativas, os presets e os desenhos são próprios do ES3.",
                       "Independent, free project, not affiliated with Apple. ES2 and Logic are trademarks of Apple Inc. GNU AGPL version 3 licence. The native waves, presets and drawings are ES3's own."),
               { 72, 478, 600, 0 }, 6.0f, 11.6f, ink (0xff3c5661));
}

void AdvancedPage::drawOptions (Graphics& g)
{
    const auto clip = g.getClipBounds().toFloat();
    for (const auto& o : options)
    {
        if (! o.area.expanded (4.0f).intersects (clip)) continue;
        const bool lit = o.lit && o.lit();
        if (o.isLight)
        {
            const Point c (o.area.getX() + 6.0f, o.area.getCentreY());
            radio (g, c, lit);
            label (g, o.caption(), c.x + 10.0f, c.y);
        }
        else bevelButton (g, o.area, o.caption(), lit);
    }

    // ---- o que cada qualidade faz
    const char* about[3][2] = { { "Usa menos processador. Os agudos mais altos ficam um pouco menos limpos.", "Uses less CPU. The highest frequencies are slightly less clean." },
                                { "Equilibrado: o som completo do ES3 com pouco processador.", "Balanced: the full ES3 sound with little CPU." },
                                { "O mais limpo e detalhado. Usa cerca de uma vez e meia o processador do Default.", "The cleanest and most detailed. Uses about one and a half times the CPU of Default." } };
    const auto& line = about[(size_t) juce::jlimit (0, 2, (int) services.processor.quality())];
    text (g, say (line[0], line[1]), { 28, 128 }, 6.0f, ink (0xff3c5661), Face::Vector, Align::Left, 0.0f, 306);

    // ---- Aliasing, transposicao e vozes
    g.setColour (look().value);
    g.fillRect (Pixels (g) (kGroove.withWidth (kTrack.getWidth() * value (P::Aliasing))));
    sliderThumb (g, { kTrack.getX() + kTrack.getWidth() * value (P::Aliasing), kTrack.getCentreY() }, 7.0f);
    text (g, textOf (P::Aliasing), { 332, 170 }, 6.4f, ink (0xff10262f), Face::VectorBold, Align::Right);
    text (g, textOf (P::Transpose), kTranspose.getCentre(), 7.0f, col::lcdText, Face::Lcd, Align::Centre, 0.0f, kTranspose.getWidth() - 3.0f);
    text (g, String (seen.voices), kVoices.getCentre(), 7.0f, col::lcdText, Face::Lcd);
    if (seen.rate > 0) label (g, String (seen.rate) + " Hz", kVoices.getRight() + 8.0f, kVoices.getCentreY());
    text (g, String (seen.load) + "%", kLoad.getCentre(), 7.0f, col::lcdText, Face::Lcd);

    // ---- pastas
    const auto presets = seen.presets == 0 ? say ("Seus presets: nenhum ainda", "Your presets: none yet") : say ("Seus presets: ", "Your presets: ") + String (seen.presets);
    label (g, presets, 368, 351, 304);
    const auto waves = seen.es2 ? say ("Digiwaves do ES2 importadas: são as ondas padrão  (", "ES2 Digiwaves imported: they are the default waves  (") + String (seen.waves) + ")"
                     : seen.waves > 0 ? say ("Digiwaves importadas: ", "Imported Digiwaves: ") + String (seen.waves)
                                      : say ("Digiwaves: só as nativas do ES3", "Digiwaves: only the native ES3 ones");
    label (g, waves, 368, 407, 304);
}

} // namespace ui
