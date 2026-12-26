// A interface real, testada sem abrir janelas: mouse simulado sobre os controles e imagens comparadas.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstring>
#include <set>
#include <thread>

#include "PluginTestTools.h"
#include "ui/Editor.h"

namespace P = es3::P;
namespace place = ui::place;
using Catch::Approx;
using juce::File;
using juce::ModifierKeys;
using ui::Point;
using ui::Rect;
using Bar = ui::Header;
using namespace es3::test;

namespace
{
const ModifierKeys kLeft { ModifierKeys::leftButtonModifier };
const ModifierKeys kRight { ModifierKeys::rightButtonModifier };
const ModifierKeys kShift { ModifierKeys::leftButtonModifier | ModifierKeys::shiftModifier };
const ModifierKeys kAlt { ModifierKeys::leftButtonModifier | ModifierKeys::altModifier };

struct Window
{
    ES3Processor processor;
    std::unique_ptr<ES3Editor> editor;
    std::function<int (const juce::PopupMenu&)> answer = [] (const juce::PopupMenu&) { return 0; };     // qual item "clicar"
    juce::Array<File> files;                        // o que a janela de arquivos do sistema devolve
    File suggested, shown;                          // o nome que ela sugere; a pasta que seria mostrada
    int menus = 0;
    juce::StringArray messages;
    juce::String lastText, page;                    // page: a pagina da internet que seria aberta

    Window() { open(); }

    void open()
    {
        editor.reset();
        auto s = processor.uiState();
        s.scale = 1.0f;
        processor.setUiState (s);
        editor.reset (dynamic_cast<ES3Editor*> (processor.createEditor()));
        REQUIRE (editor != nullptr);
        panel().onMenu = [this] (const juce::PopupMenu& m, std::function<void (int)> chosen) { ++menus; chosen (answer (m)); };
        panel().onMessage = [this] (const juce::String& title, const juce::String& text) { messages.add (title); lastText = text; };
        commands().onChoose = [this] (const juce::String&, const File& f) { suggested = f; return files; };
        commands().onShowFolder = [this] (const File& f) { shown = f; };
        commands().onOpenPage = [this] (const juce::String& address) { page = address; };
    }

    ui::Panel& panel()       { return editor->getPanel(); }
    ui::Commands& commands() { return panel().commands(); }
    ui::Dialog& dialog()     { return panel().dialog(); }
    float value (int p) const { return processor.param (p).get(); }

    static juce::MouseEvent event (juce::Component& c, Point p, ModifierKeys mods, Point down, int clicks, bool dragged)
    {
        const auto now = juce::Time::getCurrentTime();
        return { juce::Desktop::getInstance().getMainMouseSource(), p, mods, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &c, &c, now, down, now, clicks, dragged };
    }
    juce::Component* under (Point p)
    {
        auto* c = panel().getComponentAt (p.roundToInt());
        return c == &panel() ? nullptr : c;
    }
    Point originOf (juce::Component& c) { return panel().getLocalPoint (&c, Point()); }

    // ---- um gesto, passo a passo. As posicoes sao sempre do painel
    struct { juce::Component::SafePointer<juce::Component> where; Point origin, down, now; ModifierKeys mods; bool moved = false; } held;
    void press (Point p, ModifierKeys mods = kLeft)
    {
        held.where = under (p);
        if (held.where == nullptr) return;
        held.origin = originOf (*held.where);
        held.down = held.now = p - held.origin;
        held.mods = mods;
        held.moved = false;
        held.where->mouseDown (event (*held.where, held.down, mods, held.down, 1, false));
    }
    void pull (Point p)
    {
        if (held.where == nullptr) return;
        held.now = p - held.origin;
        held.moved = true;
        held.where->mouseDrag (event (*held.where, held.now, held.mods, held.down, 1, true));
    }
    void letGo()
    {
        if (held.where != nullptr) held.where->mouseUp (event (*held.where, held.now, held.mods, held.down, 1, held.moved));
        held.where = nullptr;
    }
    void drag (Point from, Point to, ModifierKeys mods = kLeft)
    {
        press (from, mods);
        if (from != to) { pull ((from + to) * 0.5f); pull (to); }
        letGo();
    }
    void click (Point p, ModifierKeys mods = kLeft)    { drag (p, p, mods); }
    void click (Bar::Button b)                         { const auto r = panel().topBar().areaOf (b); REQUIRE_FALSE (r.isEmpty()); click (r.getCentre()); }
    void choose (Bar::Button b, int item)              { answer = [item] (const juce::PopupMenu&) { return item; }; click (b); }
    void clickArrow (Bar::Button b, int arrow)         { const auto r = panel().topBar().arrowOf (b, arrow); REQUIRE_FALSE (r.isEmpty()); click (r.getCentre()); }
    void strip (bool midi, bool only = false)
    {
        auto s = processor.uiState();
        s.midiStrip = midi;
        s.macroOnly = only;
        processor.setUiState (s);
        panel().stripChanged();
    }
    void doubleClick (Point p)
    {
        auto* c = under (p);
        REQUIRE (c != nullptr);
        const auto a = p - originOf (*c);
        c->mouseDoubleClick (event (*c, a, kLeft, a, 2, false));
    }
    void wheel (Point p, float delta)
    {
        auto* c = under (p);
        REQUIRE (c != nullptr);
        const auto a = p - originOf (*c);
        juce::MouseWheelDetails w {};
        w.deltaY = delta;
        c->mouseWheelMove (event (*c, a, ModifierKeys(), a, 0, false), w);
    }
    void type (const juce::String& s)                  { REQUIRE (dialog().field() != nullptr); dialog().field()->setText (s); }

    juce::Image picture (float scale = 1.0f, bool settle = true)
    {
        if (settle) panel().refreshNow();
        return panel().createComponentSnapshot (panel().getLocalBounds(), true, scale, juce::SoftwareImageType());
    }
};

bool same (const juce::Image& a, const juce::Image& b, int fromRow = 0, int toRow = 100000)
{
    const juce::Image::BitmapData x (a, juce::Image::BitmapData::readOnly), y (b, juce::Image::BitmapData::readOnly);
    for (int line = fromRow; line < std::min (toRow, x.height); ++line)
        if (std::memcmp (x.getLinePointer (line), y.getLinePointer (line), (size_t) (x.width * x.pixelStride)) != 0) return false;
    return true;
}

float brightness (const juce::Image& i, Rect r)          // a media de uma area
{
    float sum = 0; int n = 0;
    for (int y = (int) r.getY(); y < (int) r.getBottom(); y += 2) for (int x = (int) r.getX(); x < (int) r.getRight(); x += 2) { sum += i.getPixelAt (x, y).getBrightness(); ++n; }
    return sum / (float) n;
}

struct MenuItem { int id = 0; juce::String text; bool enabled = true, ticked = false, submenu = false; int depth = 0; };
void list (const juce::PopupMenu& m, std::vector<MenuItem>& into, int depth = 0)
{
    for (juce::PopupMenu::MenuItemIterator i (m, false); i.next();)
    {
        const auto& item = i.getItem();
        if (item.isSeparator) continue;
        into.push_back ({ item.itemID, item.text, item.isEnabled, item.isTicked, item.subMenu != nullptr, depth });
        if (item.subMenu != nullptr) list (*item.subMenu, into, depth + 1);
    }
}
std::vector<MenuItem> itemsOf (const juce::PopupMenu& m) { std::vector<MenuItem> v; list (m, v); return v; }
const MenuItem* find (const std::vector<MenuItem>& items, const juce::String& text)
{
    for (const auto& i : items) if (i.text.contains (text)) return &i;
    return nullptr;
}
int idOf (const juce::PopupMenu& m, const juce::String& text)
{
    const auto items = itemsOf (m);
    const auto* i = find (items, text);
    if (i == nullptr) FAIL ("item ausente no menu: " << text);
    return i->id;
}

// Ultimo item habilitado e ainda nao marcado de um menu, inclusive dentro de submenus. Nas Digiwaves, a ultima onda.
int lastChoice (const juce::PopupMenu& m)
{
    int found = 0, highest = 0;
    for (const auto& i : itemsOf (m))
        if (i.id > 0 && i.enabled && ! i.ticked && ! i.submenu) { found = i.id; if (i.id > 1000) highest = i.id; }
    return highest > 0 ? highest : found;
}

juce::String nameOf (int p) { return juce::String (es3::spec (p).name); }
bool equal (const es3::Patch& a, const es3::Patch& b) { for (int i = 0; i < es3::kNumParams; ++i) if (a[i] != b[i]) return false; return true; }

// O que o host faz ao ligar uma pista na entrada auxiliar.
bool enableSideChain (ES3Processor& p) { auto* bus = p.getBus (true, 0); return bus != nullptr && bus->enable (true) && bus->isEnabled(); }

// Estado em que tudo o que pode aparecer no painel esta visivel.
es3::Patch everythingVisible()
{
    es3::Patch p;
    p[P::VecMode] = 3; p[P::VecCount] = es3::kMaxVectorPoints;
    p[P::VecSustain] = 9; p[P::VecLoop] = 5; p[P::VecSelected] = 4; p[P::VecLoopMode] = 1;
    for (int i = 0; i < es3::kNumRouters; ++i)
    {
        p[P::router (i, P::RTarget)] = 2; p[P::router (i, P::RSource)] = 3; p[P::router (i, P::RVia)] = 4;
        p[P::router (i, P::RInt)] = -0.4f; p[P::router (i, P::RViaInt)] = 0.4f;
    }
    for (int i = 1; i < es3::kMaxVectorPoints; ++i) p[P::point (i, P::PtTime)] = 120.0f;
    return p;
}

bool isRouterParam (int p) { return p >= P::Router0 && p < P::Point0; }
bool isAdvanced (int p) { return p == P::Aliasing || p == P::Transpose || p == P::VelVolume || p == P::VelPan || (p >= P::LayerTriangle && p <= P::LayerSub2); }
bool isController (int p) { return p >= P::CtrlA && p < P::CtrlA + es3::kNumCtrlSlots; }

const Rect kRnd { 314, 257, 218, 19 }, kPages { 648, 274, 52, 50 }, kStripModes { 0, 484, 66, 30 };
const Point kMacro { 19, 491 }, kMidi { 48, 491 }, kOnly { 34, 504 };                      // os botoes da faixa de baixo
}

// ==================================================================== parametros
TEST_CASE ("Todos os parametros podem ser alterados com o mouse", "[interface]")
{
    OwnFolder own;
    Window w;
    w.answer = lastChoice;
    std::set<int> reached;
    auto base = everythingVisible();
    for (int i = 0; i < es3::kNumParams; ++i)                                            // no meio da faixa, para poder subir e descer
        if (! isRouterParam (i) && es3::spec (i).kind != es3::ParamKind::Toggle && es3::spec (i).group != es3::Group::Vector)
            base[i] = es3::constrain (es3::spec (i), es3::fromNormalised (es3::spec (i), 0.5f));
    base[P::VecLoopSmooth] = 300.0f;

    // passa o mouse por toda a area, arrastando um pouco em cada lugar, e anota o que mudou
    auto sweep = [&] (int x0, int y0, int x1, int y1, int step)
    {
        w.processor.setPatch (base);
        w.panel().refreshNow();
        for (int y = y0; y < y1; y += step)
            for (int x = x0; x < x1; x += step)
            {
                const Point p ((float) x, (float) y);
                if (kRnd.contains (p) || kStripModes.contains (p) || (kPages.contains (p) && ! w.panel().advancedVisible())) continue;       // RND muda tudo de uma vez; os outros trocam de pagina
                w.drag (p, p.translated (9.0f, y > 420 ? -16.0f : 14.0f));
                if (w.dialog().isOpen()) w.dialog().close();                            // o nome "es3" abre as informacoes
                bool changed = false;
                for (int i = 0; i < es3::kNumParams; ++i)
                    if (w.value (i) != base[i]) { reached.insert (i); changed = true; }
                if (changed) w.processor.setPatch (base);
            }
    };
    w.panel().setRouterPage (false);
    sweep (0, 40, 700, 514, 4);
    w.strip (true);
    sweep (66, 484, 700, 514, 4);
    w.strip (false);
    w.panel().setRouterPage (true);
    sweep (0, 277, 599, 361, 4);
    w.panel().setAdvancedVisible (true);
    sweep (24, 174, 340, 228, 4);
    sweep (24, 276, 340, 352, 4);
    w.panel().setAdvancedVisible (false);

    for (int i = 0; i < es3::kMaxVectorPoints; ++i)                                      // triangulo e quadrado editam o ponto selecionado
    {
        base[P::VecSelected] = (float) i + 1;
        sweep (240, 155, 262, 170, 7);
        sweep (640, 160, 662, 175, 7);
    }

    w.processor.setPatch (base);
    w.panel().refreshNow();
    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "Shelf  ("); };            // so no botao direito: testado em "Banda da ressonancia"
    w.click (place::res1, kRight); w.click (place::res2, kRight);
    for (int p : { P::Flt1Band, P::Flt2Band }) if (w.value (p) != base[p]) reached.insert (p);

    reached.insert (P::VecCount);                                                        // Shift e Alt + clique: testado em "Vetor"
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        if (i == P::point (0, P::PtTime) || es3::spec (i).retired) continue;             // o ponto 1 e o inicio: nao tem tempo
        INFO ("sem controle na interface: " << es3::spec (i).id);
        CHECK (reached.count (i) == 1);
    }
    CHECK (w.menus > 0);
}

TEST_CASE ("Todo parametro mudado por automacao aparece na tela", "[interface]")
{
    Window w;
    const auto base = everythingVisible();
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        if (i == P::point (0, P::PtTime) || es3::spec (i).retired) continue;
        auto patch = base;
        if (i >= P::Point0 && i < P::point (es3::kMaxVectorPoints, 0)) patch[P::VecSelected] = (float) ((i - P::Point0) / P::kPointFields + 1);
        const auto& s = es3::spec (i);
        const bool isFloat = s.kind == es3::ParamKind::Float;
        w.panel().setRouterPage (isRouterParam (i));
        w.panel().setAdvancedVisible (isAdvanced (i));
        w.strip (isController (i));
        patch[i] = isFloat ? es3::fromNormalised (s, 0.2f) : s.min;
        w.processor.setPatch (patch);
        w.processor.markAsLoaded();                                                      // o botao Compare acende com qualquer mudanca: aqui nao conta
        const auto before = w.picture();
        w.processor.param (i).setValueNotifyingHost (isFloat ? 0.8f : 1.0f);             // como o host faz
        const auto after = w.picture();
        INFO ("mudou sem aparecer: " << s.id);
        CHECK_FALSE (same (before, after, 40));
    }
    w.panel().setAdvancedVisible (false);
    const auto before = w.picture();
    w.processor.bypassParameter().setValueNotifyingHost (1.0f);
    CHECK_FALSE (same (before, w.picture()));
}

TEST_CASE ("Botao giratorio: arrasto, ajuste fino, velocidade, roda, duplo clique e menu de contexto", "[interface][ajustes]")
{
    const WithSettings keep;
    Window w;
    const Point volume = place::volume;
    const auto& spec = es3::spec (P::Volume);
    auto position = [&] { return es3::toNormalised (spec, w.value (P::Volume)); };

    const float start = position();
    w.drag (volume, volume.translated (0, 17));
    CHECK (position() == Approx (start - 0.1f).margin (1e-3));
    w.drag (volume, volume.translated (0, -17), kShift);
    CHECK (position() == Approx (start - 0.09f).margin (1e-3));
    w.wheel (volume, 0.25f);
    CHECK (position() > start - 0.09f);
    w.doubleClick (volume);
    CHECK (w.value (P::Volume) == Approx (spec.def));

    // ajustes do mouse
    auto change = [&] (auto&& c) { keep.settings->change (c); w.panel().refreshNow(); };
    change ([] (Settings::Values& v) { v.wheel = false; });
    w.wheel (volume, 0.25f);
    CHECK (w.value (P::Volume) == Approx (spec.def));
    change ([] (Settings::Values& v) { v.knobSpeed = 0; });
    w.drag (volume, volume.translated (0, 17));
    CHECK (position() == Approx (start - 0.05f).margin (1e-3));
    w.doubleClick (volume);
    change ([] (Settings::Values& v) { v.knobSpeed = 2; });
    w.drag (volume, volume.translated (0, 17));
    CHECK (position() < start - 0.15f);

    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "Restaurar"); };
    w.click (volume, kRight);
    CHECK (w.menus == 1);
    CHECK (w.value (P::Volume) == Approx (spec.def));

    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "Digitar"); };
    w.click (volume, kRight);
    auto* box = w.panel().openTextEditor();
    REQUIRE (box != nullptr);
    box->setText ("abc");
    box->onReturnKey();                                                                             // texto invalido: nada muda
    CHECK (w.value (P::Volume) == Approx (spec.def));
    REQUIRE (w.panel().openTextEditor() != nullptr);
    box->setText ("-12,5 dB");
    box->onReturnKey();
    CHECK (w.value (P::Volume) == Approx (-12.5f).margin (0.01));
    deliverMessages();
    CHECK (w.panel().openTextEditor() == nullptr);
}

