// A interface real, testada sem abrir janelas: mouse simulado sobre os controles e imagens comparadas.
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstring>
#include <set>
#include <thread>

#include "PstBuilder.h"
#include "plugin/PluginProcessor.h"
#include "ui/Editor.h"

namespace P = es3::P;
using Catch::Approx;
using juce::ModifierKeys;
using ui::Point;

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
    int menus = 0;
    juce::StringArray messages;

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
        panel().onMessage = [this] (const juce::String& title, const juce::String&) { messages.add (title); };
    }

    ui::Panel& panel() { return editor->getPanel(); }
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
    void drag (Point from, Point to, ModifierKeys mods = kLeft)
    {
        auto* c = under (from);
        if (c == nullptr) return;
        const auto origin = c->getPosition().toFloat(), a = from - origin, b = to - origin;
        c->mouseDown (event (*c, a, mods, a, 1, false));
        if (from != to)
        {
            c->mouseDrag (event (*c, (a + b) * 0.5f, mods, a, 1, true));
            c->mouseDrag (event (*c, b, mods, a, 1, true));
        }
        c->mouseUp (event (*c, b, mods, a, 1, from != to));
    }
    void click (Point p, ModifierKeys mods = kLeft) { drag (p, p, mods); }
    void doubleClick (Point p)
    {
        auto* c = under (p);
        REQUIRE (c != nullptr);
        const auto a = p - c->getPosition().toFloat();
        c->mouseDoubleClick (event (*c, a, kLeft, a, 2, false));
    }
    void wheel (Point p, float delta)
    {
        auto* c = under (p);
        REQUIRE (c != nullptr);
        const auto a = p - c->getPosition().toFloat();
        juce::MouseWheelDetails w {};
        w.deltaY = delta;
        c->mouseWheelMove (event (*c, a, ModifierKeys(), a, 0, false), w);
    }

    juce::Image picture()
    {
        panel().refreshNow();
        return panel().createComponentSnapshot (panel().getLocalBounds(), true, 1.0f, juce::SoftwareImageType());
    }
};

bool same (const juce::Image& a, const juce::Image& b)
{
    const juce::Image::BitmapData x (a, juce::Image::BitmapData::readOnly), y (b, juce::Image::BitmapData::readOnly);
    for (int line = 0; line < x.height; ++line)
        if (std::memcmp (x.getLinePointer (line), y.getLinePointer (line), (size_t) (x.width * x.pixelStride)) != 0) return false;
    return true;
}

// Ultimo item habilitado e ainda nao marcado de um menu, inclusive dentro de submenus.
int lastChoice (const juce::PopupMenu& m)
{
    int found = 0;
    for (juce::PopupMenu::MenuItemIterator i (m, true); i.next();)
    {
        const auto& item = i.getItem();
        if (item.itemID > 0 && item.isEnabled && ! item.isTicked && item.subMenu == nullptr) found = item.itemID;
    }
    return found;
}

// Estado em que tudo o que pode aparecer no painel esta visivel.
es3::Patch everythingVisible()
{
    es3::Patch p;
    p[P::VecMode] = 3; p[P::VecCount] = es3::kMaxVectorPoints;
    p[P::VecSustain] = 9; p[P::VecLoop] = 5; p[P::VecSelected] = 4;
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
}

TEST_CASE ("Todos os parametros podem ser alterados com o mouse", "[interface]")
{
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
                if (y > 257 && y < 275 && x > 314 && x < 532) continue;                 // RND muda tudo de uma vez: tem teste proprio
                if (x >= 648 && y > 274 && y < 323) continue;                           // botoes Router e Vector trocam de pagina
                w.drag (p, p.translated (9.0f, y > 420 ? -16.0f : 14.0f));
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
    sweep (20, 120, 500, 240, 4);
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
        const auto before = w.picture();
        w.processor.param (i).setValueNotifyingHost (isFloat ? 0.8f : 1.0f);             // como o host faz
        const auto after = w.picture();
        INFO ("mudou sem aparecer: " << s.id);
        CHECK_FALSE (same (before, after));
    }
    w.panel().setAdvancedVisible (false);
    const auto before = w.picture();
    w.processor.bypassParameter().setValueNotifyingHost (1.0f);
    CHECK_FALSE (same (before, w.picture()));
}

