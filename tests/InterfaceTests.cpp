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
    juce::String lastText;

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
    void drag (Point from, Point to, ModifierKeys mods = kLeft)
    {
        const juce::Component::SafePointer<juce::Component> c (under (from));
        if (c == nullptr) return;
        const auto origin = originOf (*c), a = from - origin, b = to - origin;
        c->mouseDown (event (*c, a, mods, a, 1, false));
        if (from != to && c != nullptr)
        {
            c->mouseDrag (event (*c, (a + b) * 0.5f, mods, a, 1, true));
            c->mouseDrag (event (*c, b, mods, a, 1, true));
        }
        if (c != nullptr) c->mouseUp (event (*c, b, mods, a, 1, from != to));
    }
    void click (Point p, ModifierKeys mods = kLeft)    { drag (p, p, mods); }
    void click (Bar::Button b)                         { const auto r = panel().topBar().areaOf (b); REQUIRE_FALSE (r.isEmpty()); click (r.getCentre()); }
    void choose (Bar::Button b, int item)              { answer = [item] (const juce::PopupMenu&) { return item; }; click (b); }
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
bool isAdvanced (int p) { return p == P::Aliasing || p == P::Transpose; }

const Rect kRnd { 314, 257, 218, 19 }, kPages { 648, 274, 52, 50 };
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
                if (kRnd.contains (p) || (kPages.contains (p) && ! w.panel().advancedVisible())) continue;       // RND muda tudo de uma vez; Router e Vector trocam de pagina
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
    w.panel().setRouterPage (true);
    sweep (0, 277, 599, 361, 4);
    w.panel().setAdvancedVisible (true);
    sweep (24, 180, 340, 246, 4);
    w.panel().setAdvancedVisible (false);

    for (int i = 0; i < es3::kMaxVectorPoints; ++i)                                      // triangulo e quadrado editam o ponto selecionado
    {
        base[P::VecSelected] = (float) i + 1;
        sweep (240, 155, 262, 170, 7);
        sweep (640, 160, 662, 175, 7);
    }

    reached.insert (P::VecCount);                                                        // Shift e Alt + clique: testado em "Vetor"
    for (int i = 0; i < es3::kNumParams; ++i)
    {
        if (i == P::point (0, P::PtTime)) continue;                                      // o ponto 1 e o inicio: nao tem tempo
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
        if (i == P::point (0, P::PtTime)) continue;
        auto patch = base;
        if (i >= P::Point0 && i < P::point (es3::kMaxVectorPoints, 0)) patch[P::VecSelected] = (float) ((i - P::Point0) / P::kPointFields + 1);
        const auto& s = es3::spec (i);
        const bool isFloat = s.kind == es3::ParamKind::Float;
        w.panel().setRouterPage (isRouterParam (i));
        w.panel().setAdvancedVisible (isAdvanced (i));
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

TEST_CASE ("Learn associa o ultimo controlador MIDI recebido", "[interface][midi]")
{
    Window w;
    w.processor.setPlayConfigDetails (0, 2, 48000.0, 256);
    w.processor.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> buffer (2, 256);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, 90), 0);
    w.processor.processBlock (buffer, midi);
    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "Learn"); };
    w.click (place::ctrl (0).getCentre());
    CHECK (w.value (P::CtrlA) == 74);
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
    auto brightness = [] (const juce::Image& i, Rect r)
    {
        float sum = 0; int n = 0;
        for (int y = (int) r.getY(); y < (int) r.getBottom(); y += 2) for (int x = (int) r.getX(); x < (int) r.getRight(); x += 2) { sum += i.getPixelAt (x, y).getBrightness(); ++n; }
        return sum / (float) n;
    };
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
    CHECK (find (portuguese, "Salvar como .es3") != nullptr);
    CHECK (find (english, "Save as .es3") != nullptr);
    CHECK (find (portuguese, utf8 ("Modulação")) != nullptr);
    CHECK (find (english, "Modulation") != nullptr);
    CHECK (find (english, "Salvar") == nullptr);
    CHECK (find (english, "Factory Presets") != nullptr);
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
    panel.tick (now += 1.0);
    CHECK (panel.tipShown() == ui::tip::None);
    panel.tick (now += 1.5);                                                         // dois segundos e meio parado
    CHECK (panel.tipShown() == P::Flt1Cut);
    const auto helping = w.picture (1.0f, false);
    mouse = { 3, 3 };
    panel.tick (now += 0.1);
    CHECK_FALSE (same (helping, w.picture (1.0f, false)));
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
        for (bool router : { false, true }) { w.panel().setRouterPage (router); sweep(); }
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
    for (int k = ui::tip::Random; k <= ui::tip::Digiwaves; ++k) { INFO ("ajuda numero " << k - ui::tip::Random); CHECK (keys.count (k) == 1); }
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
        w.click (Bar::Side);     CHECK (w.messages.contains ("Side Chain"));
        CHECK (w.dialog().isOpen());                                                                    // o aviso aparece dentro do proprio painel
        w.dialog().keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
        CHECK_FALSE (w.dialog().isOpen());

        w.click (Bar::Advanced); CHECK (w.panel().advancedVisible());                                   // um clique troca de tela, outro volta
        w.click (Bar::Advanced); CHECK_FALSE (w.panel().advancedVisible());

        if (bar == Settings::TopBar::Modern)
        {
            w.choose (Bar::View, 500 + 125);
            CHECK (w.editor->getWidth() == 875);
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

TEST_CASE ("Menu de presets: uma aba de fabrica, abas do usuario, tamanho da janela e nada de botoes repetidos", "[interface][presets]")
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

    juce::StringArray top;
    for (const auto& i : menu) if (i.depth == 0) top.add (i.text);
    CHECK (top[0] == "Factory Presets");
    CHECK (top[1] == "Colecao do forum");                                                              // logo abaixo da de fabrica
    CHECK (top[2] == "Solto");
    for (const char* absent : { "Bass", "Pads", "Synths", "Sync", "FM" }) CHECK_FALSE (top.contains (absent));       // as sessoes ficam dentro das abas
    for (const char* removed : { "Meus presets", "Próximo", "Anterior", "anterior", "próximo" }) CHECK (find (menu, utf8 (removed)) == nullptr);
    CHECK (find (menu, "Tamanho da janela") != nullptr);
    CHECK (find (menu, "150 %") != nullptr);

    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "Mostrar a pasta"); };
    w.click (Bar::Menu);
    CHECK (w.shown == userfolder::presets());
    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "150 %"); };
    w.click (Bar::Menu);
    CHECK (w.editor->getWidth() == 1050);
    w.answer = [] (const juce::PopupMenu& m) { return idOf (m, "som inicial"); };
    w.click (Bar::Menu);
    CHECK (w.processor.presetInfo().factory);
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
    pick ("Salvar como .es3");
    CHECK (find (menu, "Salvar \"") == nullptr);                                                         // o som ainda nao veio de um arquivo
    CHECK (w.suggested.getParentDirectory() == userfolder::presets());
    REQUIRE (target.existsAsFile());
    w.processor.param (P::Volume).setFromUi (-9.0f);
    pick ("Salvar \"Meu som\"");
    CHECK (target.loadFileAsString().contains ("-9"));
    CHECK_FALSE (w.processor.isEdited());

    w.files = { own.outside.getChildFile ("Meu som") };                                                  // sem extensao, como o Windows as vezes devolve
    pick ("Salvar como .pst");
    CHECK (w.suggested.getFileName() == "Meu som.pst");
    CHECK (own.outside.getChildFile ("Meu som.pst").existsAsFile());
    CHECK (w.messages.contains ("Preset salvo em .pst"));
    w.dialog().close();
    w.processor.presets().reset();
    w.files = { own.outside.getChildFile ("Meu som.pst") };
    pick ("Abrir preset");
    CHECK (w.value (P::Volume) == Approx (-9).margin (0.01));
}