TEST_CASE ("Arrastar alem do fim da faixa: o valor so volta a andar quando o mouse chega de novo a ele", "[interface]")
{
    Window w;
    w.panel().setRouterPage (false);
    struct Case { const char* name; int param; Point where; float travel; };
    const float faders = place::sliderBottom - place::sliderTop, middle = 0.5f * (place::sliderTop + place::sliderBottom);
    const Case cases[] {
        { "botao giratorio de aro", P::Volume, place::volume, 170.0f }, { "botao giratorio dos filtros", P::Flt1Cut, place::cut1, 170.0f },
        { "macro", P::MacroCutoff, ui::macroKnob (2).centre, 170.0f }, { "fader do envelope", P::Env3Dec, { place::env3[1], middle }, faders },
        { "fader do LFO", P::Lfo1Rate, { place::lfo[1], middle }, faders }, { "decay do envelope 1", P::Env1Dec, { place::env1[1], middle }, faders } };
    for (const auto& c : cases)
        for (float side : { 1.0f, -1.0f })                                                          // para cima e para baixo
        {
            INFO (c.name << (side > 0 ? ", para cima" : ", para baixo"));
            const auto& spec = es3::spec (c.param);
            auto position = [&] { return es3::toNormalised (spec, w.value (c.param)); };
            auto at = [&] (float pixels) { return c.where.translated (0.0f, -side * pixels); };
            w.processor.param (c.param).setFromUi (es3::fromNormalised (spec, 0.5f));
            w.panel().refreshNow();
            const float start = position(), room = c.travel * (side > 0 ? 1.0f - start : start), end = side > 0 ? 1.0f : 0.0f;
            w.press (c.where);
            w.pull (at (room + 900.0f));                                                            // muito alem da borda da janela
            CHECK (position() == Approx (end).margin (1e-4));
            w.pull (at (room + 850.0f));                                                            // a volta comeca: nada se mexe
            CHECK (position() == Approx (end).margin (1e-4));
            w.pull (at (room + 3.0f));
            CHECK (position() == Approx (end).margin (1e-4));
            w.pull (at (room - 0.2f * c.travel));                                                   // o mouse chegou ao controle
            CHECK (std::fabs (position() - end) == Approx (0.2f).margin (0.01));
            w.pull (at (0.0f));
            CHECK (position() == Approx (start).margin (0.01));
            w.letGo();
        }
}

TEST_CASE ("O valor do que se mexe aparece abaixo do controle, com o nome, e nao segue o mouse", "[interface]")
{
    const WithSettings keep;
    Window w;
    auto& panel = w.panel();
    double now = 50.0;
    panel.tick (now);
    CHECK (panel.valueShown().empty());
    w.press (place::cut1);
    w.pull (place::cut1.translated (0, -20));
    REQUIRE (panel.valueShown().size() == 1);
    CHECK (panel.valueShown()[0].name == nameOf (P::Flt1Cut));
    CHECK (panel.valueShown()[0].value == w.processor.param (P::Flt1Cut).text (w.value (P::Flt1Cut)));
    const auto first = panel.valueBounds();
    CHECK ((float) first.getY() > place::cut1.y);                                                    // abaixo do botao, sem cobri-lo
    CHECK (std::abs ((float) first.getCentreX() - place::cut1.x) < 4.0f);
    w.pull (place::cut1.translated (90, -60));
    CHECK (panel.valueBounds().getY() == first.getY());
    CHECK (std::abs (panel.valueBounds().getCentreX() - first.getCentreX()) < 4);                    // so o texto muda de largura
    w.letGo();
    panel.tick (now += 0.2);
    CHECK_FALSE (panel.valueShown().empty());                                                        // fica um instante para ser lido
    panel.tick (now += 0.6);
    CHECK (panel.valueShown().empty());

    // a janelinha nunca sai do painel, nem nos controles da borda de baixo
    w.press (ui::macroKnob (9).centre);
    w.pull (ui::macroKnob (9).centre.translated (0, -20));
    CHECK (panel.getLocalBounds().contains (panel.valueBounds()));
    CHECK_FALSE (panel.valueBounds().contains (ui::macroKnob (9).centre.toInt()));
    w.letGo();

    // as opcoes de onda mostram o nome da onda
    w.press (place::dial[1].translated (0, -10));
    w.pull (place::dial[1].translated (0, -60));
    REQUIRE_FALSE (panel.valueShown().empty());
    CHECK (panel.valueShown()[0].value.isNotEmpty());
    w.letGo();
}

TEST_CASE ("Triangulo e quadrado: os numeros aparecem enquanto o ponto se move, no formato do ES2", "[interface][vetor]")
{
    using Three = std::array<juce::String, 3>;
    CHECK (ui::mixPercent (2.0f / 3.0f, 0.5f) == Three { "33%", "33%", "33%" });
    CHECK (ui::mixPercent (0.0f, 0.5f) == Three { "0%", "100%", "0%" });
    CHECK (ui::mixPercent (1.0f, 1.0f) == Three { "100%", "0%", "0%" });
    CHECK (ui::mixPercent (1.0f, 0.0f) == Three { "0%", "0%", "100%" });
    CHECK (ui::padNumber (-0.44f) == "-0.44");                                                        // sinal so nos negativos, ponto decimal nas duas linguas
    CHECK (ui::padNumber (0.84f) == "0.84");
    CHECK (ui::padNumber (-0.001f) == "0.00");
    CHECK (ui::padNumber (1.0f) == "1.00");
    Window w;
    w.panel().setRouterPage (false);
    CHECK (w.value (P::point (0, P::PtMixX)) == Approx (2.0f / 3.0f).margin (0.001));
    CHECK (w.value (P::point (0, P::PtMixY)) == Approx (0.5f).margin (0.001));                        // o padrao e o centro: um terco de cada oscilador
    for (const Point pad : { Point { 262, 172 }, Point { 660, 166 } })
    {
        const auto still = w.picture();
        w.press (pad);
        w.pull (pad.translated (8, 8));
        const auto moving = w.picture (1.0f, false);
        w.letGo();
        w.drag (pad, pad.translated (8, 8));
        const auto after = w.picture();
        CHECK_FALSE (same (still, after));                                                           // o ponto mudou de lugar
        CHECK_FALSE (same (moving, after));                                                          // e os numeros sumiram
    }
}

TEST_CASE ("Attack: as duas metades definem o tempo por velocidade e andam juntas pelo meio", "[interface]")
{
    Window w;
    es3::Patch p;
    p[P::Env3AtkMin] = es3::timeFromPosition (0.3f); p[P::Env3AtkMax] = es3::timeFromPosition (0.7f);
    w.processor.setPatch (p);
    const float x = place::env3[0], top = place::sliderTop, length = place::sliderBottom - place::sliderTop;
    auto pos = [&] (int i) { return es3::toNormalised (es3::spec (i), w.value (i)); };
    const float low = pos (P::Env3AtkMin), high = pos (P::Env3AtkMax);
    REQUIRE (high > low);
    const float middle = top + length * (1.0f - 0.5f * (low + high));
    w.drag ({ x, middle }, { x, middle - 0.1f * length });
    CHECK (pos (P::Env3AtkMin) == Approx (low + 0.1f).margin (0.01));
    CHECK (pos (P::Env3AtkMax) == Approx (high + 0.1f).margin (0.01));
}

TEST_CASE ("Vetor: pontos criados e removidos com o mouse, sustentacao e loop", "[interface][vetor]")
{
    Window w;
    es3::Patch p;
    p[P::VecMode] = 1; p[P::VecCount] = 3; p[P::VecSustain] = 2; p[P::VecLoop] = 1; p[P::VecSelected] = 1;
    p[P::point (1, P::PtTime)] = 400; p[P::point (2, P::PtTime)] = 600;
    p[P::point (0, P::PtMixX)] = 0.0f; p[P::point (1, P::PtMixX)] = 1.0f;
    w.processor.setPatch (p);
    w.panel().setRouterPage (false);
    auto xOf = [&] (int i) { return 12.7f + 574.75f * (float) i / (w.value (P::VecCount) - 1.0f); };

    w.click ({ 0.5f * (xOf (0) + xOf (1)), 312 }, kShift);                    // novo ponto no meio do primeiro trecho
    CHECK (w.value (P::VecCount) == 4);
    CHECK (w.value (P::point (1, P::PtTime)) == Approx (200).margin (4));
    CHECK (w.value (P::point (2, P::PtTime)) == Approx (200).margin (4));     // o instante dos pontos seguintes nao muda
    CHECK (w.value (P::point (3, P::PtTime)) == Approx (600));
    CHECK (w.value (P::point (1, P::PtMixX)) == Approx (0.5f).margin (0.02));
    CHECK (w.value (P::VecSustain) == 3);
    CHECK (w.value (P::VecSelected) == 2);

    w.click ({ xOf (1), 312 }, kAlt);                                         // remover devolve o trecho original
    CHECK (w.value (P::VecCount) == 3);
    CHECK (w.value (P::point (1, P::PtTime)) == Approx (400).margin (1));
    CHECK (w.value (P::VecSustain) == 2);
    w.click ({ xOf (1), 312 }, kAlt);                                         // o minimo sao tres pontos
    CHECK (w.value (P::VecCount) == 3);

    w.click ({ xOf (2), 297 });  CHECK (w.value (P::VecSustain) == 3);
    w.click ({ xOf (1), 328 });  CHECK (w.value (P::VecLoop) == 2);
    w.click ({ xOf (2), 312 });  CHECK (w.value (P::VecSelected) == 3);

    p[P::VecTimeScale] = std::log10 (2.0f);
    w.processor.setPatch (p);
    w.click ({ 575, 347 });                                                   // Fix Timing grava a escala nos tempos
    CHECK (w.value (P::VecTimeScale) == Approx (0).margin (1e-6));
    CHECK (w.value (P::point (1, P::PtTime)) == Approx (800).margin (1));
    CHECK (w.value (P::point (2, P::PtTime)) == Approx (1200).margin (1));
}

TEST_CASE ("Learn: o proximo controle MIDI que se mexer fica no visor escolhido", "[interface][midi]")
{
    Window w;
    w.strip (true);
    w.processor.setPlayConfigDetails (0, 2, 48000.0, 256);
    w.processor.prepareToPlay (48000.0, 256);
    double now = 10.0;
    auto move = [&] (int cc)
    {
        juce::AudioBuffer<float> buffer (2, 256);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, 90), 0);
        w.processor.processBlock (buffer, midi);
        w.panel().tick (now += 0.05);
    };
    auto pick = [&] (int slot, const char* text) { w.answer = [text] (const juce::PopupMenu& m) { return idOf (m, text); }; w.click (place::ctrl (slot).getCentre()); w.panel().tick (now += 0.05); };
    const float before = w.value (P::CtrlA), second = w.value (P::CtrlA + 1);
    move (30);                                                                        // o que se mexeu antes nao conta
    pick (0, "Learn");
    CHECK (w.value (P::CtrlA) == before);
    REQUIRE (w.panel().valueShown().size() == 1);
    CHECK (w.panel().valueShown()[0].name == "Learn");
    move (21);
    CHECK (w.value (P::CtrlA) == 21);
    move (22);                                                                        // so o primeiro
    CHECK (w.value (P::CtrlA) == 21);

    pick (1, "Learn");
    pick (1, "Cancelar Learn");
    move (23);
    CHECK (w.value (P::CtrlA + 1) == second);
    pick (1, "Learn");
    pick (1, "74 ");                                                                  // escolher na lista tambem encerra a espera
    move (24);
    CHECK (w.value (P::CtrlA + 1) == 74);
}

TEST_CASE ("Lista de controladores MIDI: curta, com os mais usados a mao e todos os outros em blocos", "[interface][midi]")
{
    Window w;
    w.strip (true);
    std::vector<MenuItem> menu;
    w.answer = [&menu] (const juce::PopupMenu& m) { menu = itemsOf (m); return 0; };
    w.click (place::ctrl (0).getCentre());
    int rows = 0;
    std::set<int> reachable;
    for (const auto& i : menu)
    {
        rows += i.depth == 0 ? 1 : 0;
        CHECK (i.text.length() < 40);                                                 // nenhuma linha estica o menu
        if (! i.submenu && i.id < 1000) reachable.insert (i.id - 1);
    }
    CHECK (rows <= 20);
    for (int cc = 1; cc < 120; ++cc) { INFO (cc); CHECK ((cc == 32 || reachable.count (cc) == 1)); }
}

TEST_CASE ("Toda seta de menu desenhada no painel abre a lista dela", "[interface]")
{
    Window w;
    auto opens = [&w] (Point arrow)
    {
        const int before = w.menus;
        w.click (arrow);
        INFO (arrow.x << ", " << arrow.y);
        CHECK (w.menus == before + 1);
    };
    for (const auto& r : { place::cbdArrow, place::oscStartArrow, place::rndArrow, place::env1Arrow }) opens (r.getCentre());
    w.strip (true);
    for (int i = 0; i < es3::kNumCtrlSlots; ++i) opens (place::ctrlArrow (i).getCentre());
    w.processor.setPatch (everythingVisible());
    w.panel().setRouterPage (true);
    w.panel().refreshNow();
    for (int slot = 0; slot < es3::kNumRouters; ++slot)
        for (int row = 0; row < 3; ++row) opens ({ 10.5f + 59.0f * (float) slot, 285.5f + 26.0f * (float) row });     // Target, via, Source
    w.panel().setRouterPage (false);
    for (const Point& p : { Point (52.5f, 340.5f), Point (166.5f, 340.5f), Point (604.5f, 283.5f), Point (604.5f, 324.5f), Point (656.5f, 331.5f) }) opens (p);      // ENV Mode, Loop Mode, X e Y Target, Vector Mode
}

TEST_CASE ("Router e Vector: o campo apertado fica claro na hora e volta ao soltar ou ao fechar o menu, como no ES2", "[interface][router]")
{
    const WithSettings keep;
    Window w;
    w.processor.setPatch (everythingVisible());
    std::function<void (int)> close;
    w.panel().onMenu = [&] (const juce::PopupMenu&, std::function<void (int)> chosen) { close = std::move (chosen); };          // o menu fica aberto ate close()
    for (auto skin : { Settings::Skin::Classic, Settings::Skin::Dark, Settings::Skin::Modern })
    {
        keep.settings->change ([skin] (Settings::Values& v) { v.skin = skin; });
        w.panel().refreshNow();
        const auto lit = ui::look().plateOn;
        auto check = [&] (bool router, Point corner, Point where, bool opensMenu)
        {
            INFO ("campo em " << corner.x << ", " << corner.y << ", skin " << (int) skin);
            w.panel().setRouterPage (router);
            const auto before = w.picture();
            auto colour = [&] (const juce::Image& im) { return im.getPixelAt ((int) corner.x + 1, (int) corner.y + 1); };
            REQUIRE (colour (before) != lit);
            w.press (where);
            CHECK (colour (w.picture()) == lit);
            w.letGo();
            CHECK ((colour (w.picture()) == lit) == opensMenu);                          // com um menu aberto, soltar o botao nao apaga
            if (opensMenu) { REQUIRE (close != nullptr); close (0); close = nullptr; }
            w.panel().tick (juce::Time::getMillisecondCounterHiRes() * 0.001 + 5.0);     // a janelinha do valor ja saiu
            CHECK (same (before, w.picture()));
        };
        for (int row = 0; row < 3; ++row) check (true, { 6.0f, 281.0f + 26.0f * (float) row }, { 28.0f, 297.0f + 26.0f * (float) row }, true);          // Target, via, Source
        for (float y : { 279.0f, 320.0f }) { check (true, { 600.0f, y }, { 623.0f, y + 14.0f }, true); check (true, { 600.0f, y + 20.0f }, { 623.0f, y + 34.0f }, false); }        // X e Y: Target e Int
        for (auto [x, opensMenu] : { std::pair { 48.0f, true }, { 105.0f, true }, { 162.0f, true }, { 219.0f, false }, { 277.0f, false }, { 496.0f, false } }) check (false, { x, 336.0f }, { x + 28.0f, 351.0f }, opensMenu);
        check (false, { 335.0f, 336.0f }, { 475.0f, 351.5f }, false);                    // Loop Rate, pelo numero
        check (false, { 652.0f, 327.0f }, { 674.0f, 349.0f }, true);                     // Vector Mode
    }
    keep.settings->change ([] (Settings::Values& v) { v.skin = Settings::Skin::Classic; });
    w.panel().refreshNow();

    // ---- a bolinha a esquerda da barra zera as duas metades da ligacao, em um passo so do Desfazer
    w.panel().setRouterPage (true);
    const int low = P::router (1, P::RInt), high = P::router (1, P::RViaInt);
    REQUIRE (w.value (low) == Approx (-0.4f)); REQUIRE (w.value (high) == Approx (0.4f));
    const Point ring (112.3f, 318.0f);
    auto rim = [&] { return w.picture().getPixelAt (109, 318).getBrightness(); };
    const float dimmed = rim();
    w.press (ring);
    CHECK (rim() > dimmed + 0.15f);
    CHECK (w.value (low) == 0.0f); CHECK (w.value (high) == 0.0f);
    CHECK (w.value (P::router (0, P::RInt)) == Approx (-0.4f));
    w.pull (ring.translated (-30.0f, 40.0f));                                            // o mouse pode sair de cima: ela so apaga ao soltar
    CHECK (rim() > dimmed + 0.15f);
    w.letGo();
    CHECK (rim() == dimmed);
    CHECK (w.value (low) == 0.0f);
    w.processor.undo();
    CHECK (w.value (low) == Approx (-0.4f)); CHECK (w.value (high) == Approx (0.4f));

    // ---- com um via o triangulo se divide: cada metade se arrasta sozinha, e o espaco entre elas move as duas
    w.drag ({ 119.0f, 331.2f + 2.0f }, { 119.0f, 331.2f + 12.0f });
    CHECK (w.value (low) < -0.6f); CHECK (w.value (high) == Approx (0.4f));
    w.processor.undo();
    w.drag ({ 119.0f, 304.8f - 2.0f }, { 119.0f, 304.8f - 12.0f });
    CHECK (w.value (low) == Approx (-0.4f)); CHECK (w.value (high) > 0.6f);
    w.processor.undo();
    w.drag ({ 119.0f, 326.0f }, { 119.0f, 316.0f });
    CHECK (w.value (low) > -0.2f); CHECK (w.value (high) - w.value (low) == Approx (0.8f).margin (0.01));
}