TEST_CASE ("Botao giratorio: arrasto, ajuste fino, roda, duplo clique e menu de contexto", "[interface]")
{
    Window w;
    const Point volume (526.5f, 121.4f);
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

    w.drag (volume, volume.translated (0, 40));
    w.answer = [] (const juce::PopupMenu& m) { CHECK (m.getNumItems() >= 4); return 2; };           // Restaurar valor padrao
    w.click (volume, kRight);
    CHECK (w.menus == 1);
    CHECK (w.value (P::Volume) == Approx (spec.def));

    w.answer = [] (const juce::PopupMenu&) { return 3; };                                           // Digitar valor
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
}

TEST_CASE ("Attack: as duas metades definem o tempo por velocidade e andam juntas pelo meio", "[interface]")
{
    Window w;
    es3::Patch p;
    p[P::Env3AtkMin] = es3::timeFromPosition (0.3f); p[P::Env3AtkMax] = es3::timeFromPosition (0.7f);
    w.processor.setPatch (p);
    const float x = 532, top = ui::VSlider::top, length = ui::VSlider::bottom - ui::VSlider::top;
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

    w.click ({ xOf (2), 296 });  CHECK (w.value (P::VecSustain) == 3);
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
    w.answer = [] (const juce::PopupMenu&) { return 1000; };
    w.click ({ 190, 504 });                                                   // menu do Ctrl A
    CHECK (w.value (P::CtrlA) == 74);
}

TEST_CASE ("RND altera o som sem mexer no volume, no filtro ligado nem nos osciladores", "[interface]")
{
    Window w;
    auto s = w.processor.uiState();
    s.rndAmount = 1.0f;
    w.processor.setUiState (s);
    const es3::Patch before = w.processor.getPatch();
    w.click ({ 320.6f, 266.6f });
    int changed = 0;
    for (int i = 0; i < es3::kNumParams; ++i) changed += w.value (i) != before[i] ? 1 : 0;
    CHECK (changed > 30);
    for (int fixed : { (int) P::Volume, (int) P::FltOn, P::osc (0, P::OOn), P::osc (1, P::OOn), P::osc (2, P::OOn) }) CHECK (w.value (fixed) == before[fixed]);
}

TEST_CASE ("Cabecalho: navegar, copiar, colar, voltar ao inicial, Bypass e Side Chain", "[interface][presets]")
{
    Window w;
    const Point next (51, 28), previous (37, 28), menu (67, 28), bypass (52, 10), side (286, 28);
    const auto& list = w.processor.presets().entries();
    REQUIRE (list.size() >= 3);
    CHECK (w.processor.presetInfo().name == list[0].name);                                          // comeca no som inicial
    w.click (next);
    CHECK (w.processor.presetInfo().name == list[1].name);                                          // e o primeiro clique ja muda de som
    w.click (next);
    w.click (previous);
    CHECK (w.processor.presetInfo().name == list[1].name);

    w.processor.param (P::Flt2Cut).setFromUi (0.123f);
    const auto edited = w.processor.getPatch();
    w.answer = [] (const juce::PopupMenu&) { return 7; };  w.click (menu);                          // Copiar som
    const bool clipboardWorks = juce::SystemClipboard::getTextFromClipboard().startsWith ("ES3 preset");
    w.answer = [] (const juce::PopupMenu&) { return 9; };  w.click (menu);                          // Voltar ao som inicial
    CHECK (w.value (P::Flt2Cut) == Approx (es3::spec (P::Flt2Cut).def));
    CHECK (w.processor.presetInfo().name == list[0].name);
    if (clipboardWorks)                                                                             // sem area de transferencia em servidores sem tela
    {
        w.answer = [] (const juce::PopupMenu&) { return 8; };  w.click (menu);                      // Colar som
        for (int i = 0; i < es3::kNumParams; ++i) CHECK (w.value (i) == Approx (edited[i]).margin (1e-5));
    }

    w.click (bypass);  CHECK (w.processor.bypassParameter().get());
    w.click (bypass);  CHECK_FALSE (w.processor.bypassParameter().get());
    w.click (side);    CHECK (w.messages.contains ("Side Chain"));
}