TEST_CASE ("Soundbank criado pelo menu: nome, som guardado, exportar e importar", "[interface][presets][soundbank]")
{
    OwnFolder own;
    Window w;
    auto pick = [&] (const char* text) { w.answer = [text] (const juce::PopupMenu& m) { return idOf (m, utf8 (text)); }; w.click (Bar::Menu); };
    pick ("Criar soundbank");
    REQUIRE (w.dialog().isOpen());
    w.type ("  ");
    w.dialog().field()->onReturnKey();                                                                   // nome vazio: a janela explica e continua aberta
    CHECK (w.dialog().isOpen());
    CHECK_FALSE (userfolder::presets().getChildFile ("  ").exists());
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
    CHECK (w.messages.contains ("Preset do ES2 convertido"));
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
    CHECK (w.value (P::Volume) == Approx (-14)); CHECK (w.messages.contains ("Preset do ES2 convertido"));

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
        CHECK (option.caption().isNotEmpty());
        CHECK (ui::textWidth (option.caption(), option.isLight ? 6.4f : 6.0f, option.isLight ? ui::Face::Vector : ui::Face::VectorBold) <= option.area.getWidth() - (option.isLight ? 16.0f : 4.0f));
        const bool before = option.lit && option.lit();
        w.messages.clear();
        w.shown = File();
        w.suggested = File();
        w.click (option.area.getCentre());
        w.panel().refreshNow();
        if (option.lit) { CHECK (option.lit() == (option.isLight ? ! before : true)); }
        else CHECK ((w.shown != File() || w.suggested != File() || option.tipKey == ui::tip::Panic));
        if (w.dialog().isOpen()) w.dialog().close();
    }
    CHECK (keys.count (ui::tip::Quality) == 1);
    const auto saved = Settings().get();                                                                // relido do arquivo
    CHECK (saved == keep.settings->get());
    CHECK (saved.quality == es3::Quality::HQ);                                                          // a ultima de cada grupo
    CHECK (saved.skin == Settings::Skin::Dark);
    CHECK (saved.topBar == Settings::TopBar::Modern);
    CHECK (saved.language == Settings::LanguageChoice::English);
    CHECK (saved.knobSpeed == 2);
    CHECK (saved.scale == Approx (3.0f));
    CHECK (w.processor.quality() == es3::Quality::HQ);

    w.drag ({ 180, 191 }, { 32, 191 });                                                                 // o trilho do Aliasing
    CHECK (w.value (P::Aliasing) == Approx (0).margin (0.001));
    w.click ({ 328, 191 });
    CHECK (w.value (P::Aliasing) == Approx (1).margin (0.001));
    w.doubleClick ({ 180, 191 });
    CHECK (w.value (P::Aliasing) == Approx (0.5f));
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
            v.skin = rng.nextBool() ? Settings::Skin::Dark : Settings::Skin::Classic;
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