TEST_CASE ("RND altera o som sem mexer no volume, no filtro ligado nem nos osciladores", "[interface]")
{
    Window w;
    auto s = w.processor.uiState();
    s.rndAmount = 1.0f;
    w.processor.setUiState (s);
    const es3::Patch before = w.processor.getPatch();
    w.click (place::rnd);
    int changed = 0;
    for (int i = 0; i < es3::kNumParams; ++i) changed += w.value (i) != before[i] ? 1 : 0;
    CHECK (changed > 30);
    for (int fixed : { (int) P::Volume, (int) P::FltOn, P::osc (0, P::OOn), P::osc (1, P::OOn), P::osc (2, P::OOn) }) CHECK (w.value (fixed) == before[fixed]);
}

// ==================================================================== faixa de baixo
TEST_CASE ("Faixa de baixo: Macro, MIDI e Macro only, guardados com o projeto", "[interface][macros]")
{
    Window w;
    const auto macros = w.picture();
    CHECK (w.under (ui::macroKnob (0).centre) != nullptr);
    w.click (kMidi);
    CHECK (w.processor.uiState().midiStrip);
    const auto midi = w.picture();
    CHECK (same (macros, midi, 0, ui::kStripTop));                                   // so a faixa muda
    CHECK_FALSE (same (macros, midi, ui::kStripTop));
    w.click (kMacro);
    CHECK (same (macros, w.picture()));

    // so os macros: a janela fica com a barra superior e a faixa
    int layouts = 0;
    const auto before = w.panel().onLayout;
    w.panel().onLayout = [&] { ++layouts; before(); };
    w.click (kOnly);
    CHECK (w.processor.uiState().macroOnly);
    CHECK (w.panel().isCompact());
    CHECK (layouts == 1);
    CHECK (w.panel().getHeight() == ui::kHeader + ui::kStripHeight);
    CHECK (w.editor->getHeight() == w.panel().getHeight());
    CHECK (w.editor->getWidth() == 700);
    const float up = (float) (ui::kStripTop - ui::kHeader);
    auto lifted = [up] (Point p) { return p.translated (0.0f, -up); };
    const auto compact = w.picture();
    CHECK (same (macros.getClippedImage ({ 0, ui::kStripTop, 700, 20 }), compact.getClippedImage ({ 0, ui::kHeader, 700, 20 })) == false);       // o botao "Macro only" esta aceso
    const float cutoff = w.value (P::MacroCutoff);
    w.drag (lifted (ui::macroKnob (2).centre), lifted (ui::macroKnob (2).centre).translated (0, -40));
    CHECK (w.value (P::MacroCutoff) > cutoff);
    CHECK (w.panel().valueShown().size() == 1);
    CHECK (w.panel().getLocalBounds().contains (w.panel().valueBounds()));

    // o que precisa de espaco traz o painel inteiro de volta enquanto estiver aberto
    w.click (Bar::Advanced);
    CHECK (w.panel().getHeight() == ui::kHeight);
    w.click (Bar::Advanced);
    CHECK (w.panel().getHeight() == ui::kHeader + ui::kStripHeight);
    w.commands().about();
    CHECK (w.panel().getHeight() == ui::kHeight);
    w.dialog().press (0);
    w.panel().tick (99.0);
    CHECK (w.panel().isCompact());
    w.panel().showHelp (false);
    CHECK_FALSE (w.panel().isCompact());
    w.panel().helpPage().keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
    CHECK (w.panel().isCompact());

    juce::MemoryBlock state;
    w.processor.getStateInformation (state);
    ES3Processor other;
    other.setStateInformation (state.getData(), (int) state.getSize());
    CHECK (other.uiState().macroOnly);
    {
        const std::unique_ptr<juce::AudioProcessorEditor> editor (other.createEditor());
        CHECK (editor->getHeight() == ui::kHeader + ui::kStripHeight);
    }
    w.click (lifted (kOnly));
    CHECK (w.panel().getHeight() == ui::kHeight);
    CHECK (w.editor->getHeight() == 514);
}

TEST_CASE ("Desfazer e Refazer: um passo por gesto, pela barra, pelo menu do controle e pela troca de preset", "[interface][desfazer]")
{
    OwnFolder own;
    const WithSettings keep ([] (Settings::Values& v) { v.topBar = Settings::TopBar::Modern; });
    Window w;
    const float cut = w.value (P::Flt1Cut), volume = w.value (P::Volume);
    CHECK_FALSE (w.processor.canUndo());
    CHECK_FALSE (w.processor.canRedo());
    w.click (place::cut1);                                                           // um clique parado nao e uma mudanca
    CHECK_FALSE (w.processor.canUndo());

    w.press (place::cut1);
    for (int i = 1; i <= 12; ++i) w.pull (place::cut1.translated (0, 5.0f * (float) i));
    w.letGo();
    const float lower = w.value (P::Flt1Cut);
    REQUIRE (lower < cut);
    w.drag (place::volume, place::volume.translated (0, 30));
    const float quieter = w.value (P::Volume);
    CHECK (w.processor.undoName() == nameOf (P::Volume));
    w.click (Bar::Undo);
    CHECK (w.value (P::Volume) == volume);
    CHECK (w.value (P::Flt1Cut) == lower);
    w.click (Bar::Undo);                                                             // o arrasto inteiro volta de uma vez
    CHECK (w.value (P::Flt1Cut) == cut);
    CHECK_FALSE (w.processor.canUndo());
    CHECK_FALSE (w.processor.isEdited());
    w.click (Bar::Redo);
    w.click (Bar::Redo);
    CHECK (w.value (P::Flt1Cut) == lower);
    CHECK (w.value (P::Volume) == quieter);
    CHECK_FALSE (w.processor.canRedo());

    // o menu do botao direito tem os dois, com o nome do que muda
    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "Desfazer: " + nameOf (P::Volume)); };
    w.click (place::cut1, kRight);
    CHECK (w.value (P::Volume) == volume);
    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "Refazer: " + nameOf (P::Volume)); };
    w.click (place::cut1, kRight);
    CHECK (w.value (P::Volume) == quieter);

    // trocar de preset, RND e girar a roda tambem contam; o que o host automatiza, nao
    const auto edited = w.processor.getPatch();
    const auto name = w.processor.presetInfo().name;
    w.click (Bar::Next);
    CHECK (w.processor.presetInfo().name != name);
    w.click (Bar::Undo);
    CHECK (w.processor.presetInfo().name == name);
    const auto restored = w.processor.getPatch();
    for (int i = 0; i < es3::kNumParams; ++i) { INFO (es3::spec (i).id); CHECK (restored[i] == edited[i]); }
    CHECK (w.processor.isEdited());
    w.click (place::rnd);
    CHECK_FALSE (equal (w.processor.getPatch(), edited));
    w.click (Bar::Undo);
    CHECK (equal (w.processor.getPatch(), edited));
    for (int i = 0; i < 5; ++i) w.wheel (place::volume, 0.25f);                      // giros seguidos: um passo so
    CHECK (w.value (P::Volume) > quieter);
    w.click (Bar::Undo);
    CHECK (w.value (P::Volume) == quieter);
    w.click (Bar::Redo);
    w.processor.param (P::Flt2Cut).setValueNotifyingHost (0.3f);
    const float automated = w.value (P::Flt2Cut);
    CHECK (w.processor.undoName() == nameOf (P::Volume));
    w.drag (place::cut1, place::cut1.translated (0, 30));                            // uma mudanca nova depois de desfazer apaga o que havia para refazer
    w.click (Bar::Undo);
    CHECK (w.value (P::Flt2Cut) == automated);
    w.drag (place::volume, place::volume.translated (0, 10));
    CHECK_FALSE (w.processor.canRedo());
}

// ==================================================================== movimento
TEST_CASE ("Serie e paralelo: o circulo gira 90 graus, devagar, e os botoes acompanham", "[interface][animacao]")
{
    const WithSettings keep;
    Window w;
    auto& panel = w.panel();
    REQUIRE (w.value (P::FltSeries) == 1.0f);
    CHECK (panel.filterAngle() == 0.0f);
    const auto original = w.processor.getPatch();
    const auto series = w.picture();

    double now = 1000.0;
    panel.tick (now);
    w.click (place::routing);                                                       // o botao "series" passa a "parallel"
    REQUIRE (w.value (P::FltSeries) == 0.0f);
    float before = 0.0f, biggest = 0.0f;
    int steps = 0;
    while (panel.filterAngle() < 90.0f && steps < 300)
    {
        panel.tick (now += 1.0 / 60.0);
        const float angle = panel.filterAngle();
        REQUIRE (angle >= before);
        biggest = juce::jmax (biggest, angle - before);
        before = angle;
        ++steps;
    }
    CHECK (panel.filterAngle() == 90.0f);
    CHECK (steps / 60.0 == Approx (1.5).margin (0.1));                               // a duracao vista no video de referencia
    CHECK (biggest < 4.0f);                                                          // sem saltos

    // cada botao esta no lugar novo: girado em volta do centro
    auto turned = [] (Point p) { const auto d = p - place::disc; return place::disc + Point (-d.y, d.x); };
    w.processor.setPatch ([] { es3::Patch p; p[P::FltSeries] = 0; return p; }());
    const std::pair<Point, int> knobs[] { { place::cut1, P::Flt1Cut }, { place::res1, P::Flt1Res }, { place::drive, P::FltDrive }, { place::cut2, P::Flt2Cut }, { place::res2, P::Flt2Res }, { place::fm2, P::Flt2Fm } };
    for (const auto& [where, param] : knobs)
    {
        INFO (es3::spec (param).id);
        w.processor.param (param).setFromUi (0.5f);
        w.drag (turned (where), turned (where).translated (0, 17));
        CHECK (w.value (param) == Approx (0.4f).margin (1e-3));
    }
    for (int i = 0; i < 5; ++i) { w.click (turned ({ place::modeX, place::modeY[i] })); CHECK (w.value (P::Flt1Mode) == (float) i); }
    for (int i = 0; i < 3; ++i) { w.click (turned ({ place::slopeX, place::slopeY[i] })); CHECK (w.value (P::Flt2Slope) == (float) i); }
    const float on = w.value (P::FltOn);
    w.click (turned (place::filterButton));
    CHECK (w.value (P::FltOn) != on);
    CHECK (turned (place::cut1).y < place::disc.y);                                  // em paralelo, o filtro 1 fica em cima
    CHECK (turned (place::cut2).y > place::disc.y);

    // de volta: exatamente a mesma imagem do comeco
    w.processor.setPatch (original);
    panel.tick (now += 0.01);
    CHECK (panel.filterAngle() > 80.0f);
    for (int i = 0; i < 100; ++i) panel.tick (now += 1.0 / 60.0);
    CHECK (panel.filterAngle() == 0.0f);
    CHECK (same (series, w.picture()));

    // com as animacoes desligadas, muda na hora
    keep.settings->change ([] (Settings::Values& v) { v.animations = false; });
    w.processor.param (P::FltSeries).setFromUi (0.0f);
    panel.tick (now += 0.01);
    CHECK (panel.filterAngle() == 90.0f);
}

TEST_CASE ("Desligar um oscilador fecha as cortinas do mostrador aos poucos, e ligar abre", "[interface][animacao]")
{
    Window w;
    const auto open = w.picture();
    auto closed = [&] (const juce::Image& image)                                     // parte do mostrador do oscilador 2 que mudou
    {
        int different = 0, all = 0;
        for (int y = -34; y <= 34; ++y)
            for (int x = -34; x <= 34; ++x)
                if (x * x + y * y < 34 * 34 && x * x + y * y > 20 * 20)
                {
                    const auto c = place::dial[1].toInt().translated (x, y);
                    ++all;
                    different += image.getPixelAt (c.x, c.y) != open.getPixelAt (c.x, c.y) ? 1 : 0;
                }
        return (float) different / (float) all;
    };
    double now = 50.0;
    w.panel().tick (now);
    w.click (place::number[1]);
    REQUIRE (w.value (P::Osc2On) == 0.0f);
    std::vector<float> seen;
    for (int i = 0; i < 60; ++i) { w.panel().tick (now += 1.0 / 60.0); if (i % 6 == 0) seen.push_back (closed (w.picture (1.0f, false))); }
    for (size_t i = 1; i < seen.size(); ++i) CHECK (seen[i] >= seen[i - 1] - 0.03f);
    CHECK (seen.front() < 0.5f);
    CHECK (seen.back() > 0.9f);
    CHECK (std::count_if (seen.begin(), seen.end(), [] (float v) { return v > 0.05f && v < 0.9f; }) >= 3);            // passa por posicoes intermediarias
    w.click (place::number[1]);
    for (int i = 0; i < 90; ++i) w.panel().tick (now += 1.0 / 60.0);
    CHECK (same (open, w.picture (1.0f, false), 60, 260));
}

// ==================================================================== nitidez
TEST_CASE ("Nitidez: os trilhos do LFO e dos envelopes caem em pixels inteiros em qualquer tamanho", "[interface][nitidez]")
{
    Window w;
    es3::Patch p;
    w.processor.setPatch (p);
    for (float scale : { 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 3.0f })
    {
        const auto image = w.picture (scale);
        // uma linha horizontal da imagem atravessando os trilhos, longe dos botoes: o risco preto comeca e termina de uma vez
        for (float x : { place::lfo[0], place::env2[3], place::env3[3], place::env2[5] })
        {
            INFO ("escala " << scale << ", trilho em x = " << x);
            const int y = juce::roundToInt ((x == place::env2[5] ? 405.0f : 440.0f) * scale), centre = juce::roundToInt (x * scale);
            const int reach = juce::roundToInt (4.0f * scale);
            std::vector<float> light;
            for (int i = -reach; i <= reach; ++i) light.push_back (image.getPixelAt (centre + i, y).getBrightness());
            const float darkest = *std::min_element (light.begin(), light.end());
            int dark = 0, between = 0;
            for (float v : light) { if (v < darkest + 0.03f) ++dark; else if (v < 0.42f) ++between; }
            CHECK (dark == juce::roundToInt (2.0f * scale));
            CHECK (between == 0);
        }
    }
}

TEST_CASE ("Nitidez: na skin Moderna, o risco branco dos controles deslizantes cai em pixels inteiros em qualquer tamanho", "[interface][nitidez]")
{
    const WithSettings keep;
    keep.settings->change ([] (Settings::Values& v) { v.skin = Settings::Skin::Modern; });
    Window w;
    es3::Patch p;
    w.processor.setPatch (p);
    w.panel().refreshNow();
    for (float scale : { 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.5f, 3.0f })
    {
        const auto image = w.panel().createComponentSnapshot ({ 0, 0, 700, 512 }, true, scale, juce::SoftwareImageType());  // 512: a altura da foto e exata em todas as escalas
        for (float x : { place::lfo[0], place::env2[3], place::env3[3] })                                                   // os tres comecam no meio do trilho
        {
            INFO ("escala " << scale << ", trilho em x = " << x);
            const int column = juce::roundToInt ((x + 3.0f) * scale), centre = juce::roundToInt (place::sliderCentre * scale);
            auto light = [&] (int y) { return image.getPixelAt (column, y).getBrightness(); };
            int first = centre, last = centre;
            while (light (first - 1) > 0.5f) --first;
            while (light (last + 1) > 0.5f) ++last;
            CHECK (last - first + 1 == 2 * (int) std::max (1.0f, std::round (scale)));
            for (int y = first; y <= last; ++y) CHECK (light (y) > 0.93f);
            CHECK (light (first - 1) < 0.3f);
            CHECK (light (last + 1) < 0.3f);
        }
    }
}

