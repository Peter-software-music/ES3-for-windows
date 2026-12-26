#include "Welcome.h"

#include "Commands.h"
#include "plugin/UpdateNotice.h"

namespace ui
{

namespace
{
Rect glassOf (WelcomePage::View v) { return { 14, 14, 672, v == WelcomePage::View::Steps ? 190.0f : 104.0f }; }
const Rect kNews { 14, 130, 672, 264 }, kNewsText { 30, 162, 628, 226 }, kNewsBar { 668, 166, 8, 218 };
constexpr float kStepWidth = 216.0f, kStepTop = 216.0f, kStepHeight = 178.0f;
Rect step (int i) { return { 14.0f + (kStepWidth + 12.0f) * (float) i, kStepTop, kStepWidth, kStepHeight }; }
const Rect kChoices { 14, 406, 444, 94 }, kStart { 470, 406, 216, 94 };

String numbered (int i, const String& s) { return String (i) + ".  " + s; }

// Uma onda atravessando o vidro, com o brilho de um osciloscopio
void trace (Graphics& g, Rect glass, float y, float height, float cycles, Colour colour, float (*wave) (float))
{
    juce::Path p;
    const int points = 420;
    for (int i = 0; i <= points; ++i)
    {
        const float x = (float) i / (float) points;
        const float v = wave (x * cycles - std::floor (x * cycles)) * std::sin (juce::MathConstants<float>::pi * x);           // some nas duas pontas
        const Point at (glass.getX() + glass.getWidth() * x, y - height * v);
        if (i == 0) p.startNewSubPath (at); else p.lineTo (at);
    }
    g.setColour (colour.withMultipliedAlpha (0.07f));
    g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (colour.withMultipliedAlpha (0.30f));
    g.strokePath (p, juce::PathStrokeType (1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
}

WelcomePage::WelcomePage (Services& s, std::function<void (Next)> whenClosed)
    : services (s), closed (std::move (whenClosed)), sheet (kNewsText, kNewsBar, 150.0f, [this] { grabKeyboardFocus(); })
{
    setVisible (false);
    setWantsKeyboardFocus (true);
    addAndMakeVisible (backdrop);
    addChildComponent (sheet);

    using V = Settings::Values;
    auto button = [this] (Rect area, std::function<String()> caption, Next next, std::optional<View> only = View::Steps) { options.push_back ({ area, std::move (caption), {}, [this, next] { closed (next); }, only }); };
    auto below = [] (int i) { return step (i).withTrimmedLeft (14.0f).withTrimmedRight (14.0f).withTrimmedTop (kStepHeight - 31.0f).withHeight (18.0f); };
    button (kStart.reduced (16.0f, 0.0f).withTrimmedTop (14.0f).withHeight (34.0f), [] { return say ("Começar a tocar", "Start playing"); }, Next::Play, {});
    button (below (0), [] { return say ("Ver os presets", "See the presets"); }, Next::Presets);
    button (below (1), [] { return say ("Abrir a ajuda", "Open the help"); }, Next::Help);
    button (below (2), [] { return say ("Importar", "Import"); }, Next::Import);

    auto choice = [this] (int row, int column, int columns, std::function<String()> caption, auto V::* field, auto value)
    {
        const float width = (300.0f - 6.0f * (float) (columns - 1)) / (float) columns;
        options.push_back ({ { 144.0f + (width + 6.0f) * (float) column, 415.0f + 27.0f * (float) row, width, 18.0f }, std::move (caption),
                             [this, field, value] { return services.prefs.*field == value; },
                             [this, field, value] { services.settings->change ([&] (V& v) { v.*field = value; }); } });
    };
    using L = Settings::LanguageChoice;
    choice (0, 0, 3, [] { return say ("Automático", "Automatic"); }, &V::language, L::Automatic);
    choice (0, 1, 3, [] { return utf8 ("Português"); }, &V::language, L::Portuguese);
    choice (0, 2, 3, [] { return String ("English"); }, &V::language, L::English);
    choice (1, 0, 3, [] { return say ("Clássica", "Classic"); }, &V::skin, Settings::Skin::Classic);
    choice (1, 1, 3, [] { return say ("Escura", "Dark"); }, &V::skin, Settings::Skin::Dark);
    choice (1, 2, 3, [] { return say ("Moderna", "Modern"); }, &V::skin, Settings::Skin::Modern);
    choice (2, 0, 2, [] { return say ("Clássica", "Classic"); }, &V::topBar, Settings::TopBar::Classic);
    choice (2, 1, 2, [] { return say ("Moderna", "Modern"); }, &V::topBar, Settings::TopBar::Modern);

    options.push_back ({ kStart.reduced (16.0f, 0.0f).withTrimmedTop (60.0f).withHeight (18.0f), [this] { return current == View::Steps ? say ("O que mudou", "What changed") : say ("Primeiros passos", "Getting started"); }, {},
                         [this] { show (current == View::Steps ? View::Changes : View::Steps); } });
    options.push_back ({ { kNews.getRight() - 122.0f, kNews.getY() + 7.0f, 108.0f, 15.0f }, [] { return say ("Todas as versões", "All versions"); }, {},
                         [this] { services.commands().openPage (String (UpdateNotice::kProjectPage) + "/releases"); }, View::Changes });
}

void WelcomePage::open (View v)
{
    setVisible (true);
    show (v);
    if (isShowing()) grabKeyboardFocus();
}

void WelcomePage::show (View v)
{
    current = v;
    hover = -1;
    redraw();
}

void WelcomePage::redraw()
{
    list = changes();
    sheet.show (&list);
    sheet.setVisible (current == View::Changes);
    backdrop.redraw();
    repaint();
}

int WelcomePage::optionAt (Point p) const
{
    for (int i = 0; i < (int) options.size(); ++i) if (here (options[(size_t) i]) && options[(size_t) i].area.contains (p)) return i;
    return -1;
}

void WelcomePage::mouseDown (const juce::MouseEvent& e)
{
    if (const int i = optionAt (e.position); i >= 0) { const auto action = options[(size_t) i].action; action(); }
}

void WelcomePage::mouseMove (const juce::MouseEvent& e) { if (const int i = optionAt (e.position); i != hover) { hover = i; repaint(); } }

bool WelcomePage::keyPressed (const juce::KeyPress& k)
{
    if (current == View::Changes && sheet.scrollKey (k)) return true;
    if (k != juce::KeyPress::escapeKey && k != juce::KeyPress::returnKey) return false;
    closed (Next::Play);
    return true;
}

void WelcomePage::paintBackdrop (Graphics& g)
{
    const Pixels px (g);
    const auto& skin = look();
    const Rect page (0, 0, kWidth, kHeight);
    g.setGradientFill (juce::ColourGradient (metal (0xffc3cfd3), 0, 0, metal (0xff8ea5ad), 0, page.getBottom(), false));
    g.fillRect (page);
    brushed (g, page, darkSkin() ? 0.03f : 0.05f, 53);

    // ---- o vidro, com as ondas do ES3 passando por tras do disco
    const bool steps = current == View::Steps;
    const auto glass = px (glassOf (current));
    g.setColour (skin.glassRim);
    g.fillRoundedRectangle (glass.expanded (px.line (1.0f)).translated (0.0f, px.line (0.7f)), 9.0f);
    juce::ColourGradient fill (skin.glassTop, 0, glass.getY(), skin.glassLow, 0, glass.getBottom(), false);
    fill.addColour (0.5, skin.glassMid);
    g.setGradientFill (fill);
    g.fillRoundedRectangle (glass, 8.0f);
    {
        const Graphics::ScopedSaveState state (g);
        juce::Path shape;
        shape.addRoundedRectangle (glass, 8.0f);
        g.reduceClipRegion (shape);
        const float low = steps ? 50.0f : 27.0f, tall = steps ? 1.0f : 0.6f, first = steps ? 60.0f : 39.0f;           // as tres ondas cabem no vidro
        trace (g, glass, first, 30.0f * tall, 5.0f, skin.glyph, [] (float x) { return std::sin (juce::MathConstants<float>::twoPi * x); });
        trace (g, glass, first + low, 34.0f * tall, 7.0f, skin.lit, [] (float x) { return 1.0f - 2.0f * x; });
        trace (g, glass, first + 2.0f * low, 26.0f * tall, 9.0f, skin.glyph, [] (float x) { return 0.55f * std::sin (juce::MathConstants<float>::twoPi * x) + 0.3f * std::sin (3.0f * juce::MathConstants<float>::twoPi * x + 0.8f) + 0.2f * std::sin (7.0f * juce::MathConstants<float>::twoPi * x); });
    }
    g.setColour (skin.glassEdge);
    g.drawRoundedRectangle (glass.reduced (0.5f * px.line (1.0f)), 8.0f, px.line (1.0f));
    const Point disc = steps ? Point (112.0f, 109.0f) : Point (76.0f, 66.0f);
    const float radius = steps ? 72.0f : 38.0f;
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (Rect (2.0f * radius + 12.0f, 2.0f * radius + 12.0f).withCentre (disc.translated (2.0f, 2.0f)));
    discLogo (g, disc, radius);
    if (steps) paintSteps (g); else paintChanges (g);

    // ---- primeiras escolhas
    raisedPlate (g, kChoices, 6.0f);
    raisedPlate (g, kStart, 6.0f);
    const String rows[] { say ("Idioma", "Language"), "Skin", say ("Barra superior", "Top bar") };
    for (int i = 0; i < 3; ++i) text (g, rows[i], { 28.0f, 424.0f + 27.0f * (float) i }, 6.8f, ink (0xff10262f), Face::UiBold, Align::Left);
}

void WelcomePage::paintChanges (Graphics& g)
{
    const Colour title (darkSkin() ? 0xff10262f : 0xfff2f7f8);
    text (g, say ("Bem-vindo ao ES3 ", "Welcome to ES3 ") + JucePlugin_VersionString, { 134, 46 }, 17.0f, title, Face::Heavy, Align::Left);
    paragraph (g, say ("Veja o que mudou nesta versão. Seus presets, suas pastas, suas Digiwaves e seus ajustes continuam como você deixou.",
                       "See what changed in this version. Your presets, folders, Digiwaves and settings are still as you left them."),
               { 134, 68, 530, 0 }, 7.2f, 14.6f, title);
    card (g, kNews, say ("O que mudou", "What changed"));
}

void WelcomePage::paintSteps (Graphics& g)
{
    const Colour title (darkSkin() ? 0xff10262f : 0xfff2f7f8), soft (darkSkin() ? 0xff2c4854 : 0xffc9d8dd);        // na skin escura, o vidro e claro
    text (g, say ("Bem-vindo ao ES3", "Welcome to ES3"), { 214, 56 }, 19.0f, title, Face::Heavy, Align::Left);
    text (g, JucePlugin_VersionString, { 672, 28 }, 6.4f, soft, Face::UiBold, Align::Right);
    paragraph (g, say ("Três osciladores, dois filtros, três envelopes, dois LFOs e um envelope vetorial, no espírito do ES2 clássico. Ele é gratuito, livre e feito por duas pessoas que gostam desse som.",
                       "Three oscillators, two filters, three envelopes, two LFOs and a vector envelope, in the spirit of the classic ES2. It is free, open and made by two people who love that sound."),
               { 214, 82, 448, 0 }, 7.2f, 14.6f, title);
    paragraph (g, say ("Tudo o que você escolher aqui pode ser mudado depois em Avançado, na barra superior.", "Everything you choose here can be changed later in Advanced, in the top bar."),
               { 214, 158, 448, 0 }, 6.4f, 12.4f, soft);

    // ---- tres jeitos de comecar
    const std::pair<String, String> steps[] {
        { say ("Escolha um som", "Choose a sound"), say ("São 125 presets de fábrica em duas pastas: uma mostra cada recurso do ES3, a outra traz sons para pop, eurodance e trance. O nome do preset, na barra superior, abre a lista.",
                                                        "There are 125 factory presets in two folders: one shows each feature of ES3, the other has sounds for pop, eurodance and trance. The preset name, in the top bar, opens the list.") },
        { say ("Mexa sem medo", "Turn everything"), say ("Pare o mouse sobre um controle para saber o que ele faz. Duplo clique volta ao valor padrão. Os macros, na faixa de baixo, mudam o som inteiro com um só botão.",
                                                        "Rest the mouse on a control to learn what it does. Double-click returns to the default. The macros, in the bottom strip, change the whole sound with a single knob.") },
        { say ("Traga os seus sons", "Bring your sounds"), say ("O ES3 abre presets .pst salvos no Logic e aceita as suas Digiwaves em WAV ou AIFF. Basta arrastar arquivos, pastas ou um ZIP para a janela.",
                                                               "ES3 opens .pst presets saved in Logic and accepts your own Digiwaves as WAV or AIFF. Just drag files, folders or a ZIP onto the window.") }
    };
    for (int i = 0; i < 3; ++i)
    {
        const auto r = step (i);
        card (g, r, numbered (i + 1, steps[i].first));
        paragraph (g, steps[i].second, { r.getX() + 14.0f, r.getY() + 34.0f, r.getWidth() - 28.0f, 0 }, 6.6f, 13.2f, ink (0xff24404b));
    }
}

void WelcomePage::paintOverChildren (Graphics& g)
{
    for (int i = 0; i < (int) options.size(); ++i)
    {
        const auto& o = options[(size_t) i];
        if (! here (o)) continue;
        bevelButton (g, o.area, o.caption(), o.lit ? o.lit() : (i == 0 || i == hover));
    }
}

} // namespace ui