TEST_CASE ("Arquivos arrastados para a janela: .es3, .pst e pastas", "[interface][presets][pst]")
{
    const auto root = juce::File::createTempFile ("es3");
    REQUIRE (root.createDirectory().wasOk());
    PresetManager::setUserFolder (root.getChildFile ("Presets"));
    {
        Window w;
        auto& panel = w.panel();
        es3::test::PstBuilder b;
        b[36] = -13;
        auto pst = [&] (const char* name) { const auto f = root.getChildFile (name); const auto bytes = b.build (es3::test::PstBuilder::Format::Little); f.replaceWithData (bytes.data(), bytes.size()); return f; };
        const auto clean = pst ("Limpo.pst");
        CHECK (panel.isInterestedInFileDrag ({ clean.getFullPathName() }));
        CHECK (panel.isInterestedInFileDrag ({ root.getFullPathName() }));
        CHECK_FALSE (panel.isInterestedInFileDrag ({ root.getChildFile ("musica.wav").getFullPathName() }));

        panel.filesDropped ({ clean.getFullPathName() }, 0, 0);
        CHECK (w.value (P::Volume) == Approx (-13)); CHECK (w.messages.isEmpty());
        b[10] = 0; b[11] = 12; b[36] = -14;
        panel.filesDropped ({ pst ("Com Digiwave.pst").getFullPathName() }, 0, 0);
        CHECK (w.value (P::Volume) == Approx (-14)); CHECK (w.messages.contains ("Preset do ES2 convertido"));
        w.messages.clear();
        panel.filesDropped ({ root.getFullPathName() }, 0, 0);
        CHECK (w.messages.contains ("Presets do ES2 convertidos"));
        CHECK (root.getChildFile ("Presets/ES2 importados").getNumberOfChildFiles (juce::File::findDirectories) == 1);
        w.messages.clear();
        const auto broken = root.getChildFile ("quebrado.pst");
        broken.replaceWithText ("nada");
        panel.filesDropped ({ broken.getFullPathName() }, 0, 0);
        CHECK (w.messages.size() == 1); CHECK (w.value (P::Volume) == Approx (-14));
    }
    PresetManager::setUserFolder ({});
    root.deleteRecursively();
}

TEST_CASE ("Tamanho, pagina e grupo do RND sao lembrados junto com o projeto", "[interface][estado]")
{
    Window w;
    w.panel().setRouterPage (true);
    w.panel().requestScale (1.5f);
    CHECK (w.editor->getWidth() == 1050);
    CHECK (w.editor->getHeight() == 771);
    w.editor->setSize (1400, 1028);                                                                 // arrastar o canto
    CHECK (w.processor.uiState().scale == Approx (2.0f));

    juce::MemoryBlock state;
    w.processor.getStateInformation (state);
    ES3Processor other;
    other.setStateInformation (state.getData(), (int) state.getSize());
    CHECK (other.uiState().scale == Approx (2.0f));
    CHECK (other.uiState().routerPage);
    std::unique_ptr<juce::AudioProcessorEditor> editor (other.createEditor());
    CHECK (editor->getWidth() == 1400);
}

TEST_CASE ("Abrir e fechar a interface enquanto o som toca", "[interface][estabilidade]")
{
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
        w.panel().setRouterPage (rng.nextBool());
        w.answer = lastChoice;
        for (int k = 0; k < 60; ++k)
        {
            const Point p (rng.nextFloat() * 700, 40 + rng.nextFloat() * 474);
            w.drag (p, p.translated (rng.nextFloat() * 60 - 30, rng.nextFloat() * 60 - 30));
        }
        w.picture();
        if (round % 3 == 0) w.processor.presets().step (1);
    }
    stop = true;
    audio.join();
    w.editor.reset();
    CHECK (bad == 0);
    CHECK (blocks > 10);
}