// ==================================================================== aparencia e idioma
TEST_CASE ("Skin escura e barra moderna: cada uma muda so o que promete, e a classica volta identica", "[interface][skins]")
{
    const WithSettings keep;
    Window w;
    w.processor.setPatch (everythingVisible());
    w.processor.markAsLoaded();
    auto change = [&] (auto&& c) { keep.settings->change (c); return w.picture(); };
    const auto classic = w.picture();

    const auto modern = change ([] (Settings::Values& v) { v.topBar = Settings::TopBar::Modern; });
    CHECK_FALSE (same (classic, modern, 0, 40));
    CHECK (same (classic, modern, 40));                                              // o sintetizador nao muda em nada

    const auto darkModern = change ([] (Settings::Values& v) { v.skin = Settings::Skin::Dark; });
    CHECK_FALSE (same (modern, darkModern, 40));
    const Rect metal { 250, 486, 200, 8 }, strip { 6, 278, 590, 82 }, dial { 205, 120, 10, 10 };
    CHECK (brightness (darkModern, metal) < 0.5f * brightness (modern, metal));       // as partes claras escurecem
    CHECK (brightness (darkModern, strip) > 2.0f * brightness (modern, strip));       // e as escuras clareiam
    CHECK (brightness (darkModern, dial) > 2.0f * brightness (modern, dial));

    const auto dark = change ([] (Settings::Values& v) { v.topBar = Settings::TopBar::Classic; });
    CHECK_FALSE (same (dark, darkModern, 0, 40));
    CHECK (same (dark, darkModern, 40));
    CHECK (same (classic, change ([] (Settings::Values& v) { v.skin = Settings::Skin::Classic; })));

    // as luzes acesas continuam verdes nos botoes dos osciladores, nas duas skins
    auto green = [&] (const juce::Image& i)
    {
        int n = 0;
        for (int y = 88; y < 109; ++y) for (int x = 272; x < 287; ++x) { const auto c = i.getPixelAt (x, y); n += c.getGreen() > c.getRed() + 60 && c.getGreen() > c.getBlue() + 60 ? 1 : 0; }
        return n;
    };
    CHECK (green (classic) > 10);
    CHECK (green (dark) > 10);
}

TEST_CASE ("Skin Moderna: outro desenho com tudo no mesmo lugar, e a classica volta identica", "[interface][skins]")
{
    using Skin = Settings::Skin;
    const WithSettings keep;
    Window w;
    auto patch = everythingVisible();
    patch[P::Analog] = 1.0f; patch[P::SineLevel] = 0.0f; patch[P::Flt1Res] = 1.0f; patch[P::Flt2Res] = 0.0f;
    w.processor.setPatch (patch);
    w.processor.markAsLoaded();
    auto wear = [&] (Skin s) { keep.settings->change ([s] (Settings::Values& v) { v.skin = s; }); return w.picture(); };
    const auto classic = w.picture(), modern = wear (Skin::Modern);
    for (auto [from, to] : { std::pair { 0, 40 }, { 45, 275 }, { 279, 359 }, { 364, 482 }, { 485, 514 } })
    {
        INFO ("linhas " << from << " a " << to);
        CHECK_FALSE (same (classic, modern, from, to));
        CHECK (brightness (modern, Rect::leftTopRightBottom (0, (float) from, 700, (float) to)) < 0.30f);                     // grafite: claras, so as letras e as luzes
    }

    // ---- o anel acende ate o valor, nas cores da skin
    auto blue = [] (juce::Colour c) { return c.getBlue() > c.getRed() + 90 && c.getBlue() > 160; };
    auto ring = [&] (const juce::Image& i, Point c, float radius, float degrees) { return blue (i.getPixelAt (juce::roundToInt (c.x + radius * std::sin (juce::degreesToRadians (degrees)) - 0.5f), juce::roundToInt (c.y - radius * std::cos (juce::degreesToRadians (degrees)) - 0.5f))); };
    CHECK (ring (modern, place::analog, 18.8f, 90.0f));      CHECK_FALSE (ring (modern, place::sine, 18.8f, -90.0f));
    CHECK (ring (modern, place::res1, 18.6f, 60.0f));        CHECK_FALSE (ring (modern, place::res2, 18.6f, -60.0f));
    w.click (place::poly);
    const auto lamps = w.picture();
    auto at = [&] (float x) { return lamps.getPixelAt (juce::roundToInt (x - 0.5f), 57).getBrightness(); };
    CHECK (at (place::poly.x) > 0.9f);
    CHECK (std::fabs (at (place::poly.x - 5.5f) - at (place::poly.x - 6.5f)) < 0.08f);                                       // o brilho da luz nao e cortado pela borda do botao

    // ---- as paginas acompanham
    auto pages = [&]
    {
        std::vector<float> seen;
        const Rect all (0, 40, 700, 474);
        w.panel().setAdvancedVisible (true);   seen.push_back (brightness (w.picture(), all)); w.panel().setAdvancedVisible (false);
        w.panel().showHelp (false);            seen.push_back (brightness (w.picture(), all)); w.panel().helpPage().keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
        w.panel().welcomePage().open (ui::WelcomePage::View::Steps);   seen.push_back (brightness (w.picture(), all)); w.panel().welcomePage().setVisible (false);
        return seen;
    };
    for (float light : pages()) CHECK (light < 0.35f);
    wear (Skin::Classic);
    for (float light : pages()) CHECK (light > 0.45f);
    w.processor.setPatch (patch);
    w.processor.markAsLoaded();
    CHECK (same (classic, w.picture()));
}

TEST_CASE ("Idioma: muda menus, janelas e ajustes, e nao muda o que esta escrito no painel", "[interface][idioma]")
{
    OwnFolder own;
    const WithSettings keep;
    Window w;
    std::vector<MenuItem> menu;
    auto readMenu = [&] { w.answer = [&menu] (const juce::PopupMenu& m) { menu = itemsOf (m); return 0; }; w.click (Bar::Menu); return menu; };
    const auto portuguese = readMenu();
    const auto before = w.picture();
    w.commands().about();
    const auto text = w.dialog().shownText();
    w.dialog().close();
    w.panel().setAdvancedVisible (true);
    const auto page = w.picture();
    w.panel().setAdvancedVisible (false);

    keep.settings->change ([] (Settings::Values& v) { v.language = Settings::LanguageChoice::English; });
    w.panel().refreshNow();
    const auto english = readMenu();
    REQUIRE (portuguese.size() == english.size());
    CHECK (find (portuguese, "Salvar como") != nullptr);
    CHECK (find (english, "Save as") != nullptr);
    CHECK (find (portuguese, utf8 ("Modulação")) != nullptr);
    CHECK (find (english, "Modulation") != nullptr);
    CHECK (find (english, "Salvar") == nullptr);
    CHECK (find (portuguese, "Factory presets 1") != nullptr);
    CHECK (find (english, "Factory presets 1") != nullptr);
    for (const auto& i : english) for (const char* accent : { "ã", "ç", "õ", "á", "é", "í", "ó", "ú" }) { INFO (i.text.toStdString()); CHECK_FALSE (i.text.contains (utf8 (accent))); }
    CHECK (same (before, w.picture(), 40));                                          // o painel e o mesmo nos dois idiomas
    w.commands().about();
    CHECK (w.dialog().shownText() != text);
    CHECK (w.dialog().shownText().contains ("not an Apple product"));
    w.dialog().close();
    w.panel().setAdvancedVisible (true);
    CHECK_FALSE (same (page, w.picture(), 40));
}

TEST_CASE ("Ajuda: aparece com o mouse parado, some quando ele anda e pode ser desligada", "[interface][ajuda]")
{
    const WithSettings keep;
    Window w;
    auto& panel = w.panel();
    Point mouse = place::cut1;
    panel.mousePosition = [&] { return mouse; };
    double now = 10.0;
    panel.tick (now);
    panel.tick (now += 0.4);
    CHECK (panel.tipShown() == ui::tip::None);
    panel.tick (now += 0.3);                                                         // pouco mais de meio segundo parado
    CHECK (panel.tipShown() == P::Flt1Cut);
    const auto helping = w.picture (1.0f, false);
    mouse = { 3, 3 };
    panel.tick (now += 0.1);
    CHECK_FALSE (same (helping, w.picture (1.0f, false)));
    CHECK (panel.tipShown() == ui::tip::None);

    // depois da primeira, a do proximo controle vem na hora, mesmo passando por um lugar sem dica
    mouse = place::res1;
    panel.tick (now += 0.03);
    CHECK (panel.tipShown() == P::Flt1Res);
    mouse = place::volume;
    panel.tick (now += 0.03);
    CHECK (panel.tipShown() == P::Volume);
    // longe dos controles por mais tempo, a espera recomeca
    mouse = { 3, 3 };
    panel.tick (now += 0.1); panel.tick (now += 2.0);
    mouse = place::cut1;
    panel.tick (now += 0.05);
    CHECK (panel.tipShown() == ui::tip::None);
    panel.tick (now += 0.7);
    CHECK (panel.tipShown() == P::Flt1Cut);
    // quem esta mexendo no controle nao precisa da dica dele
    w.press (mouse);
    panel.tick (now += 0.05);
    CHECK (panel.tipShown() == ui::tip::None);
    w.pull (mouse.translated (0, 10));
    w.letGo();
    panel.tick (now += 0.6); panel.tick (now += 0.7); panel.tick (now += 1.0);
    CHECK (panel.tipShown() == ui::tip::None);

    mouse = w.panel().topBar().areaOf (Bar::Advanced).getCentre();
    panel.tick (now += 0.1); panel.tick (now += 3.0);
    CHECK (panel.tipShown() == ui::tip::Advanced);
    w.commands().about();                                                            // uma janela aberta esconde a ajuda
    panel.tick (now += 0.1); panel.tick (now += 5.0);
    CHECK (panel.tipShown() == ui::tip::None);
    w.dialog().close();

    keep.settings->change ([] (Settings::Values& v) { v.tips = false; });
    panel.tick (now += 0.1); panel.tick (now += 5.0); panel.tick (now += 5.0);
    CHECK (panel.tipShown() == ui::tip::None);
}

TEST_CASE ("Ajuda: todo controle tem explicacao, nos dois idiomas", "[interface][ajuda][idioma]")
{
    const WithSettings keep;
    Window w;
    w.processor.setPatch (everythingVisible());
    std::set<int> keys;
    auto sweep = [&]
    {
        for (int y = 1; y < 514; y += 3)
            for (int x = 1; x < 700; x += 3)
                for (auto* c = w.panel().getComponentAt (x, y); c != nullptr && c != &w.panel(); c = c->getParentComponent())
                    if (const auto* s = dynamic_cast<const ui::TipSource*> (c)) { keys.insert (s->tipAt ({ (float) x, (float) y })); break; }
    };
    for (bool modern : { false, true })
    {
        keep.settings->change ([modern] (Settings::Values& v) { v.topBar = modern ? Settings::TopBar::Modern : Settings::TopBar::Classic; });
        w.panel().refreshNow();
        for (bool router : { false, true }) { w.panel().setRouterPage (router); w.strip (router); sweep(); }
        w.panel().setAdvancedVisible (true); sweep(); w.panel().setAdvancedVisible (false);
    }
    keys.erase (ui::tip::None);
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        const bool fromPads = i >= P::Point0 && (i - P::Point0) % P::kPointFields != P::PtTime;                         // os pontos X e Y sao explicados pelo triangulo e pelo quadrado
        const bool noControl = i == P::point (0, P::PtTime) || i == P::VecCount || i == P::VecSelected || i == P::VecSustain || i == P::VecLoop;      // cliques na linha dos pontos
        if (fromPads || noControl) continue;
        INFO ("sem ajuda sob o mouse: " << es3::spec (i).id);
        CHECK (keys.count (i) == 1);
    }
    for (int k = ui::tip::Random; k <= ui::tip::Report; ++k) { INFO ("ajuda numero " << k - ui::tip::Random); CHECK (keys.count (k) == 1); }
    for (auto language : { Settings::LanguageChoice::Portuguese, Settings::LanguageChoice::English })
    {
        keep.settings->change ([language] (Settings::Values& v) { v.language = language; });
        for (int k : keys)
        {
            const auto t = ui::tipFor (k);
            INFO (k);
            CHECK (t.title.isNotEmpty());
            CHECK (t.body.length() > 10);
            CHECK (t.body.length() < 260);
        }
    }
    const auto portuguese = [&] { keep.settings->change ([] (Settings::Values& v) { v.language = Settings::LanguageChoice::Portuguese; }); return ui::tipFor (P::Glide).body; }();
    keep.settings->change ([] (Settings::Values& v) { v.language = Settings::LanguageChoice::English; });
    CHECK (ui::tipFor (P::Glide).body != portuguese);
}

// ==================================================================== barra superior e menus
TEST_CASE ("Barra superior: setas, Compare, Bypass, Side Chain e Avancado, nas duas versoes", "[interface][presets]")
{
    OwnFolder own;
    const WithSettings keep;
    for (auto bar : { Settings::TopBar::Classic, Settings::TopBar::Modern })
    {
        keep.settings->change ([bar] (Settings::Values& v) { v.topBar = bar; });
        Window w;
        const auto& list = w.processor.presets().entries();
        REQUIRE (list.size() >= 3);
        CHECK (w.processor.presetInfo().name == list[0].name);                                          // comeca no som inicial
        w.click (Bar::Next);
        CHECK (w.processor.presetInfo().name == list[1].name);
        w.click (Bar::Next);
        w.click (Bar::Previous);
        CHECK (w.processor.presetInfo().name == list[1].name);

        const auto original = w.value (P::Flt2Cut);
        w.processor.param (P::Flt2Cut).setFromUi (0.123f);
        w.click (Bar::Compare);  CHECK (w.value (P::Flt2Cut) == Approx (original));
        w.click (Bar::Compare);  CHECK (w.value (P::Flt2Cut) == Approx (0.123f));

        w.click (Bar::Bypass);   CHECK (w.processor.bypassParameter().get());
        w.click (Bar::Bypass);   CHECK_FALSE (w.processor.bypassParameter().get());

        // Side Chain: as setas e o menu fazem a mesma escolha. Sem a entrada ligada no host, uma janela explica como liga-la
        const bool wanted = w.processor.sideChainWanted();
        w.clickArrow (Bar::Side, 1);
        CHECK (w.messages.contains ("Side Chain"));
        CHECK (w.dialog().isOpen());                                                                    // o aviso aparece dentro do proprio painel
        w.dialog().keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
        CHECK_FALSE (w.dialog().isOpen());
        REQUIRE (enableSideChain (w.processor));
        w.processor.setSideChainWanted (wanted);
        for (int arrow : { 1, -1 })
        {
            const bool before = w.processor.sideChainWanted();
            w.clickArrow (Bar::Side, arrow);
            CHECK (w.processor.sideChainWanted() != before);
        }
        w.choose (Bar::Side, 1);  CHECK_FALSE (w.processor.sideChainWanted());
        w.choose (Bar::Side, 2);  CHECK (w.processor.sideChainWanted());
        CHECK_FALSE (w.dialog().isOpen());

        w.click (Bar::Advanced); CHECK (w.panel().advancedVisible());                                   // um clique troca de tela, outro volta
        w.click (Bar::Advanced); CHECK_FALSE (w.panel().advancedVisible());

        if (bar == Settings::TopBar::Modern)
        {
            w.choose (Bar::View, 500 + 125);
            CHECK (w.editor->getWidth() == 875);
            for (int size : { 126, 127 }) { w.clickArrow (Bar::View, 1); CHECK (w.editor->getWidth() == size * 7); }
            for (int size : { 126, 125, 124 }) { w.clickArrow (Bar::View, -1); CHECK (w.editor->getWidth() == size * 7); }
            w.choose (Bar::View, 500 + 100);
            w.click (Bar::Copy);
            if (ui::Commands::canPaste())                                                               // servidores sem tela nao tem area de transferencia
            {
                w.processor.presets().reset();
                w.click (Bar::Paste);
                CHECK (w.value (P::Flt2Cut) == Approx (0.123f));
            }
        }
    }
}

TEST_CASE ("Menu de presets: os itens na ordem combinada, as abas do usuario e as de fabrica", "[interface][presets]")
{
    OwnFolder own;
    Window w;
    for (const char* path : { "Colecao do forum/Bass/Grave.es3", "Colecao do forum/Pads/Neblina.es3", "Colecao do forum/Synths/Lead.es3", "Solto.es3" })
        put (userfolder::presets().getChildFile (path), std::string ("ES3 preset\nvolume = -7\n"));
    std::vector<MenuItem> menu;
    w.answer = [&menu] (const juce::PopupMenu& m) { menu = itemsOf (m); return idOf (m, "Neblina"); };
    w.click (Bar::Menu);
    CHECK (w.processor.presetInfo().name == "Neblina");
    CHECK (w.value (P::Volume) == Approx (-7));

    // o conteudo de um item: os textos do nivel logo abaixo dele
    auto inside = [&menu] (const char* title)
    {
        juce::StringArray found;
        for (size_t i = 0; i < menu.size(); ++i)
            if (menu[i].text == utf8 (title) && menu[i].submenu)
            {
                for (size_t k = i + 1; k < menu.size() && menu[k].depth > menu[i].depth; ++k) if (menu[k].depth == menu[i].depth + 1) found.add (menu[k].text);
                break;
            }
        return found;
    };
    auto expected = [] (std::initializer_list<const char*> names) { juce::StringArray s; for (const char* n : names) s.add (utf8 (n)); return s; };
    juce::StringArray top;
    for (const auto& i : menu) if (i.depth == 0) top.add (i.text);
    CHECK (top == expected ({ "Próximo", "Anterior", "Copiar", "Colar", "Carregar…", "Salvar", "Salvar como", "Soundbanks", "Importar", "Mostrar a pasta do usuário", "Init", "Tamanho da janela",
                              "Colecao do forum", "Solto", "Factory presets 1", "Factory presets 2", "Sobre", "Ajuda", "Relatar um problema…" }));
    CHECK (inside ("Salvar como") == expected ({ ".es3…", ".pst (Logic)…", "Preset padrão" }));
    const auto banks = expected ({ "Importar soundbank…", "Criar soundbank…", "Guardar o som atual em", "Exportar" });
    CHECK (inside ("Soundbanks") == banks);
    CHECK (inside ("Soundbank") == banks);
    CHECK (inside ("Importar") == expected ({ "Pasta de presets…", "Arquivos ou ZIP…", "Soundbank", "Restaurar os presets de fábrica" }));
    CHECK (inside ("Colecao do forum") == expected ({ "Bass", "Pads", "Synths" }));                    // as sessoes ficam dentro das abas
    CHECK (inside ("Factory presets 1").contains (utf8 ("Modulação")));

    auto pick = [&w] (const char* text) { w.answer = [text] (const juce::PopupMenu& m) { return idOf (m, utf8 (text)); }; w.click (Bar::Menu); };
    pick ("Mostrar a pasta do usuário");
    CHECK (w.shown == userfolder::root());
    CHECK (userfolder::presets().isDirectory());
    pick ("150 %");
    CHECK (w.editor->getWidth() == 1050);
    pick ("Init");
    CHECK (w.processor.presetInfo().factory);
    const auto first = w.processor.presetInfo().name;
    pick ("Próximo");
    CHECK (w.processor.presetInfo().name != first);
    pick ("Anterior");
    CHECK (w.processor.presetInfo().name == first);
    pick ("Sobre");
    CHECK (w.dialog().isOpen());
    CHECK (w.dialog().shownText().contains ("gratuito"));
    w.dialog().close();
    pick ("Ajuda");
    CHECK (w.panel().helpPage().isVisible());
    CHECK (w.panel().helpPage().topic() == 0);
}

TEST_CASE ("Preset padrao: salvo pelo menu, vale para cada ES3 novo e pode ser removido", "[interface][presets]")
{
    OwnFolder own;
    Window w;
    auto pick = [&w] (const char* text) { w.answer = [text] (const juce::PopupMenu& m) { return idOf (m, utf8 (text)); }; w.click (Bar::Menu); };
    const auto factoryVolume = w.value (P::Volume);
    w.processor.param (P::Volume).setFromUi (-13.0f);
    pick ("Preset padrão");
    CHECK (w.dialog().shownText().contains (w.processor.presets().currentName()));
    w.dialog().close();
    {
        ES3Processor fresh;
        CHECK (fresh.param (P::Volume).get() == Approx (-13.0f));
        CHECK_FALSE (fresh.isEdited());
        CHECK_FALSE (fresh.canUndo());                                                                  // comecar nao e uma mudanca
        fresh.presets().reset();                                                                        // Init continua sendo o som inicial de fabrica
        CHECK (fresh.param (P::Volume).get() == Approx (factoryVolume));
    }
    w.processor.presets().defaultFile().replaceWithText ("estragado");
    { ES3Processor fresh; CHECK (fresh.param (P::Volume).get() == Approx (factoryVolume)); }
    pick ("Remover o preset padrão");
    CHECK_FALSE (w.processor.presets().defaultFile().exists());
    CHECK (w.messages.contains (utf8 ("Preset padrão removido")));
}

TEST_CASE ("Salvar: por cima, como .es3 e como .pst", "[interface][presets][pst]")
{
    OwnFolder own;
    Window w;
    std::vector<MenuItem> menu;
    auto pick = [&] (const char* text) { w.answer = [&menu, text] (const juce::PopupMenu& m) { menu = itemsOf (m); return idOf (m, utf8 (text)); }; w.click (Bar::Menu); };
    w.processor.param (P::Volume).setFromUi (-8.0f);
    const auto target = userfolder::presets().getChildFile ("Meu som.es3");
    w.files = { target };
    pick ("Salvar");                                                                                     // o som ainda nao veio de um arquivo: pergunta onde
    CHECK (w.suggested.getParentDirectory() == userfolder::presets());
    REQUIRE (target.existsAsFile());
    w.processor.param (P::Volume).setFromUi (-9.0f);
    w.suggested = File();
    pick ("Salvar");                                                                                     // agora veio: grava por cima, sem perguntar
    CHECK (w.suggested == File());
    CHECK (target.loadFileAsString().contains ("-9"));
    CHECK_FALSE (w.processor.isEdited());
    const auto second = userfolder::presets().getChildFile ("Outro.es3");
    w.files = { second };
    pick (".es3…");
    CHECK (second.existsAsFile());

    w.processor.presets().loadFile (target);
    w.files = { own.outside.getChildFile ("Meu som") };                                                  // sem extensao, como o Windows as vezes devolve
    pick (".pst (Logic)");
    CHECK (w.suggested.getFileName() == "Meu som.pst");
    CHECK (own.outside.getChildFile ("Meu som.pst").existsAsFile());
    CHECK (w.messages.contains ("Preset salvo em .pst"));
    w.dialog().close();
    w.processor.presets().reset();
    w.files = { own.outside.getChildFile ("Meu som.pst") };
    pick ("Carregar");
    CHECK (w.value (P::Volume) == Approx (-9).margin (0.01));
}

TEST_CASE ("Soundbank criado pelo menu: nome, som guardado, exportar e importar", "[interface][presets][soundbank]")
{
    OwnFolder own;
    Window w;
    auto pick = [&] (const char* text) { w.answer = [text] (const juce::PopupMenu& m) { return idOf (m, utf8 (text)); }; w.click (Bar::Menu); };
    auto folders = [] { return userfolder::presets().getNumberOfChildFiles (juce::File::findDirectories); };
    pick ("Criar soundbank");
    REQUIRE (w.dialog().isOpen());
    const int before = folders();
    w.type ("  ");
    w.dialog().field()->onReturnKey();                                                                   // nome vazio: a janela explica e continua aberta
    CHECK (w.dialog().isOpen());
    CHECK (folders() == before);
    w.type ("Viagem");
    w.dialog().field()->onReturnKey();                                                                   // o campo chama a proxima janela, que toma o lugar dele
    deliverMessages();
    REQUIRE (w.dialog().isOpen());
    CHECK (w.dialog().shownTitle() == "Soundbank criado");
    CHECK (userfolder::presets().getChildFile ("Viagem").isDirectory());
    w.dialog().press (0);                                                                                // Guardar o som
    REQUIRE (w.dialog().field() != nullptr);
    w.type ("Primeiro");
    w.dialog().press (0);
    deliverMessages();
    CHECK_FALSE (w.dialog().isOpen());
    CHECK (userfolder::presets().getChildFile ("Viagem/Primeiro.es3").existsAsFile());

    w.files = { own.outside.getChildFile ("Viagem.es3bank") };
    w.answer = [] (const juce::PopupMenu& m)                                                             // Soundbanks > Exportar > Viagem
    {
        const auto items = itemsOf (m);
        bool exporting = false;
        for (const auto& i : items) { if (i.text == "Exportar") exporting = true; else if (exporting && i.text == "Viagem") return i.id; }
        return 0;
    };
    w.click (Bar::Menu);
    CHECK (w.messages.contains ("Soundbank exportado"));
    w.dialog().close();
    REQUIRE (own.outside.getChildFile ("Viagem.es3bank").existsAsFile());
    userfolder::presets().deleteRecursively();
    pick ("Importar soundbank");
    CHECK (userfolder::presets().getChildFile ("Viagem/Primeiro.es3").existsAsFile());
    CHECK (w.messages.contains (utf8 ("Importação concluída")));
}

TEST_CASE ("Digiwaves pelo menu do mostrador: importar a pasta, escolher uma onda e aviso de onda ausente", "[interface][digiwaves]")
{
    OwnFolder own;
    Window w;
    const Point name = place::dial[0].translated (0, 29.5f);
    std::vector<MenuItem> menu;
    auto pick = [&] (const char* text) { w.answer = [&menu, text] (const juce::PopupMenu& m) { menu = itemsOf (m); return text[0] != 0 ? idOf (m, utf8 (text)) : 0; }; w.click (name); };
    pick ("");
    REQUIRE (find (menu, "Nativas do ES3") != nullptr);
    REQUIRE (find (menu, "Importadas") != nullptr);
    CHECK_FALSE (find (menu, "Importadas")->enabled);

    // um .pst aberto antes de importar: a onda certa fica escrita no mostrador e no menu
    const auto pst = put (own.outside.getChildFile ("Som.pst"), pstWithWave (37));
    w.panel().filesDropped ({ pst.getFullPathName() }, 0, 0);
    deliverMessages();
    CHECK (w.messages.contains ("Preset convertido"));
    w.dialog().close();
    pick ("");
    CHECK (menu[0].text.contains (utf8 (es3::es2DigiwaveNames()[37])));
    CHECK (menu[0].text.contains (utf8 ("não está importada")));

    putEs2Set (own.outside.getChildFile ("Digiwaves do forum/ES2"));
    w.files = { own.outside.getChildFile ("Digiwaves do forum") };
    w.messages.clear();
    pick ("Importar uma pasta de Digiwaves");
    CHECK (w.messages.contains (utf8 ("Importação concluída")));
    CHECK (w.lastText.contains (utf8 ("ondas padrão")));
    w.dialog().close();
    CHECK_FALSE (w.processor.digiwaveMissing (0));
    pick (es3::es2DigiwaveNames()[60]);
    CHECK (find (menu, "Digiwaves do forum") != nullptr);
    CHECK (find (menu, "Digiwaves do forum")->depth == 1);                                              // Importadas > nome da pasta
    CHECK (w.processor.digiwave (0) == es3::DigiwaveRef { es3::kEs2Bank, es3::es2DigiwaveNames()[60] });
    pick ("5  ");                                                                                        // uma nativa, pelo numero
    CHECK (w.processor.digiwave (0) == es3::DigiwaveRef { {}, es3::digiwaveNames()[4] });
    pick ("Mostrar a pasta");
    CHECK (w.shown == userfolder::digiwaves());
}

TEST_CASE ("Arquivos arrastados para a janela: .es3, .pst, pastas, ZIPs e ondas", "[interface][presets][pst][digiwaves]")
{
    OwnFolder own;
    Window w;
    auto& panel = w.panel();
    auto drop = [&] (const File& f) { w.messages.clear(); w.dialog().close(); panel.filesDropped ({ f.getFullPathName() }, 0, 0); deliverMessages(); };
    PstBuilder b;
    b[36] = -13;
    const auto clean = put (own.outside.getChildFile ("Pasta/Limpo.pst"), b.build (PstBuilder::Format::Little));
    CHECK (panel.isInterestedInFileDrag ({ clean.getFullPathName() }));
    CHECK (panel.isInterestedInFileDrag ({ own.outside.getFullPathName() }));
    CHECK (panel.isInterestedInFileDrag ({ own.outside.getChildFile ("ondas.zip").getFullPathName() }));
    CHECK (panel.isInterestedInFileDrag ({ own.outside.getChildFile ("onda.aif").getFullPathName() }));
    CHECK_FALSE (panel.isInterestedInFileDrag ({ own.outside.getChildFile ("texto.docx").getFullPathName() }));

    drop (clean);
    CHECK (w.value (P::Volume) == Approx (-13)); CHECK (w.messages.isEmpty());
    drop (put (own.outside.getChildFile ("Pasta/Com Digiwave.pst"), pstWithWave (12, -14.0f)));
    CHECK (w.value (P::Volume) == Approx (-14)); CHECK (w.messages.contains ("Preset convertido"));

    // uma pasta com presets e ondas juntos: cada um vai para o seu lugar
    putEs2Set (own.outside.getChildFile ("Pasta/Ondas"));
    drop (own.outside.getChildFile ("Pasta"));
    CHECK (w.messages.contains (utf8 ("Importação concluída")));
    CHECK (w.lastText.contains ("2 presets importados"));
    CHECK (w.lastText.contains ("100 Digiwaves importadas"));
    CHECK (userfolder::presets().getChildFile ("Pasta").getNumberOfChildFiles (File::findFiles) == 2);
    CHECK_FALSE (w.processor.digiwaveMissing (0));

    drop (put (own.outside.getChildFile ("quebrado.pst"), std::string ("nada")));
    CHECK (w.messages.size() == 1); CHECK (w.value (P::Volume) == Approx (-14));
    own.outside.getChildFile ("Vazia").createDirectory();
    drop (own.outside.getChildFile ("Vazia"));
    CHECK (w.messages.contains ("Nada para importar"));
}

TEST_CASE ("O que muda na pasta pelo Explorador aparece no ES3 aberto", "[interface][pastas]")
{
    OwnFolder own;
    Window w;
    auto& m = w.processor.presets();
    CHECK (m.user().folders.empty());
    deliverMessages (100);                                                                              // o vigia comeca a olhar
    put (userfolder::presets().getChildFile ("Nova/um.es3"), std::string ("ES3 preset\n"));
    putEs2Set (userfolder::digiwaves().getChildFile ("Ondas"));
    for (int i = 0; i < 80 && (m.user().folders.empty() || ! w.processor.digiwaveLibrary().hasEs2()); ++i) deliverMessages (100);
    REQUIRE (m.user().folders.size() == 1);
    CHECK (m.user().folders[0].title == "Nova");
    CHECK (w.processor.digiwaveLibrary().hasEs2());
    CHECK (w.processor.digiwave (0).bank == es3::kEs2Bank);
}

// ==================================================================== aviso de versao nova e manual
TEST_CASE ("Versao nova: avisa quando ela sai, mesmo com o ES3 ja aberto, abre a pagina do projeto e pode ser ignorada", "[interface][versao]")
{
    const WithSettings keep;
    const auto saved = Settings::file().getSiblingFile ("Versao nova.xml");
    saved.deleteFile();
    int asked = 0;
    juce::String answer = "{ \"tag_name\": \"v99.2.0\", \"html_url\": \"https://exemplo.invalido/\" }";
    UpdateNotice::source() = [&] { ++asked; return answer; };
    struct Quiet { ~Quiet() { UpdateNotice::source() = [] { return juce::String(); }; } } quiet;
    juce::SharedResourcePointer<UpdateNotice> notice;                                // continua vivo entre uma janela e outra
    // o tempo passa: desloca as horas do que ficou anotado
    auto rewind = [&] (double hoursAgo)
    {
        auto xml = juce::parseXML (saved);
        if (xml == nullptr) return;
        for (const char* when : { "checked", "shown" })
            if (const auto t = xml->getStringAttribute (when).getLargeIntValue(); t > 0) xml->setAttribute (when, juce::String (t - (juce::int64) (hoursAgo * 3600.0 * 1000.0)));
        xml->writeTo (saved);
    };
    {
        Window w;
        notice->finish();
        CHECK (asked == 1);
        w.panel().tick (10.0);
        REQUIRE (w.dialog().isOpen());
        CHECK (w.dialog().shownTitle() == utf8 ("Nova versão do ES3"));
        CHECK (w.dialog().shownText().contains ("99.2.0"));
        CHECK (w.dialog().shownText().contains (JucePlugin_VersionString));
        w.dialog().press (0);                                                       // Baixar: sempre a pagina do projeto, nunca um endereco que veio na resposta
        CHECK (w.page == UpdateNotice::kDownloadPage);
        w.panel().tick (11.0);
        CHECK_FALSE (w.dialog().isOpen());
        w.commands().about();                                                       // "Sobre" tambem oferece a versao nova
        w.dialog().press (3);
        CHECK (w.page == UpdateNotice::kDownloadPage);
    }
    {
        Window w;                                                                   // logo depois, nem pergunta nem avisa de novo
        notice->finish();
        w.panel().tick (20.0);
        CHECK (asked == 1);
        CHECK_FALSE (w.dialog().isOpen());
    }
    rewind (1);
    {
        // uma janela aberta ha horas. A versao 99.3.0 sai no mesmo dia: a janela descobre sozinha, sem ser fechada
        Window w;
        notice->finish();
        double clock = 1000.0;
        int attention = 0;
        w.panel().callAttention = [&] { ++attention; };
        w.panel().tick (clock);
        CHECK (asked == 2);
        CHECK_FALSE (w.dialog().isOpen());                                          // a 99.2.0 ja foi mostrada hoje
        answer = "{ \"tag_name\": \"v99.3.0\" }";
        for (int minute = 0; minute < 29; ++minute) { w.panel().tick (clock += 60.0); notice->finish(); }
        CHECK (asked == 2);                                                         // antes da meia hora, nenhuma pergunta
        rewind (0.51);
        for (int i = 0; i < 30; ++i) w.panel().tick (clock += 1.0);
        CHECK (asked == 2);                                                         // olha a anotacao uma vez por minuto, nao a cada quadro
        w.panel().tick (clock += 31.0);
        notice->finish();
        CHECK (asked == 3);
        w.panel().showReport();
        w.panel().tick (clock += 0.03);
        CHECK_FALSE (w.dialog().isOpen());                                          // nunca por cima de quem esta escrevendo
        w.panel().reportPage().press (ui::ReportPage::Close);
        w.panel().tick (clock += 0.03);
        REQUIRE (w.dialog().isOpen());
        CHECK (w.dialog().shownText().contains ("99.3.0"));
        CHECK (attention == 1);
        w.dialog().press (1);                                                       // Mais tarde
        for (int hour = 0; hour < 3; ++hour) { rewind (1); w.panel().tick (clock += 3600.0); notice->finish(); w.panel().tick (clock += 0.03); }
        CHECK (asked == 6);
        CHECK_FALSE (w.dialog().isOpen());                                          // a mesma versao, no mesmo dia
        rewind (22);
        w.panel().tick (clock += 3600.0);
        notice->finish();
        w.panel().tick (clock += 0.03);
        CHECK (w.dialog().isOpen());                                                // no dia seguinte, lembra mais uma vez
        w.dialog().press (1);
    }
    rewind (25);
    {
        Window w;                                                                   // no dia seguinte, avisa mais uma vez
        notice->finish();
        w.panel().tick (30.0);
        REQUIRE (w.dialog().isOpen());
        w.dialog().press (2);                                                       // Ignorar esta
    }
    rewind (25);
    {
        Window w;
        notice->finish();
        w.panel().tick (40.0);
        CHECK_FALSE (w.dialog().isOpen());
        keep.settings->change ([] (Settings::Values& v) { v.updates = false; });
    }
    rewind (25);
    {
        const int before = asked;
        Window w;                                                                   // desligado em Avancado: nem pergunta
        notice->finish();
        CHECK (asked == before);
    }
    CHECK (UpdateNotice::isNewer ("1.10.0", "1.9.9"));
    CHECK (UpdateNotice::isNewer ("2.0", "1.9.9"));
    CHECK (UpdateNotice::isNewer ("1.5.3.1", "1.5.3"));
    CHECK_FALSE (UpdateNotice::isNewer ("1.5.3", "1.5.3"));
    CHECK_FALSE (UpdateNotice::isNewer ("1.5.0", "1.5.3"));
    CHECK_FALSE (UpdateNotice::isNewer ("", "1.5.3"));
    saved.deleteFile();
}

TEST_CASE ("Manual e termos de uso: completos nos dois idiomas, sem letras trocadas, e fecham de volta no painel", "[interface][ajuda][idioma]")
{
    const WithSettings keep;
    Window w;
    std::array<juce::String, 2> terms;
    for (bool english : { false, true })
    {
        keep.settings->change ([english] (Settings::Values& v) { v.language = english ? Settings::LanguageChoice::English : Settings::LanguageChoice::Portuguese; });
        const auto topics = ui::helpTopics();
        REQUIRE (topics.size() >= 15);
        juce::String all;
        for (const auto& t : topics)
        {
            INFO (t.title);
            CHECK (t.title.isNotEmpty());
            CHECK (t.items.size() >= 2);
            all << t.title << "\n";
            for (const auto& i : t.items)
            {
                CHECK ((i.title.isNotEmpty() || i.body.isNotEmpty()));
                if (i.kind == ui::HelpItem::Entry) { INFO (i.title << ": " << i.body); CHECK (i.title.isNotEmpty()); CHECK (i.body.length() > 8); }
                all << i.title << "\n" << i.body << "\n";
            }
        }
        for (const char* wrong : { "Ã", "â€", "Â", "\xef\xbf\xbd" }) { INFO (wrong); CHECK_FALSE (all.contains (utf8 (wrong))); }        // texto lido na codificacao errada
        if (english) for (const char* accent : { "ã", "ç", "õ" }) CHECK_FALSE (all.contains (utf8 (accent)));
        for (const auto& i : topics.back().items) terms[english ? 1 : 0] << i.title << "\n" << i.body << "\n";
        CHECK (terms[english ? 1 : 0].contains ("Apple"));
        CHECK (terms[english ? 1 : 0].contains ("AGPL"));

        w.panel().refreshNow();
        const auto panel = w.picture();
        w.panel().showHelp (false);
        auto& page = w.panel().helpPage();
        CHECK (page.isVisible());
        auto last = w.picture();
        for (int i = 1; i < (int) page.topics().size(); ++i)
        {
            page.choose (i);
            CHECK (page.topic() == i);
            CHECK (page.pageHeight() > 60.0f);
            const auto now = w.picture();
            CHECK_FALSE (same (last, now, 60));
            last = now;
        }
        page.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
        CHECK_FALSE (page.isVisible());
        CHECK (same (panel, w.picture()));
        w.commands().about();
        w.dialog().press (2);                                                       // Termos de uso
        CHECK (page.isVisible());
        CHECK (page.topic() == (int) page.topics().size() - 1);
        w.click (Bar::Advanced);                                                    // a pagina avancada toma o lugar dela
        CHECK_FALSE (page.isVisible());
        w.click (Bar::Advanced);
    }
    CHECK (terms[0] != terms[1]);
}

// ==================================================================== relatar um problema
TEST_CASE ("Relatar um problema: o computador so e lido se o usuario pedir, e tudo vai para o GitHub em um texto so", "[interface][relato]")
{
    OwnFolder own;
    const WithSettings keep;
    using R = ui::ReportPage;
    Window w;
    const auto panel = w.picture();
    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, utf8 ("Relatar um problema…")); };
    w.click (Bar::Menu);
    auto& page = w.panel().reportPage();
    REQUIRE (page.isVisible());
    CHECK_FALSE (same (panel, w.picture()));
    for (int i = 0; i < R::kFields; ++i) { INFO (i); CHECK (page.field (i).isEmpty() == (i != R::Program)); }         // so a versao do proprio ES3

    // sem relato, nada sai daqui
    page.press (R::Send);
    CHECK (page.complaining());
    CHECK (page.isVisible());
    CHECK (w.page.isEmpty());
    page.field (R::Story).setText (utf8 ("Cliquei em Colar & o som sumiu.\nEsperava ouvir 100% do som, não o silêncio."));
    deliverMessages();
    CHECK_FALSE (page.complaining());

    // o clique no botao e a permissao; cada campo continua editavel
    page.press (R::Fill);
    for (int i : { (int) R::System, (int) R::Processor, (int) R::Program }) { INFO (i); CHECK (page.field (i).getText().isNotEmpty()); }
    CHECK (page.field (R::Program).getText().contains (JucePlugin_VersionString));
    page.field (R::Machine).setText ("Marca & Modelo");
    page.field (R::System).clear();
    CHECK_FALSE (page.text().contains ("Sistema operacional"));                         // o que ficou vazio nao aparece

    const auto text = page.text();
    page.press (R::Send);
    CHECK_FALSE (page.isVisible());
    CHECK (w.page.startsWith (juce::String (UpdateNotice::kProjectPage) + "/issues/new?"));
    CHECK (w.page.length() < 8000);
    const juce::URL sent (w.page);
    REQUIRE (sent.getParameterNames() == juce::StringArray ("title", "body"));
    CHECK (sent.getParameterValues()[0] == "Cliquei em Colar & o som sumiu.");          // sem resumo, vale a primeira linha
    CHECK (sent.getParameterValues()[1] == text);
    for (const char* part : { "Cliquei em Colar & o som sumiu.", "100% do som, não o silêncio", "Marca & Modelo", JucePlugin_VersionString }) { INFO (part); CHECK (text.contains (utf8 (part))); }
    REQUIRE (w.dialog().isOpen());
    CHECK (w.dialog().shownText().contains ("GitHub"));
    w.dialog().close();
    CHECK (same (panel, w.picture()));

    // reaberta, a pagina guarda o que foi escrito. Um relato que nao cabe no endereco avisa que o resto foi copiado
    w.panel().showReport();
    CHECK (page.text() == text);
    page.field (R::Title).setText ("Resumo");
    page.field (R::Story).setText (juce::String::repeatedString (utf8 ("palavras com acentuação; "), 700));
    page.press (R::Send);
    const juce::URL longer (w.page);
    CHECK (w.page.length() < 8000);
    CHECK (w.page.length() > 7000);
    CHECK (longer.getParameterValues()[0] == "Resumo");
    CHECK (longer.getParameterValues()[1].contains ("Ctrl+V"));
    w.dialog().close();

    // Avancado toma o lugar dela, e Esc fecha
    w.panel().showReport();
    w.click (Bar::Advanced);
    CHECK_FALSE (page.isVisible());
    CHECK (w.panel().advancedVisible());
    w.click (Bar::Advanced);
    w.panel().showReport();
    page.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
    CHECK_FALSE (page.isVisible());
}

// ==================================================================== janelas e pagina avancada
TEST_CASE ("O nome ES3 do painel abre as informacoes, com os criadores", "[interface][janelas]")
{
    Window w;
    const auto before = w.picture();
    auto* name = w.under (place::brand.getCentre());
    REQUIRE (name != nullptr);
    name->mouseEnter (Window::event (*name, {}, {}, {}, 0, false));                                     // o nome muda de cor com o mouse em cima
    const auto hovering = w.picture();
    CHECK_FALSE (same (before, hovering));
    int green = 0;
    for (int y = 70; y < 90; ++y) for (int x = 460; x < 500; ++x) { const auto c = hovering.getPixelAt (x, y); green += c.getGreen() > c.getBlue() + 50 && c.getGreen() > c.getRed() ? 1 : 0; }
    CHECK (green > 40);
    name->mouseExit (Window::event (*name, {}, {}, {}, 0, false));
    CHECK (same (before, w.picture()));

    w.click (place::brand.getCentre());
    REQUIRE (w.dialog().isOpen());
    CHECK (w.dialog().shownTitle().contains (JucePlugin_VersionString));
    CHECK (w.dialog().shownText().contains ("gratuito"));
    CHECK (w.dialog().shownText().contains (utf8 ("Não é um produto da Apple")));
    CHECK_FALSE (same (before, w.picture()));
    w.dialog().keyPressed (juce::KeyPress (juce::KeyPress::returnKey));
    CHECK_FALSE (w.dialog().isOpen());
    CHECK (same (before, w.picture()));
}

TEST_CASE ("Pagina avancada: todas as opcoes fazem alguma coisa e ficam gravadas", "[interface][ajustes]")
{
    OwnFolder own;
    const WithSettings keep;
    Window w;
    w.panel().setAdvancedVisible (true);
    w.panel().refreshNow();
    auto& page = w.panel().advancedPage();
    const auto count = page.all().size();
    CHECK (count >= 30);
    std::set<int> keys;
    for (size_t i = 0; i < count; ++i)
    {
        const auto& option = page.all()[i];
        keys.insert (option.tipKey);
        INFO ("opcao " << i << ": " << option.caption());
        if (! option.visible()) continue;
        CHECK (option.caption().isNotEmpty());
        CHECK (ui::textWidth (option.caption(), option.isLight ? 6.4f : 6.0f, option.isLight ? ui::Face::Vector : ui::Face::VectorBold) <= option.area.getWidth() - (option.isLight ? 16.0f : 4.0f));
        const bool before = option.lit && option.lit();
        w.messages.clear();
        w.shown = File();
        w.suggested = File();
        const bool available = ! option.enabled || option.enabled();
        const auto settingsBefore = keep.settings->get();
        w.click (option.area.getCentre());
        w.panel().refreshNow();
        if (! available) { CHECK (keep.settings->get() == settingsBefore); CHECK_FALSE (w.dialog().isOpen()); continue; }
        if (option.locked && option.locked())                                                       // com cadeado: so a explicacao
        {
            CHECK (keep.settings->get() == settingsBefore);
            CHECK (w.messages.size() == 1);
            CHECK (w.lastText.contains ("preset"));
            CHECK_FALSE (option.lit());
            w.dialog().close();
            continue;
        }
        if (option.tipKey == ui::tip::Report) { CHECK (w.panel().reportPage().isVisible()); w.panel().reportPage().press (ui::ReportPage::Close); continue; }
        if (option.lit) { CHECK (option.lit() == (option.isLight ? ! before : true)); }
        else CHECK ((w.shown != File() || w.suggested != File() || option.tipKey == ui::tip::Panic || option.tipKey == ui::tip::SaveDefaults));
        if (w.dialog().isOpen()) w.dialog().close();
    }
    CHECK (keys.count (ui::tip::Quality) == 1);
    const auto saved = Settings().get();                                                                // relido do arquivo
    CHECK (saved == keep.settings->get());
    CHECK (saved.quality == es3::Quality::HQ);                                                          // a ultima de cada grupo
    CHECK (saved.skin == Settings::Skin::Modern);
    CHECK (saved.topBar == Settings::TopBar::Modern);
    CHECK (saved.language == Settings::LanguageChoice::English);
    CHECK (saved.knobSpeed == 2);
    CHECK (saved.scale == Approx (3.0f));
    CHECK (w.processor.quality() == es3::Quality::HQ);

    w.drag ({ 180, 182 }, { 32, 182 });                                                                 // o trilho do Aliasing
    CHECK (w.value (P::Aliasing) == Approx (0).margin (0.001));
    w.click ({ 328, 182 });
    CHECK (w.value (P::Aliasing) == Approx (1).margin (0.001));
    w.doubleClick ({ 180, 182 });
    CHECK (w.value (P::Aliasing) == Approx (0.4f));
}

TEST_CASE ("Silenciar tudo interrompe notas presas", "[interface][midi]")
{
    Window w;
    w.processor.setPlayConfigDetails (0, 2, 48000.0, 256);
    w.processor.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> b (2, 256);
    juce::MidiBuffer m;
    for (int n : { 40, 47, 52 }) m.addEvent (juce::MidiMessage::noteOn (1, n, 1.0f), 0);
    m.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 1);
    for (int i = 0; i < 20; ++i) { w.processor.processBlock (b, m); m.clear(); }
    REQUIRE (w.processor.activeVoices() == 3);
    CHECK (w.processor.cpuLoad() > 0.0f);
    w.panel().setAdvancedVisible (true);
    for (const auto& o : w.panel().advancedPage().all()) if (o.tipKey == ui::tip::Panic) { w.click (o.area.getCentre()); break; }
    for (int i = 0; i < 40; ++i) w.processor.processBlock (b, m);
    CHECK (w.processor.activeVoices() == 0);
    CHECK (b.getMagnitude (0, 256) == 0.0f);
}

// ==================================================================== janela
TEST_CASE ("Tamanho, pagina e grupo do RND sao lembrados junto com o projeto", "[interface][estado]")
{
    const WithSettings keep;
    Window w;
    w.panel().setRouterPage (true);
    w.panel().requestScale (1.5f);
    CHECK (w.editor->getWidth() == 1050);
    CHECK (w.editor->getHeight() == 771);
    CHECK (keep.settings->get().scale == Approx (1.5f));
    {
        ES3Processor fresh;                                                                         // uma janela nova abre no ultimo tamanho escolhido
        const std::unique_ptr<juce::AudioProcessorEditor> editor (fresh.createEditor());
        CHECK (editor->getWidth() == 1050);
    }
    w.editor->setSize (1400, 1028);                                                                 // arrastar o canto
    CHECK (w.processor.uiState().scale == Approx (2.0f));
    w.editor.reset();
    CHECK (keep.settings->get().scale == Approx (2.0f));

    juce::MemoryBlock state;
    w.processor.getStateInformation (state);
    ES3Processor other;
    other.setStateInformation (state.getData(), (int) state.getSize());
    CHECK (other.uiState().scale == Approx (2.0f));
    CHECK (other.uiState().routerPage);
    keep.settings->change ([] (Settings::Values& v) { v.scale = 1.25f; });
    {
        const std::unique_ptr<juce::AudioProcessorEditor> editor (other.createEditor());
        CHECK (editor->getWidth() == 1400);                                                         // o projeto abre no tamanho dele...
    }
    CHECK (keep.settings->get().scale == Approx (1.25f));                                           // ...sem mudar a sua escolha
}

TEST_CASE ("Abrir e fechar a interface enquanto o som toca", "[interface][estabilidade]")
{
    OwnFolder own;
    const WithSettings keep;
    Window w;
    w.processor.setPlayConfigDetails (0, 2, 48000.0, 128);
    w.processor.prepareToPlay (48000.0, 128);
    std::atomic<bool> stop { false };
    std::atomic<int> bad { 0 }, blocks { 0 };
    std::thread audio ([&]
    {
        juce::AudioBuffer<float> buffer (2, 128);
        juce::Random rng (3);
        while (! stop)
        {
            juce::MidiBuffer midi;
            if (rng.nextInt (12) == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 30 + rng.nextInt (60), rng.nextFloat()), rng.nextInt (128));
            if (rng.nextInt (12) == 0) midi.addEvent (juce::MidiMessage::allNotesOff (1), rng.nextInt (128));
            w.processor.processBlock (buffer, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 128; ++i)
                    if (! std::isfinite (buffer.getSample (c, i)) || std::fabs (buffer.getSample (c, i)) > 50.0f) ++bad;
            ++blocks;
        }
    });
    juce::Random rng (7);
    for (int round = 0; round < 12; ++round)
    {
        w.open();
        keep.settings->change ([&] (Settings::Values& v)
        {
            v.skin = (Settings::Skin) rng.nextInt (3);
            v.topBar = rng.nextBool() ? Settings::TopBar::Modern : Settings::TopBar::Classic;
        });
        w.panel().setRouterPage (rng.nextBool());
        w.answer = lastChoice;
        for (int k = 0; k < 60; ++k)
        {
            const Point p (rng.nextFloat() * 700, 40 + rng.nextFloat() * 474);
            w.drag (p, p.translated (rng.nextFloat() * 60 - 30, rng.nextFloat() * 60 - 30));
            if (k % 10 == 0) { w.dialog().close(); w.panel().tick (round * 10.0 + 0.02 * k); }
        }
        if (round == 5) { putEs2Set (own.outside.getChildFile ("Ondas")); w.files = { own.outside.getChildFile ("Ondas") }; w.commands().bringIn (ui::Commands::What::Digiwaves, true); }
        if (round == 9) { userfolder::digiwaves().deleteRecursively(); w.processor.digiwaveLibrary().rescan(); }
        w.picture();
        deliverMessages (5);
        if (round % 3 == 0) w.processor.presets().step (1);
        w.processor.setQuality ((es3::Quality) (round % 3));
    }
    stop = true;
    audio.join();
    w.editor.reset();
    CHECK (bad == 0);
    CHECK (blocks > 10);
}

// ==================================================================== boas-vindas
TEST_CASE ("Boas-vindas: uma vez por instalacao e por versao, com as primeiras escolhas a mao e a lista do que mudou", "[interface][boas-vindas][idioma]")
{
    OwnFolder own;
    const WithSettings keep ([] (Settings::Values& v) { v.welcomed = {}; });
    Window w;
    auto& page = w.panel().welcomePage();
    REQUIRE (page.isVisible());
    CHECK (w.under ({ 300, 20 }) == &page);                                                             // cobre tudo, ate a barra
    using View = ui::WelcomePage::View;
    CHECK (page.view() == View::Steps);                                                                 // nenhum ES3 foi usado aqui antes

    for (size_t i = 4; i < page.all().size(); ++i)
    {
        const auto& o = page.all()[i];
        if (! o.lit) continue;
        INFO (o.caption());
        w.click (o.area.getCentre());
        w.panel().tick (0.1 * (double) i);
        CHECK (o.lit());
        for (const auto& other : page.all()) CHECK (ui::textWidth (other.caption(), 6.6f, ui::Face::UiBold) <= other.area.getWidth() - 4.0f);
        CHECK (page.isVisible());
    }
    CHECK (Settings().get().skin == Settings::Skin::Modern);
    CHECK (Settings().get().language == Settings::LanguageChoice::English);
    CHECK (Settings().get().topBar == Settings::TopBar::Modern);

    w.click (page.all()[2].area.getCentre());                                                           // abrir a ajuda
    CHECK_FALSE (page.isVisible());
    CHECK (w.panel().helpPage().isVisible());
    CHECK (keep.settings->get().welcomed == Settings::installation());
    w.open();
    CHECK_FALSE (w.panel().welcomePage().isVisible());

    // uma versao nova: a lista do que mudou vem primeiro, e um botao leva aos primeiros passos e volta
    REQUIRE (Settings::installation().endsWith (JucePlugin_VersionString));
    for (auto language : { Settings::LanguageChoice::English, Settings::LanguageChoice::Portuguese })
    {
        keep.settings->change ([language] (Settings::Values& v) { v.welcomed = Settings::installation().replace (JucePlugin_VersionString, "1.5.4"); v.language = language; });
        w.open();
        auto& news = w.panel().welcomePage();
        REQUIRE (news.isVisible());
        CHECK (news.view() == View::Changes);
        REQUIRE (news.news().items.size() > 5);
        CHECK (news.news().items.front().kind == ui::HelpItem::Heading);
        CHECK (news.news().items.front().title.endsWith (JucePlugin_VersionString));                    // toda versao tem a sua lista (Changes.cpp)
        for (size_t i = 1; i < news.news().items.size(); ++i)
        {
            const auto& item = news.news().items[i];
            INFO (item.title);
            CHECK (item.title.isNotEmpty());
            if (item.kind == ui::HelpItem::Entry) CHECK (item.body.length() > 20);
        }
        const auto listed = w.picture();
        auto& press = news.all();
        const auto toggle = std::find_if (press.begin(), press.end(), [] (const auto& o) { return o.caption() == say ("Primeiros passos", "Getting started"); });
        REQUIRE (toggle != press.end());
        CHECK (news.keyPressed (juce::KeyPress (juce::KeyPress::pageDownKey)));                         // as versoes anteriores estao mais abaixo
        CHECK_FALSE (same (listed, w.picture()));
        w.click (toggle->area.getCentre());
        CHECK (news.view() == View::Steps);
        CHECK (toggle->caption() == say ("O que mudou", "What changed"));
        const auto page1 = w.page;
        w.click ({ 620, 145 });                                                                         // o botao da outra tela nao fica escondido por baixo
        CHECK (w.page == page1);
        w.click (toggle->area.getCentre());
        CHECK (news.view() == View::Changes);
        CHECK (same (listed, w.picture(), 60));
        w.click ({ 620, 145 });
        CHECK (w.page == juce::String (UpdateNotice::kProjectPage) + "/releases");
        for (const auto& o : press) CHECK (ui::textWidth (o.caption(), 6.6f, ui::Face::UiBold) <= o.area.getWidth() - 4.0f);
    }

    keep.settings->change ([] (Settings::Values& v) { v.welcomed = "outra instalacao"; });              // o programa foi instalado de novo
    w.open();
    REQUIRE (w.panel().welcomePage().isVisible());
    CHECK (w.panel().welcomePage().keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)));
    CHECK_FALSE (w.panel().welcomePage().isVisible());

    keep.settings->change ([] (Settings::Values& v) { v.welcomed = {}; });
    w.open();
    CHECK (w.panel().welcomePage().view() == View::Changes);                                            // sem as preferencias, a pasta de presets conta que ja havia um ES3 aqui
    w.panel().welcomePage().show (View::Steps);
    w.click (w.panel().welcomePage().all()[1].area.getCentre());                                        // ver os presets
    deliverMessages (20);
    CHECK (w.menus == 1);
}

TEST_CASE ("Valores padrao do usuario: salvos na pagina avancada, usados no duplo clique e no som inicial", "[interface][ajustes]")
{
    OwnFolder own;
    const WithSettings keep;
    Window w;
    w.panel().setAdvancedVisible (true);
    auto press = [&w] (const char* caption)
    {
        for (const auto& o : w.panel().advancedPage().all()) if (o.caption() == caption) { w.click (o.area.getCentre()); w.panel().refreshNow(); w.dialog().close(); return; }
        FAIL (caption);
    };
    w.processor.param (P::Aliasing).setFromUi (0.2f);
    w.processor.param (P::VelVolume).setFromUi (0.35f);
    press ("Salvar como padrão");
    CHECK (*Settings().get().defaults[0] == Approx (0.2f).margin (0.001));
    w.processor.param (P::Aliasing).setFromUi (0.9f);
    w.doubleClick ({ 180, 182 });
    CHECK (w.value (P::Aliasing) == Approx (0.2f).margin (0.001));
    ES3Processor fresh;
    CHECK (fresh.param (P::Aliasing).get() == Approx (0.2f).margin (0.001));
    CHECK (fresh.param (P::VelVolume).get() == Approx (0.35f).margin (0.001));
    press ("Voltar aos de fábrica");
    CHECK_FALSE (Settings().get().defaults[0].has_value());
    ES3Processor again;
    CHECK (again.param (P::Aliasing).get() == Approx (0.4f));
}

// ==================================================================== paineis alternativos
namespace
{
// Abre um preset daquele sintetizador pelo mesmo caminho de qualquer outro.
void load (Window& w, es3::Synth s, const char* name = "Som")
{
    es3::Preset p;
    p.name = name;
    if (! es3::familyControls (s).empty()) p.patch = es3::familyStart (s);
    if (s != es3::Synth::Es3) p.origin = es3::synthInfo (s).key;
    juce::SystemClipboard::copyTextToClipboard (utf8 (es3::writePreset (p)));
    w.panel().commands().pasteSound();
    REQUIRE (w.processor.presetInfo().synth() == s);
}
struct Keys
{
    Window& w;
    std::set<int> down;
    double now = 1.0;
    explicit Keys (Window& x) : w (x) { w.panel().keyDown = [this] (int k) { return down.count (k) > 0; }; }
    void step()                             { w.panel().tick (now += 0.03); }
    void word (es3::Synth s)
    {
        for (const char c : std::string (es3::synthInfo (s).name)) { down = { (int) c }; step(); down.clear(); step(); }
    }
};
}

namespace
{
using Kind = ui::FacePanel::Kind;

void wear (const WithSettings& keep, Settings::Skin skin)
{
    keep.settings->change ([=] (Settings::Values& v) { v.skin = skin; });
}

// Onde se pega o controle: o cursor, a tecla ou o centro do botao.
Point grip (const ui::FaceSpot& s, float value)
{
    const float at = s.kind == Kind::List || s.kind == Kind::Row ? 0.0f : ui::placeOf (*s.control, value);
    switch (s.kind)
    {
        case Kind::Knob:   return s.centre;
        case Kind::Arc:    return ui::polar (s.centre, s.radius, s.angle (at));
        case Kind::Slider: return { s.way.getCentreX(), s.way.getBottom() - s.way.getHeight() * at };
        case Kind::Fader:  return { s.way.getX() + s.way.getWidth() * at, s.way.getCentreY() };
        case Kind::List: case Kind::Row: return s.keys[(size_t) std::max (0, s.keyOf (value))].centre;
        default: return s.area.getCentre();
    }
}

// Mexe em todos os controles dos cinco paineis, um por um, com a skin pedida.
void tryFaces (Settings::Skin skin)
{
    OwnFolder own;
    const WithSettings keep;
    wear (keep, skin);
    Window w;
    Keys keys (w);
    for (int i = 2; i < es3::kNumSynths; ++i)
    {
        const auto s = (es3::Synth) i;
        INFO ("painel " << i);
        load (w, s);
        keys.step();
        auto& face = w.panel().facePanel();
        REQUIRE (face.shown() == s);
        const auto origin = face.getPosition().toFloat();
        const auto whole = Rect (0, 0, (float) face.getWidth(), (float) face.getHeight());
        std::set<juce::String> found;
        for (const auto& spot : face.spots())
        {
            if (spot.control == nullptr) continue;
            const auto& c = *spot.control;
            INFO (c.name);
            CHECK (whole.contains (spot.area));
            CHECK (found.insert (c.name).second);
            if (spot.second != nullptr) CHECK (found.insert (spot.second->name).second);
            load (w, s);
            keys.step();
            auto value = [&] { return c.get (w.processor.getPatch()); };
            auto place = [&] { return ui::placeOf (c, value()); };
            const float before = value();
            const auto held = grip (spot, before) + origin;
            CHECK (whole.contains (held - origin));
            w.answer = [] (const juce::PopupMenu&) { return 0; };
            switch (spot.kind)
            {
                case Kind::List: case Kind::Row:
                    REQUIRE (spot.keys.size() >= 2);
                    for (size_t k = 0; k < spot.keys.size(); ++k)
                    {
                        INFO ("tecla " << k);
                        const auto& key = spot.keys[k];
                        if (key.shape.isEmpty()) { CHECK (k == 0); continue; }      // sem tecla de desligar, a acesa desliga
                        CHECK (whole.contains (key.centre));
                        CHECK (key.shape.contains (key.centre));
                        if (spot.keyOf (value()) == (int) k) continue;
                        w.click (key.centre + origin);
                        CHECK (spot.keyOf (value()) == (int) k);
                        CHECK (value() == Catch::Approx (spot.valueOf ((int) k)).margin (0.51));
                    }
                    if (spot.keys.front().shape.isEmpty())
                    {
                        w.click (spot.keys.back().centre + origin);
                        CHECK (spot.keyOf (value()) == 0);
                    }
                    break;
                case Kind::Lamp: w.click (held); CHECK (value() != before); w.click (held); CHECK (value() == before); break;
                case Kind::Span:
                {
                    // o cursor de baixo desce, o de cima sobe; cada um mexe so no seu valor
                    auto other = [&] { return spot.second->get (w.processor.getPatch()); };
                    const Rect way = spot.way.translated (origin.x, origin.y);
                    auto at = [&] (float x, float v) { return Point (way.getCentreX() + x, way.getBottom() - way.getHeight() * ui::placeOf (c, v)); };
                    { const auto patch = w.processor.getPatch(); auto apart = patch; c.set (apart, c.valueAt (0.4f)); spot.second->set (apart, spot.second->valueAt (0.6f)); w.processor.setPatch (apart); keys.step(); }
                    const float low = value(), high = other();
                    REQUIRE (ui::placeOf (c, high) - ui::placeOf (c, low) > 0.1f);
                    w.drag (at (0, low), at (0, low).translated (0, 0.3f * way.getHeight()));
                    CHECK (ui::placeOf (c, value()) == Catch::Approx (ui::placeOf (c, low) - 0.3f).margin (0.03));
                    CHECK (other() == Catch::Approx (high).margin (0.02));
                    const float now = value();
                    w.drag (at (0, high), at (0, high).translated (0, -0.3f * way.getHeight()));
                    CHECK (ui::placeOf (c, other()) == Catch::Approx (ui::placeOf (c, high) + 0.3f).margin (0.03));
                    CHECK (value() == Catch::Approx (now).margin (0.02));
                    break;
                }
                case Kind::Slider: case Kind::Fader: case Kind::Arc:
                {
                    // o cursor acompanha o mouse
                    const float start = place(), to = start < 0.5f ? start + 0.25f : start - 0.25f;
                    const Point away = spot.kind == Kind::Arc ? ui::polar (spot.centre, spot.radius, spot.angle (to)) + origin
                                     : spot.kind == Kind::Slider ? held.translated (0, (start - to) * spot.way.getHeight()) : held.translated ((to - start) * spot.way.getWidth(), 0);
                    w.drag (held, away);
                    const float slack = c.isStepped() ? 0.5f / std::max (1.0f, c.max - c.min) : 0.0f;
                    CHECK (place() == Catch::Approx (to).margin (0.05 + slack));
                    break;
                }
                default:
                {
                    if (spot.kind == Kind::Screen && ! c.choices.empty())
                    {
                        w.answer = [] (const juce::PopupMenu& m) { std::vector<MenuItem> items; list (m, items); for (const auto& x : items) if (! x.ticked) return x.id; return 0; };
                        w.click (held);
                        CHECK (value() != before);
                        break;
                    }
                    w.drag (held, held.translated (0, 60));
                    const float low = value();
                    w.drag (held, held.translated (0, -90));
                    CHECK (ui::placeOf (c, value()) > ui::placeOf (c, low));
                }
            }
            if (spot.kind != Kind::List && spot.kind != Kind::Row) w.doubleClick (held);
            w.wheel (held, 0.2f);
        }
        std::set<juce::String> all;
        for (const auto& c : es3::familyControls (s)) all.insert (c.name);
        all.erase ("FM Controller"); all.erase ("Vibrato Controller");              // o original tambem nao os mostra: vem do preset
        CHECK (found == all);                               // nenhum outro controle fica de fora
    }
    CHECK (w.processor.canUndo());
}
}

TEST_CASE ("Paineis classicos: todos os controles respondem ao mouse", "[interface][paineis][skins]") { tryFaces (Settings::Skin::Classic); }
TEST_CASE ("Paineis modernos: todos os controles respondem ao mouse", "[interface][paineis][skins]")  { tryFaces (Settings::Skin::Modern); }

TEST_CASE ("Paineis: cada skin tem o seu desenho, na mesma janela, e volta identica", "[interface][paineis][skins]")
{
    OwnFolder own;
    const WithSettings keep;
    Window w;
    Keys keys (w);
    using Skin = Settings::Skin;
    for (int i = 2; i < es3::kNumSynths; ++i)
    {
        INFO ("painel " << i);
        load (w, (es3::Synth) i);
        std::vector<juce::Image> pictures;
        std::vector<Rect> where[3];
        const auto patch = w.processor.getPatch();
        for (auto skin : { Skin::Classic, Skin::Dark, Skin::Modern, Skin::Classic })
        {
            wear (keep, skin);
            keep.settings->change ([=] (Settings::Values& v) { v.topBar = skin == Skin::Dark ? Settings::TopBar::Modern : Settings::TopBar::Classic; });
            keys.step();
            REQUIRE (w.panel().facePanel().shown() == (es3::Synth) i);
            auto& places = where[(size_t) skin];
            places.clear();
            for (const auto& spot : w.panel().facePanel().spots()) places.push_back (spot.area);
            pictures.push_back (w.picture());
            keys.step();
            CHECK (same (pictures.back(), w.picture()));
        }
        CHECK (same (pictures[0], pictures[3]));
        for (size_t a = 0; a < 3; ++a) for (size_t b = 0; b < a; ++b) CHECK_FALSE (same (pictures[a], pictures[b], 40));
        CHECK (where[(size_t) Skin::Classic] == where[(size_t) Skin::Dark]);        // a escura muda as cores; a moderna, o painel inteiro
        CHECK (where[(size_t) Skin::Classic] != where[(size_t) Skin::Modern]);
        CHECK (equal (w.processor.getPatch(), patch));
    }
}

TEST_CASE ("Banda da ressonancia: no botao direito, com o desenho dela no botao, no painel do ES3 e nos outros", "[interface][ressonancia][paineis]")
{
    using es3::Synth;
    const char* names[] { "Automática", "Pico largo", "Pico estreito", "Shelf  (" };
    OwnFolder own;
    const WithSettings keep;
    Window w;
    Keys keys (w);
    auto pick = [&] (Point p, int band)
    {
        w.answer = [&, band] (const juce::PopupMenu& m) { CHECK (find (itemsOf (m), utf8 ("Banda")) != nullptr); return idOf (m, utf8 (names[band])); };
        w.click (p, kRight);
        w.answer = [] (const juce::PopupMenu&) { return 0; };
    };
    for (bool series : { true, false })
    {
        w.processor.param (P::FltSeries).setFromUi (series ? 1.0f : 0.0f);
        w.panel().refreshNow();
        for (int which : { 0, 1 })
        {
            const int param = which == 0 ? P::Flt1Band : P::Flt2Band, other = which == 0 ? P::Flt2Band : P::Flt1Band;
            const auto knob = ui::turned (which == 0 ? place::res1 : place::res2, place::disc, series ? 0.0f : 90.0f);
            INFO ("filtro " << which + 1 << (series ? ", serie" : ", paralelo"));
            REQUIRE (w.value (param) == 0.0f);
            // a primeira escolha do menu e a automatica, e ela comeca marcada
            w.answer = [&] (const juce::PopupMenu& m) { const auto items = itemsOf (m); const auto* first = find (items, utf8 (names[0])); REQUIRE (first != nullptr); CHECK (first->ticked); CHECK (first->depth == 1); return 0; };
            w.click (knob, kRight);
            std::vector<juce::Image> pictures { w.picture (2.0f) };
            for (int band : { 1, 2, 3 })
            {
                pick (knob, band);
                CHECK (w.value (param) == (float) band);
                CHECK (w.value (other) == 0.0f);
                pictures.push_back (w.picture (2.0f));
                for (size_t i = 0; i + 1 < pictures.size(); ++i) CHECK_FALSE (same (pictures[i], pictures.back(), 80));       // cada uma tem o seu desenho
            }
            REQUIRE (w.processor.canUndo());
            w.processor.undo();
            CHECK (w.value (param) == 2.0f);
            pick (knob, 0);
            CHECK (w.value (param) == 0.0f);
        }
    }
    w.processor.param (P::FltSeries).setFromUi (1.0f);
    w.panel().refreshNow();
    w.answer = [] (const juce::PopupMenu& m) { CHECK (find (itemsOf (m), "Banda") == nullptr); return 0; };        // so a ressonancia tem a opcao
    w.click (place::cut1, kRight); w.click (place::cut2, kRight); w.click (place::fm2, kRight);

    for (auto skin : { Settings::Skin::Classic, Settings::Skin::Modern })
    for (auto s : { Synth::Rx1, Synth::RxM, Synth::RxP, Synth::RxE })
    {
        wear (keep, skin);
        load (w, s);
        keys.step();
        auto& face = w.panel().facePanel();
        REQUIRE (face.shown() == s);
        int found = 0;
        for (const auto& spot : face.spots())
        {
            if (spot.control == nullptr || juce::String (spot.control->name) != "Resonance") continue;
            ++found;
            const auto at = grip (spot, spot.control->get (w.processor.getPatch())) + face.getPosition().toFloat();
            const auto before = w.picture (2.0f);
            for (int band : { 1, 2, 3 })
            {
                pick (at, band);
                keys.step();
                CHECK (w.value (P::Flt2Band) == (float) band);
                CHECK (w.value (P::Flt1Band) == 0.0f);
                CHECK_FALSE (same (before, w.picture (2.0f), 80));
            }
        }
        CHECK (found == 1);
    }
}

TEST_CASE ("Paineis: quando mudam e quando voltam", "[interface][paineis]")
{
    using es3::Synth;
    OwnFolder own;
    const WithSettings keep;
    Window w;
    Keys keys (w);
    const auto a = Synth::RxP, b = Synth::RxE;
    auto shown = [&] { return w.panel().facePanel().shown(); };
    keys.step();
    CHECK (shown() == Synth::Es3);
    CHECK (w.panel().topBar().areaOf (Bar::Back).isEmpty());

    // basta um preset, sem nenhuma onda importada
    load (w, a);
    keys.step();
    CHECK (shown() == a);
    CHECK_FALSE (w.panel().topBar().areaOf (Bar::Back).isEmpty());
    load (w, a, "Outro");
    keys.step();
    CHECK (shown() == a);
    load (w, b);
    keys.step();
    CHECK (shown() == b);
    load (w, Synth::Es2);
    keys.step();
    CHECK (shown() == Synth::Es3);
    CHECK (w.panel().topBar().areaOf (Bar::Back).isEmpty());
    load (w, a);
    keys.step();
    CHECK (shown() == a);

    // o que foi escolhido fica no projeto
    auto reopened = [&]
    {
        juce::MemoryBlock state;
        w.processor.getStateInformation (state);
        Window other;
        other.processor.setStateInformation (state.getData(), (int) state.getSize());
        other.panel().refreshNow();
        return other.panel().facePanel().shown();
    };
    CHECK (reopened() == a);

    // editar com o painel do ES3, so neste preset
    w.click (Bar::Edit);
    CHECK (shown() == Synth::Es3);
    CHECK_FALSE (w.panel().topBar().areaOf (Bar::Back).isEmpty());
    CHECK (reopened() == Synth::Es3);
    w.click (Bar::Edit);
    CHECK (shown() == a);
    w.click (Bar::Edit);
    load (w, b);
    keys.step();
    CHECK (shown() == b);

    // voltar deixa o painel do ES3 ate o proximo preset
    w.click (Bar::Back);
    CHECK (shown() == Synth::Es3);
    CHECK (w.panel().topBar().areaOf (Bar::Edit).isEmpty());
    CHECK (reopened() == Synth::Es3);
    load (w, a);
    keys.step();
    CHECK (shown() == a);
    keys.word (Synth::Es3);
    CHECK (shown() == Synth::Es3);
    keys.word (b);                                                                                      // nao e a do preset: fica como escolhida
    CHECK (shown() == b);
    CHECK_FALSE (w.panel().topBar().areaOf (Bar::Back).isEmpty());
    CHECK (w.panel().topBar().areaOf (Bar::Edit).isEmpty());
    CHECK (reopened() == b);
    keys.word (Synth::RxM);                                                                             // deste nunca houve um preset
    CHECK (shown() == b);
    keys.word (a);
    CHECK (shown() == a);
    CHECK_FALSE (w.panel().topBar().areaOf (Bar::Edit).isEmpty());

    // sem acompanhar os presets, a UI que esta na tela continua, com qualquer preset
    keep.settings->change ([] (Settings::Values& v) { v.followSynth = false; });
    load (w, Synth::Es3);
    keys.step();
    CHECK (shown() == a);
    CHECK_FALSE (w.panel().topBar().areaOf (Bar::Back).isEmpty());
    CHECK (w.panel().topBar().areaOf (Bar::Edit).isEmpty());
    load (w, b);
    keys.step();
    CHECK (shown() == a);
    w.click (Bar::Back);
    CHECK (shown() == Synth::Es3);
    CHECK (w.panel().topBar().areaOf (Bar::Back).isEmpty());
    load (w, a);
    keys.step();
    CHECK (shown() == Synth::Es3);
    CHECK (w.panel().topBar().areaOf (Bar::Back).isEmpty());

    // letras apertadas quase juntas; uma pausa longa recomeca
    keys.down = { 'R' }; keys.step();
    keys.down = { 'R', 'X', 'P' }; keys.step();
    CHECK (shown() == a);
    keys.down.clear(); keys.step();
    w.click (Bar::Back);
    keys.down = { 'R' }; keys.step(); keys.down.clear(); keys.step();
    keys.now += 5.0;
    keys.down = { 'X' }; keys.step(); keys.down.clear(); keys.step();
    keys.down = { 'P' }; keys.step(); keys.down.clear(); keys.step();
    CHECK (shown() == Synth::Es3);
    w.panel().keyDown = nullptr;
}

TEST_CASE ("Avancado: a taxa de amostragem cabe entre o visor de vozes e o botao ao lado, em qualquer taxa", "[interface]")
{
    using Skin = Settings::Skin; using Lang = Settings::LanguageChoice;
    const WithSettings keep;
    Window w;
    w.panel().setAdvancedVisible (true);
    float button = 0.0f;
    for (const auto& o : w.panel().advancedPage().all()) if (o.tipKey == ui::tip::Panic) button = o.area.getX();
    REQUIRE (button > 170.0f);
    for (auto skin : { Skin::Classic, Skin::Modern })
        for (auto language : { Lang::Portuguese, Lang::English })
        {
            keep.settings->change ([=] (Settings::Values& v) { v.skin = skin; v.language = language; });
            auto at = [&] (double rate) { w.processor.setRateAndBufferSizeDetails (rate, 512); return w.picture (2.0f); };
            const auto without = at (0.0);
            for (double rate : { 11025.0, 22050.0, 44100.0, 48000.0, 88200.0, 176400.0, 192000.0 })
            {
                INFO (rate << " Hz, skin " << (int) skin << ", idioma " << (int) language);
                const auto with = at (rate);
                juce::Rectangle<int> changed;
                for (int y = 0; y < with.getHeight(); ++y)
                    for (int x = 0; x < with.getWidth(); ++x)
                        if (with.getPixelAt (x, y) != without.getPixelAt (x, y)) changed = changed.isEmpty() ? juce::Rectangle<int> (x, y, 1, 1) : changed.getUnion ({ x, y, 1, 1 });
                REQUIRE_FALSE (changed.isEmpty());
                CHECK (changed.getX() > 2 * 168);                                   // o visor termina em 166
                CHECK (changed.getRight() < 2 * (int) button - 3);
                CHECK (changed.getHeight() < 24);                                   // uma linha so
            }
        }
}

TEST_CASE ("UI escolhida em Avancado: liberada por um preset do sintetizador, fica no Init e e gravada nos presets", "[interface][paineis][presets]")
{
    using es3::Synth;
    OwnFolder own;
    const WithSettings keep ([] (Settings::Values& v) { v.language = Settings::LanguageChoice::Portuguese; v.faces = {}; v.defaults[0] = 0.25f; });
    Window w;
    auto& page = w.panel().advancedPage();
    auto option = [&] (const char* caption) -> const ui::AdvancedPage::Option& { for (const auto& o : page.all()) if (o.tipKey == ui::tip::ChooseFace && o.caption() == caption) return o; FAIL (caption); return page.all().front(); };
    auto choose = [&] (const char* caption) { w.panel().setAdvancedVisible (true); w.panel().refreshNow(); w.click (option (caption).area.getCentre()); w.panel().refreshNow(); w.panel().setAdvancedVisible (false); };
    auto shown = [&] { w.panel().refreshNow(); return w.panel().facePanel().shown(); };
    auto shows = [&] (Bar::Button b) { w.panel().refreshNow(); return ! w.panel().topBar().areaOf (b).isEmpty(); };
    auto drop = [&] (const File& f) { w.messages.clear(); w.dialog().close(); w.panel().filesDropped ({ f.getFullPathName() }, 0, 0); deliverMessages(); w.panel().refreshNow(); w.dialog().close(); };
    auto unlocked = [&] { int n = 0; for (int i = 0; i < es3::kNumSynths; ++i) n += es3::isFamily ((Synth) i) && keep.settings->get().unlocked ((Synth) i) ? 1 : 0; return n; };

    // ---- com cadeado: o clique so explica
    choose ("RX1");
    CHECK (shown() == Synth::Es3);
    CHECK (w.messages.size() == 1);
    CHECK (w.lastText.contains ("RX1"));
    CHECK (option ("RX1").locked());
    CHECK_FALSE (option ("ES3").locked());
    CHECK (unlocked() == 0);
    w.dialog().close();

    // ---- um preset apenas salvo com aquela UI a mostra, mas nao libera a escolha
    es3::Preset made;
    made.name = "Feito por outra pessoa";
    made.ui = "rx1";
    drop (put (own.outside.getChildFile ("Outro.es3"), es3::writePreset (made)));
    CHECK (shown() == Synth::Rx1);
    CHECK (unlocked() == 0);
    drop (put (own.outside.getChildFile ("Comum.es3"), es3::writePreset ({ .name = "Comum" })));
    CHECK (shown() == Synth::Es3);

    // ---- importar uma pasta libera as UIs dos sintetizadores que ela tem, e o aviso diz quais
    put (own.outside.getChildFile ("Meus/Baixo.pst"), familyPst (Synth::Rx1));
    put (own.outside.getChildFile ("Meus/Cordas.pst"), familyPst (Synth::RxE));
    drop (own.outside.getChildFile ("Meus"));
    CHECK (w.lastText.contains (utf8 ("UIs liberadas: RX1, RXE")));
    CHECK (unlocked() == 2);
    CHECK (Settings().get().unlocked (Synth::RxE));                                          // relido do arquivo
    drop (own.outside.getChildFile ("Meus"));
    CHECK_FALSE (w.lastText.contains ("liberada"));
    CHECK (option ("RXP").locked());

    // ---- os que ja estavam na pasta de presets tambem liberam, quando a pagina e aberta
    put (userfolder::presets().getChildFile ("Antigos/Orgao.pst"), familyPst (Synth::RxP));
    w.processor.presets().rescan();
    w.panel().setAdvancedVisible (true);
    for (int i = 0; i < 100 && unlocked() < 3; ++i) w.panel().refreshNow();
    CHECK (unlocked() == 3);
    w.panel().refreshNow();
    CHECK_FALSE (option ("RXP").locked());

    // ---- escolher: o som nao muda, e na barra so aparece o botao de voltar
    drop (own.outside.getChildFile ("Comum.es3"));
    w.processor.param (P::Flt1Cut).setFromUi (0.3f);
    const auto before = w.processor.getPatch();
    choose ("RX1");
    CHECK (shown() == Synth::Rx1);
    CHECK (w.processor.getPatch().v == before.v);
    CHECK (shows (Bar::Back));
    CHECK_FALSE (shows (Bar::Edit));

    // ---- o som do ES3 nao tem as ligacoes do RX1: a pagina oferece o som inicial dele, e o Init faz o mesmo
    w.panel().setAdvancedVisible (true);
    w.panel().refreshNow();
    REQUIRE (option ("Som inicial do RX1").visible());
    w.click (option ("Som inicial do RX1").area.getCentre());
    w.panel().refreshNow();
    CHECK_FALSE (option ("Som inicial do RX1").visible());
    w.panel().setAdvancedVisible (false);
    auto start = es3::familyStart (Synth::Rx1);
    start[P::Aliasing] = 0.25f;                                                              // o padrao do usuario
    for (int i = 0; i < es3::kNumParams; ++i) { INFO (es3::spec (i).id); CHECK (w.value (i) == Approx (start[i]).margin (0.001)); }
    CHECK (shown() == Synth::Rx1);
    CHECK (w.processor.presets().currentName() == "Inicial RX1");
    CHECK_FALSE (shows (Bar::Edit));

    // ---- salvar guarda a UI: no preset, no soundbank, na copia e no projeto
    auto textOf = [] (const File& f) { return f.loadFileAsString(); };
    const auto mine = userfolder::presets().getChildFile ("Meu baixo.es3");
    REQUIRE (w.processor.presets().save (mine).wasOk());
    CHECK (textOf (mine).contains ("ui = rx1"));
    CHECK (shown() == Synth::Rx1);
    CHECK_FALSE (shows (Bar::Edit));                                                         // salvar nao muda os botoes
    CHECK (w.processor.presets().copySound().contains ("ui = rx1"));
    juce::MemoryBlock state;
    w.processor.getStateInformation (state);
    {
        Window other;
        other.processor.setStateInformation (state.getData(), (int) state.getSize());
        other.panel().refreshNow();
        CHECK (other.panel().facePanel().shown() == Synth::Rx1);
        CHECK (other.panel().topBar().areaOf (Bar::Edit).isEmpty());
        CHECK_FALSE (other.panel().topBar().areaOf (Bar::Back).isEmpty());
    }

    // ---- voltar redefine para a UI do ES3; ai o Init volta a ser o do ES3
    w.click (Bar::Back);
    CHECK (shown() == Synth::Es3);
    CHECK_FALSE (shows (Bar::Back));
    w.commands().resetSound();
    CHECK (shown() == Synth::Es3);
    CHECK (w.processor.presets().currentName() == "Inicial");

    // ---- aberto de novo, o preset traz a UI dele; desfazer traz de volta o som e a UI de antes
    drop (mine);
    CHECK (shown() == Synth::Rx1);
    CHECK (shows (Bar::Edit));
    w.processor.undo();
    CHECK (shown() == Synth::Es3);
    w.processor.redo();
    CHECK (shown() == Synth::Rx1);

    // ---- editado e salvo com a UI do ES3, e ela que fica no preset
    w.click (Bar::Edit);
    REQUIRE (w.processor.presets().save (mine).wasOk());
    CHECK_FALSE (textOf (mine).contains ("ui = rx1"));
    choose ("ES3");
    CHECK (shown() == Synth::Es3);
}
