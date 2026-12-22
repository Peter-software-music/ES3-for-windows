#include "Panel.h"

#include "VectorRouter.h"

namespace ui
{

namespace P = es3::P;

// ==================================================================== etiqueta de valor
namespace
{
class TagView final : public juce::Component
{
public:
    TagView() { setInterceptsMouseClicks (false, false); setVisible (false); }

    void show (Point anchor, const String& s)
    {
        if (s != shown) { shown = s; repaint(); }
        const int w = (int) textWidth (s, 5.8f, Face::Vector) + 12;
        const int x = juce::jlimit (2, kWidth - w - 2, juce::roundToInt (anchor.x) + 10), y = juce::jlimit (2, kHeight - 17, juce::roundToInt (anchor.y) - 24);
        setBounds (x, y, w, 15);
        setVisible (true);
    }

    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xfffffbcb));
        g.setColour (Colour (0xff4d4a35));
        g.drawRect (getLocalBounds().toFloat(), 0.8f);
        text (g, shown, { 6.0f, 7.5f }, 5.8f, Colour (0xff15140c), Face::Vector, Align::Left);
    }

private:
    String shown;
};

void headerButton (Graphics& g, Rect r, const String& caption, bool lit = false)
{
    g.setColour (Colour (0xffaab6bc));
    g.drawRoundedRectangle (r.translated (0.0f, 0.8f), 2.6f, 1.0f);
    g.setGradientFill (lit ? juce::ColourGradient (Colour (0xffd79a5c), 0, r.getY(), Colour (0xffb26a2a), 0, r.getBottom(), false)
                           : juce::ColourGradient (Colour (0xffa3aeb5), 0, r.getY(), Colour (0xff7f8c94), 0, r.getCentreY(), false));
    g.fillRoundedRectangle (r, 2.6f);
    if (! lit)
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xff7e8b93), 0, r.getCentreY(), Colour (0xffa9b5bb), 0, r.getBottom(), false));
        g.fillRect (r.withTop (r.getCentreY()).reduced (1.0f, 0.0f).withTrimmedBottom (1.2f));
    }
    g.setColour (Colour (0xff33444d));
    g.drawRoundedRectangle (r, 2.6f, 1.2f);
    if (caption.isEmpty()) return;
    const float w = textWidth (caption, 5.9f, Face::VectorBold) * 0.92f, room = r.getWidth() - 6.0f, k = 0.92f * std::min (1.0f, room / std::max (1.0f, w));
    Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale (k, 1.0f, r.getCentreX(), r.getCentreY()));
    text (g, caption, r.getCentre(), 5.9f, Colour (0xff0f171b), Face::VectorBold);
}

void triangle (Graphics& g, Point c, float size, float degrees)
{
    juce::Path p;
    p.addTriangle (-size, -0.55f * size, size, -0.55f * size, 0.0f, 0.75f * size);
    g.setColour (Colour (0xff0f171b));
    g.fillPath (p, juce::AffineTransform::rotation (juce::degreesToRadians (degrees)).translated (c.x, c.y));
}
}

// ==================================================================== cabecalho no estilo do Logic
class Header final : public juce::Component,
                     public juce::TooltipClient
{
public:
    // descricao do preset, ao parar o mouse sobre o nome
    String getTooltip() override { return kPreset.contains (getMouseXYRelative().toFloat()) ? processor.presetInfo().comment : String(); }

    explicit Header (Panel& p) : panel (p), processor (p.processor) { setBounds (0, 0, kWidth, 40); }

    void refresh()
    {
        auto now = processor.presetInfo().name;
        if (now.isEmpty()) now = "Inicial";
        const bool bypassed = processor.bypassParameter().get(), side = sideActive(), advanced = panel.advancedVisible();
        if (now == name && bypassed == bypass && side == sideOn && advanced == advancedOn) return;
        name = now; bypass = bypassed; sideOn = side; advancedOn = advanced;
        repaint();
    }

    void paint (Graphics& g) override
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xff838f96), 0, 0, Colour (0xff7d8990), 0, 38, false));
        g.fillAll();
        g.setColour (Colour (0xff929da3)); g.fillRect (Rect (0, 36.6f, 700, 1.4f));
        g.setColour (Colour (0xff050c10)); g.fillRect (Rect (0, 38.2f, 700, 1.8f));

        // emblema proprio do ES3: uma onda dentro de um circulo
        const Point c (12.6f, 18.6f);
        g.setColour (Colour (0xff4d5b63)); g.fillEllipse (Rect (22.4f, 22.4f).withCentre (c.translated (-0.2f, -0.4f)));
        g.setColour (Colour (0xffe9eef0)); g.fillEllipse (Rect (21.6f, 21.6f).withCentre (c.translated (0.2f, 0.5f)));
        g.setGradientFill (juce::ColourGradient (Colour (0xffb3bec4), c.x, c.y - 10, Colour (0xffdbe2e5), c.x, c.y + 10, false));
        g.fillEllipse (Rect (20.0f, 20.0f).withCentre (c));
        icon (g, Icon::Sine, c, 13.0f, 9.0f, Colour (0xff24343c), 2.0f);

        headerButton (g, kBypass, "Bypass", bypass);
        headerButton (g, kPrevious, {}); triangle (g, kPrevious.getCentre(), 3.0f, 90.0f);
        headerButton (g, kNext, {});     triangle (g, kNext.getCentre(), 3.0f, -90.0f);
        headerButton (g, kMenu, {});     triangle (g, kMenu.getCentre(), 3.6f, 0.0f);
        headerButton (g, kPreset, name);
        headerButton (g, kAbout, "ES3");
        headerButton (g, kView, advancedOn ? utf8 ("Avançado") : String ("Editor"));
        text (g, "Side Chain:", { kSide.getCentreX(), 10.4f }, 5.9f, Colour (0xff10191d), Face::VectorBold);
        headerButton (g, kSide, sideOn ? "Input" : "None");
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = e.position;
        if (kBypass.contains (p))
        {
            auto& b = processor.bypassParameter();
            b.beginChangeGesture(); b.setValueNotifyingHost (b.get() ? 0.0f : 1.0f); b.endChangeGesture();
        }
        else if (kPrevious.contains (p)) processor.presets().step (-1);
        else if (kNext.contains (p))     processor.presets().step (1);
        else if (kMenu.contains (p))     presetMenu (kMenu);
        else if (kPreset.contains (p))   presetMenu (kPreset);
        else if (kAbout.contains (p))    about();
        else if (kView.contains (p))     viewMenu();
        else if (kSide.contains (p))     sideInfo();
        refresh();
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (! kPreset.contains (e.position)) return;
        wheel += w.deltaY * 4.0f;
        if (std::fabs (wheel) < 1.0f) return;
        processor.presets().step (wheel > 0 ? -1 : 1);
        wheel = 0.0f;
        refresh();
    }

    // Presets do ES2: arquivos soltos (um ou varios) ou uma pasta inteira.
    void importPst (bool wholeFolder)
    {
        chooser = std::make_unique<juce::FileChooser> (wholeFolder ? utf8 ("Escolha a pasta com os presets do ES2 (.pst)") : utf8 ("Escolha um ou mais presets do ES2 (.pst)"),
                                                       juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.pst");
        const int flags = juce::FileBrowserComponent::openMode
                        | (wholeFolder ? juce::FileBrowserComponent::canSelectDirectories
                                       : juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems);
        chooser->launchAsync (flags, [this, safe = juce::Component::SafePointer<Header> (this)] (const juce::FileChooser& c)
        {
            if (safe != nullptr) panel.openPresets (c.getResults());
        });
    }

private:
    bool sideActive() const { const auto* b = processor.getBus (true, 0); return b != nullptr && b->isEnabled(); }
    juce::PopupMenu::Options options (Rect r) const
    { return juce::PopupMenu::Options().withTargetComponent (const_cast<Header*> (this)).withTargetScreenArea (localAreaToGlobal (r.getSmallestIntegerContainer())); }

    void failure (const juce::Result& r) { if (r.failed()) panel.message ("ES3", r.getErrorMessage()); }

    void presetMenu (Rect where)
    {
        auto& manager = processor.presets();
        manager.rescan();
        const auto& list = manager.entries();
        const int current = manager.currentIndex();

        juce::PopupMenu m;
        std::vector<std::pair<String, juce::PopupMenu>> factory, user;
        juce::PopupMenu userRoot;
        for (int i = 0; i < (int) list.size(); ++i)
        {
            const auto& e = list[(size_t) i];
            if (! e.factory && e.category.isEmpty()) { userRoot.addItem (1000 + i, e.name, true, i == current); continue; }
            auto& groups = e.factory ? factory : user;
            auto it = std::find_if (groups.begin(), groups.end(), [&] (const auto& g) { return g.first == e.category; });
            if (it == groups.end()) { groups.emplace_back (e.category, juce::PopupMenu()); it = groups.end() - 1; }
            it->second.addItem (1000 + i, e.name, true, i == current);
        }
        m.addItem (1, utf8 ("Próximo preset")); m.addItem (2, "Preset anterior");
        m.addSeparator();
        for (auto& [title, sub] : factory)
        {
            bool here = current >= 0 && list[(size_t) current].factory && list[(size_t) current].category == title;
            m.addSubMenu (title, sub, true, nullptr, here);
        }
        m.addSeparator();
        for (auto& [title, sub] : user) userRoot.addSubMenu (title, sub);
        m.addSubMenu ("Meus presets", userRoot, userRoot.getNumItems() > 0);
        m.addItem (3, utf8 ("Salvar preset como…"));
        m.addItem (4, utf8 ("Abrir preset…"));
        m.addItem (5, "Mostrar a pasta dos meus presets");
        m.addSeparator();
        m.addItem (6, utf8 ("Abrir preset do ES2 (.pst)…"));
        m.addItem (10, utf8 ("Converter uma pasta de presets do ES2…"));
        m.addSeparator();
        m.addItem (7, "Copiar som"); m.addItem (8, "Colar som", juce::SystemClipboard::getTextFromClipboard().startsWith ("ES3 preset"));
        m.addItem (9, "Voltar ao som inicial");
        panel.showMenu (m, options (where), [this, safe = juce::Component::SafePointer<Header> (this)] (int choice)
        {
            if (safe == nullptr || choice == 0) return;
            auto& mg = processor.presets();
            if (choice >= 1000) failure (mg.load (choice - 1000));
            if (choice == 1) mg.step (1);
            if (choice == 2) mg.step (-1);
            if (choice == 3) save();
            if (choice == 4) open();
            if (choice == 5) { PresetManager::userFolder().createDirectory(); PresetManager::userFolder().revealToUser(); }
            if (choice == 6 || choice == 10) importPst (choice == 10);
            if (choice == 7)
            {
                es3::Preset p;
                p.name = name.toStdString();
                p.patch = processor.getPatch();
                juce::SystemClipboard::copyTextToClipboard (String::fromUTF8 (es3::writePreset (p).c_str()));
            }
            if (choice == 8)
            {
                std::string error;
                const auto p = es3::readPresets (juce::SystemClipboard::getTextFromClipboard().toStdString(), error);
                if (p.empty()) panel.message ("Colar som", String::fromUTF8 (error.c_str()));
                else { processor.setPatch (p.front().patch); processor.setPresetInfo ({ String::fromUTF8 (p.front().name.c_str()), {}, false, p.front().unknown, String::fromUTF8 (p.front().author.c_str()), String::fromUTF8 (p.front().comment.c_str()) }); }
            }
            if (choice == 9) mg.reset();
            refresh();
        });
    }

    void save()
    {
        PresetManager::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Salvar preset", PresetManager::userFolder().getChildFile (juce::File::createLegalFileName (name) + ".es3"), "*.es3");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this, safe = juce::Component::SafePointer<Header> (this)] (const juce::FileChooser& c)
        {
            if (safe == nullptr || c.getResult() == juce::File()) return;
            const auto f = c.getResult().withFileExtension ("es3");
            const auto folder = f.getParentDirectory();
            failure (processor.presets().save (f, folder == PresetManager::userFolder() ? String() : folder.getFileName()));
            refresh();
        });
    }

    void open()
    {
        PresetManager::userFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Abrir preset", PresetManager::userFolder(), "*.es3;*.pst");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this, safe = juce::Component::SafePointer<Header> (this)] (const juce::FileChooser& c)
        {
            if (safe != nullptr) panel.openPresets (c.getResults());
        });
    }

    void viewMenu()
    {
        juce::PopupMenu m, sizes;
        m.addItem (1, "Editor", true, ! panel.advancedVisible());
        m.addItem (2, utf8 ("Ajustes avançados"), true, panel.advancedVisible());
        m.addSeparator();
        for (int s : { 75, 100, 125, 150, 175, 200, 250, 300 })
            sizes.addItem (1000 + s, String (s) + "%", true, std::fabs (processor.uiState().scale * 100.0f - (float) s) < 1.0f);
        m.addSubMenu ("Tamanho da janela", sizes);
        panel.showMenu (m, options (kView), [this, safe = juce::Component::SafePointer<Header> (this)] (int choice)
        {
            if (safe == nullptr) return;
            if (choice == 1 || choice == 2) panel.setAdvancedVisible (choice == 2);
            if (choice > 1000) panel.requestScale ((float) (choice - 1000) / 100.0f);
            if (safe != nullptr) refresh();
        });
    }

    void about()
    {
        panel.message ("ES3 " JucePlugin_VersionString,
                       utf8 ("Sintetizador de três osciladores inspirado no comportamento do ES2 clássico.\n\n"
                             "Projeto independente, sem vínculo com a Apple. ES2 e Logic são marcas da Apple Inc.\n"
                             "Formas de onda, presets e desenhos são próprios do ES3.\n\n"
                             "Licença: GNU AGPL versão 3. Feito com JUCE. VST é marca da Steinberg Media Technologies GmbH."));
    }

    void sideInfo()
    {
        panel.message ("Side Chain", sideActive()
            ? utf8 ("A entrada auxiliar está ativa. Use a fonte \"SideCh\" no Router para modular o som com o volume dela.")
            : utf8 ("Nenhum áudio está chegando à entrada auxiliar. Ela é ligada pelo programa hospedeiro, nas conexões de entrada do plugin. "
                    "Depois disso, use a fonte \"SideCh\" no Router."));
    }

    const Rect kBypass { 30.5f, 4.0f, 44.5f, 13.4f }, kPrevious { 30.5f, 21.6f, 12.6f, 13.0f }, kNext { 44.6f, 21.6f, 12.6f, 13.0f }, kMenu { 58.7f, 21.6f, 16.3f, 13.0f },
               kPreset { 87.0f, 4.0f, 79.6f, 13.4f }, kAbout { 87.0f, 21.6f, 79.6f, 13.0f }, kView { 173.8f, 12.4f, 65.0f, 13.8f }, kSide { 246.0f, 21.6f, 80.0f, 13.0f };
    Panel& panel;
    ES3Processor& processor;
    std::unique_ptr<juce::FileChooser> chooser;
    String name; bool bypass = false, sideOn = false, advancedOn = false;
    float wheel = 0.0f;
};

// ==================================================================== ajustes avancados
class AdvancedPage final : public ParamControl
{
public:
    AdvancedPage (Panel& p, std::function<void (bool)> importPst) : ParamControl (p, { 0, 40, 700, 474 }, -1), panel (p)
    {
        watch (P::Aliasing); watch (P::Transpose);
        const int sizes[] = { 75, 100, 125, 150, 175, 200, 250, 300 };
        for (int i = 0; i < 8; ++i)
            buttons.push_back ({ Rect (40.0f + 48.0f * (float) i, 268, 42, 15), String (sizes[i]) + "%", [this, s = sizes[i]] { panel.requestScale ((float) s / 100.0f); }, sizes[i] });
        buttons.push_back ({ { 40, 324, 150, 15 }, "Mostrar a pasta dos meus presets", [] { PresetManager::userFolder().createDirectory(); PresetManager::userFolder().revealToUser(); }, 0 });
        buttons.push_back ({ { 200, 324, 130, 15 }, utf8 ("Abrir preset do ES2 (.pst)…"), [importPst] { importPst (false); }, 0 });
        buttons.push_back ({ { 340, 324, 180, 15 }, utf8 ("Converter uma pasta de presets do ES2…"), [importPst] { importPst (true); }, 0 });
        buttons.push_back ({ { 560, 50.0f + 4.0f, 112, 16 }, "Voltar ao painel", [this] { panel.setAdvancedVisible (false); }, 0 });
    }

    void refresh() override
    {
        ParamControl::refresh();
        const int now = services.processor.activeVoices();
        if (isVisible() && now != voices) { voices = now; repaint(); }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto p = at (e);
        for (auto& b : buttons)
            if (b.area.contains (p) && ! e.mods.isPopupMenu()) { const auto action = b.action; action(); return; }
        if (paramAt (p) == P::Aliasing && ! e.mods.isPopupMenu())
            setOnce (P::Aliasing, juce::jlimit (0.0f, 1.0f, (p.x - kTrack.getX()) / kTrack.getWidth()));
        ParamControl::mouseDown (e);
        refresh();
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int p = paramAt (at (e));
        if (p == P::Transpose) typeValue (p, kTranspose); else ParamControl::mouseDoubleClick (e);
    }

protected:
    int paramAt (Point p) const override
    {
        if (kTrack.expanded (8, 12).contains (p)) return P::Aliasing;
        return kTranspose.contains (p) ? (int) P::Transpose : -1;
    }
    bool horizontal() const override { return dragging != P::Transpose; }
    float travel (int p) const override { return p == P::Aliasing ? kTrack.getWidth() : 160.0f; }
    Rect menuArea (int p) const override { return p == P::Transpose ? kTranspose : kTrack; }

    void draw (Graphics& g) override
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xffcbd5d8), 0, 40, Colour (0xff8fa8af), 0, 514, false));
        g.fillRect (Rect (0, 40, 700, 474));
        juce::Random rng (5);
        for (int y = 41; y < 514; ++y)
        {
            g.setColour (Colour (0xff16323c).withAlpha (0.035f * rng.nextFloat()));
            g.fillRect (Rect (0, (float) y, 700, 1));
        }
        auto line = [&] (const char* s, float x, float y, float cap = 5.9f, Face f = Face::Vector, Colour c = Colour (0xff1b3039))
        { text (g, utf8 (s), { x, y }, cap, c, f, Align::Left); };
        auto title = [&] (const char* s, float y)
        {
            line (s, 40, y, 7.6f, Face::Label, Colour (0xff10262f));
            g.setColour (Colour (0x66436670)); g.fillRect (Rect (40, y + 8.0f, 620, 0.8f));
        };
        line ("Ajustes avançados", 40, 62, 10.5f, Face::Label, Colour (0xff10262f));

        title ("Aliasing", 92);
        line ("Controla quanto dos agudos \"dobrados\" dos osciladores permanece no som. A posição central é a melhor aproximação do ES2 obtida", 40, 111);
        line ("das gravações de referência; ela é uma estimativa, não um valor oficial. Para a direita soa mais áspero; para a esquerda, mais limpo.", 40, 122);
        g.setColour (juce::Colours::white.withAlpha (0.8f)); g.fillRoundedRectangle (kTrack.expanded (7, 5).translated (0.3f, 0.9f), 6);
        g.setColour (Colour (0xff8aa4ac)); g.fillRoundedRectangle (kTrack.expanded (7, 5), 6);
        g.setColour (Colour (0xff17323b)); g.fillRect (kTrack.withSizeKeepingCentre (kTrack.getWidth(), 1.8f));
        const float v = value (P::Aliasing), x = kTrack.getX() + kTrack.getWidth() * v;
        for (int i = 0; i <= 4; ++i)
        {
            const float tx = kTrack.getX() + kTrack.getWidth() * 0.25f * (float) i;
            g.setColour (Colour (0xff37515b)); g.fillRect (Rect (tx - 0.4f, kTrack.getBottom() + 7, 0.8f, 4));
        }
        text (g, "0%  mais limpo", { kTrack.getX(), kTrack.getBottom() + 18 }, 5.4f, col::label, Face::Vector);
        text (g, utf8 ("50%  referência ES2 (padrão)"), { kTrack.getCentreX(), kTrack.getBottom() + 18 }, 5.4f, col::label, Face::Vector);
        text (g, utf8 ("100%  sem correção"), { kTrack.getRight(), kTrack.getBottom() + 18 }, 5.4f, col::label, Face::Vector);
        sliderThumb (g, { x, kTrack.getCentreY() }, 6.5f);

        title ("Transposição", 190);
        line ("Desloca todas as notas recebidas, em semitons.", 40, 209);
        lcd (g, kTranspose);
        text (g, textOf (P::Transpose), kTranspose.getCentre(), 5.9f, col::lcdText, Face::Lcd);

        title ("Tamanho da janela", 246);
        title ("Presets", 304);
        for (const auto& b : buttons)
            headerButton (g, b.area, b.caption, b.size > 0 && std::fabs (services.processor.uiState().scale * 100.0f - (float) b.size) < 1.0f);

        title ("Informações", 362);
        line ("Vozes soando agora:", 40, 381);
        lcd (g, { 138, 375.5f, 26, 11 });
        text (g, String (voices), { 151, 381 }, 5.9f, col::lcdText, Face::Lcd);
        const double rate = services.processor.getSampleRate();
        text (g, utf8 ("Taxa de amostragem: ") + (rate > 0 ? String (juce::roundToInt (rate)) + " Hz" : String ("--")), { 190, 381 }, 5.9f, Colour (0xff1b3039), Face::Vector, Align::Left);
        line ("Botões giratórios: arraste para cima ou para baixo. Shift = ajuste fino. Duplo clique = valor padrão. Botão direito = menu com entrada numérica.", 40, 400);
        line ("Visores: arraste para mudar, duplo clique para digitar. Roda do mouse: funciona em todos os controles.", 40, 411);
        line ("Vetor: Shift + clique adiciona um ponto, Alt + clique remove. Clique na tarja de cima define a sustentação; na de baixo, o início do loop.", 40, 422);
        line ("ES3 " JucePlugin_VersionString " - licença GNU AGPL versão 3. Projeto independente, sem vínculo com a Apple. ES2 e Logic são marcas da Apple Inc.", 40, 470, 5.4f);
        line ("As formas de onda, os presets e os desenhos são próprios do ES3. Fontes Saira, Share Tech e Bitstream Vera sob licenças livres.", 40, 481, 5.4f);
    }

private:
    struct Button { Rect area; String caption; std::function<void()> action; int size; };
    const Rect kTrack { 60, 142, 420, 8 }, kTranspose { 290, 203, 40, 12 };
    std::vector<Button> buttons;
    Panel& panel;
    int voices = 0;
};

// ==================================================================== Panel
template <typename T, typename... Args>
T* Panel::add (Args&&... args)
{
    auto c = std::make_unique<T> (static_cast<Services&> (*this), std::forward<Args> (args)...);
    auto* raw = c.get();
    addAndMakeVisible (raw);
    controls.push_back (std::move (c));
    return raw;
}

Panel::Panel (ES3Processor& p, ScaleRequest onScale) : Services (p), scaleRequest (std::move (onScale))
{
    setSize (kWidth, kHeight);
    setMouseClickGrabsKeyboardFocus (false);
    addAndMakeVisible (background);
    background.setBounds (getLocalBounds());

    // ---- osciladores
    const Point knobs[] { { 119, 98 }, { 88, 163 }, { 119, 229 } }, dials[] { { 228.5f, 99 }, { 170, 163.5f }, { 228.5f, 229 } }, numbers[] { { 279, 98.7f }, { 217.5f, 163.6f }, { 279, 230.3f } };
    add<TrianglePad>();
    for (int o = 0; o < 3; ++o)
    {
        const auto k = knobs[o];
        RingKnob ring { k, 22.0f, 0.0f };
        add<RingKnobControl> (P::osc (o, P::OCoarse), ring, RingKnobControl::Scale::Semitones);
        add<Lcd> (P::osc (o, P::OCoarse), Rect (k.x - 22.8f, k.y + 25.2f, 20.0f, 9.6f), Align::Right);
        add<Lcd> (P::osc (o, P::OFine), Rect (k.x - 1.8f, k.y + 25.2f, 24.0f, 9.6f), Align::Right);
        add<WaveDial> (o, dials[o]);
        add<GlowButton> (P::osc (o, P::OOn), GlowButton::Style::Number, numbers[o], Rect (16, 21).withCentre (numbers[o]), String (o + 1));
    }

    // ---- coluna da esquerda
    add<Lcd> (P::Tune, Rect (19.4f, 72.4f, 22.8f, 9.8f));
    add<RingKnobControl> (P::Analog, RingKnob { { 31, 115 } });
    add<Lcd> (P::Cbd, Rect (5.2f, 158.9f, 40.0f, 9.8f).withTrimmedLeft (10.0f), Align::Centre, true);
    add<RingKnobControl> (P::Glide, RingKnob { { 31, 203 } });
    add<Lcd> (P::BendUp, Rect (7.2f, 243.4f, 22.0f, 9.0f));
    add<Lcd> (P::BendDown, Rect (32.2f, 243.4f, 22.6f, 9.0f));

    // ---- teclado
    add<Radio> (P::KeyMode, 0, Point (310.2f, 57.6f), 20.0f);
    add<Radio> (P::KeyMode, 1, Point (344.4f, 57.6f), 24.0f);
    add<Radio> (P::KeyMode, 2, Point (378.4f, 57.6f), 24.0f);
    add<Lcd> (P::Voices, Rect (411.8f, 53.2f, 15.2f, 9.2f));
    add<Radio> (P::Unison, -1, Point (460.6f, 57.6f), 26.0f);
    add<Lcd> (P::OscStart, Rect (506.6f, 53.0f, 25.4f, 9.8f), Align::Centre, true);
    add<Radio> (P::FltReset, -1, Point (574.6f, 57.6f), 32.0f);

    // ---- filtros
    add<BlendArc>();
    add<ChainLink> (Point (399.2f, 103.6f), 0.0f, P::Flt1Cut, P::Flt2Cut, false);
    add<ChainLink> (Point (335.6f, 131.0f), -52.0f, P::Flt1Cut, P::Flt1Res, true);
    add<ChainLink> (Point (463.4f, 130.8f), 62.0f, P::Flt2Cut, P::Flt2Res, true);
    add<FlatKnobControl> (P::Flt1Cut, Point (361, 109.5f));
    add<FlatKnobControl> (P::Flt1Res, Point (335, 165));
    add<FlatKnobControl> (P::FltDrive, Point (361, 214));
    add<FlatKnobControl> (P::Flt2Cut, Point (436.5f, 110));
    add<FlatKnobControl> (P::Flt2Res, Point (463.5f, 162));
    add<FlatKnobControl> (P::Flt2Fm, Point (436, 214));
    const float modeY[] = { 138.6f, 151.0f, 164.0f, 176.8f, 189.4f }, slopeY[] = { 143.2f, 157.0f, 170.8f, 184.2f };
    for (int i = 0; i < 5; ++i) add<Radio> (P::Flt1Mode, i, Point (375, modeY[i]), 12.0f);
    for (int i = 0; i < 3; ++i) add<Radio> (P::Flt2Slope, i, Point (421, slopeY[i]), 0.0f);
    add<Radio> (P::Flt2Fat, -1, Point (421, slopeY[3]), 0.0f);
    add<GlowButton> (P::FltOn, GlowButton::Style::Filter, Point (396.6f, 232.6f), Rect (36, 34).withCentre ({ 396.6f, 232.6f }), "Filter");
    add<GlowButton> (P::FltSeries, GlowButton::Style::Config, Point (478, 240), Rect (34, 13).withCentre ({ 478, 240 }), String());
    add<RandomBar>();

    // ---- saida e efeitos
    add<RingKnobControl> (P::Volume, RingKnob { { 526.5f, 121.4f } });
    add<RingKnobControl> (P::SineLevel, RingKnob { { 526.5f, 201.3f } });
    add<RingKnobControl> (P::DistAmount, RingKnob { { 590, 92.8f } });
    add<RingKnobControl> (P::DistTone, RingKnob { { 663, 86.4f } });
    add<RingKnobControl> (P::ModFxIntensity, RingKnob { { 590, 224.5f } });
    add<RingKnobControl> (P::ModFxSpeed, RingKnob { { 663, 234 } });
    add<Radio> (P::DistHard, 0, Point (575.0f, 131.2f), 22.0f);
    add<Radio> (P::DistHard, 1, Point (570.4f, 145.6f), 22.0f);
    add<Radio> (P::ModFxType, 0, Point (567.0f, 168.2f), 32.0f);
    add<Radio> (P::ModFxType, 1, Point (570.4f, 182.8f), 34.0f);
    add<Radio> (P::ModFxType, 2, Point (575.4f, 197.6f), 32.0f);
    add<SquarePad>();

    // ---- LFOs
    using Kind = VSlider::Kind;
    add<VSlider> (P::Lfo1Eg, 46.0f, Kind::FromCentre);
    add<VSlider> (P::Lfo1Rate, 70.0f, Kind::FromBottom);
    add<VSlider> (P::Lfo2Rate, 200.0f, Kind::FromCentre);
    add<Lcd> (P::Lfo1Eg, Rect (11.6f, 465.4f, 40.8f, 9.6f));
    add<Lcd> (P::Lfo1Rate, Rect (63.4f, 465.4f, 40.8f, 9.6f));
    add<Lcd> (P::Lfo2Rate, Rect (179.4f, 465.4f, 40.8f, 9.6f));
    for (int i = 0; i < 7; ++i)
    {
        add<Radio> (P::Lfo1Wave, i, Point (117.6f, 379.0f + 13.75f * (float) i), 0.0f);
        add<Radio> (P::Lfo2Wave, i, Point (152.0f, 379.0f + 13.75f * (float) i), 0.0f);
    }

    // ---- envelopes
    add<VSlider> (P::Env1AtkMin, 292.0f, Kind::Plain, P::Env1AtkMax);
    add<VSlider> (P::Env1Dec, 316.6f, Kind::FromBottom);
    add<EnvLetter> (P::Env1Release, Point (316.6f, 369.0f));
    add<Lcd> (P::Env1Mode, Rect (260.6f, 430.0f, 26.0f, 9.6f), Align::Centre, true);
    const float env2[] = { 363, 388, 412, 436.4f, 460.8f, 485 }, env3[] = { 532, 556.4f, 580.6f, 605, 629.2f, 654 };
    for (int e : { 2, 3 })
    {
        const float* x = e == 2 ? env2 : env3;
        add<VSlider> (P::env23 (e, P::EAtkMin), x[0], Kind::Plain, P::env23 (e, P::EAtkMax));
        add<VSlider> (P::env23 (e, P::EDec), x[1], Kind::FromBottom);
        add<VSlider> (P::env23 (e, P::ESus), x[2], Kind::FromBottom);
        add<VSlider> (P::env23 (e, P::ESusTime), x[3], Kind::FromCentre);
        add<VSlider> (P::env23 (e, P::ERel), x[4], Kind::FromBottom);
        add<VSlider> (P::env23 (e, P::EVel), x[5], Kind::FromBottom);
    }

    // ---- controladores MIDI
    const float left[] = { 152.6f, 229.0f, 305.6f, 381.8f, 458.2f, 534.4f };
    for (int i = 0; i < es3::kNumCtrlSlots; ++i) add<Lcd> (P::CtrlA + i, Rect (left[i] + 10.0f, 499.6f, 54.6f, 9.8f), Align::Centre, true);

    // ---- faixa central
    vector = std::make_unique<VectorPage> (*this);
    router = std::make_unique<RouterPage> (*this);
    addChildComponent (*vector);
    addChildComponent (*router);
    add<TargetBox>();
    add<PageButtons> ([this] (bool showRouter) { setRouterPage (showRouter); });
    setRouterPage (processor.uiState().routerPage);

    header = std::make_unique<Header> (*this);
    addAndMakeVisible (*header);
    advanced = std::make_unique<AdvancedPage> (*this, [this] (bool folder) { static_cast<Header&> (*header).importPst (folder); });
    addChildComponent (*advanced);
    tagView = std::make_unique<TagView>();
    addChildComponent (*tagView);

    refreshNow();
    startTimerHz (30);
}

Panel::~Panel() { stopTimer(); }

// ==================================================================== arquivos de preset
bool Panel::isInterestedInFileDrag (const juce::StringArray& paths)
{
    for (const auto& path : paths)
        if (const juce::File f (path); f.hasFileExtension ("es3;pst") || f.isDirectory()) return true;
    return false;
}

void Panel::filesDropped (const juce::StringArray& paths, int, int)
{
    juce::Array<juce::File> files;
    for (const auto& path : paths) files.add (juce::File (path));
    openPresets (files);
}

void Panel::openPresets (const juce::Array<juce::File>& chosen)
{
    auto& presets = processor.presets();
    juce::Array<juce::File> es2;
    for (const auto& f : chosen)
        if (f.isDirectory() || f.hasFileExtension ("pst")) es2.add (f);

    if (es2.isEmpty())
    {
        if (! chosen.isEmpty())
            if (const auto r = presets.loadFile (chosen.getFirst()); r.failed()) message ("ES3", r.getErrorMessage());
    }
    else if (es2.size() == 1 && ! es2.getFirst().isDirectory())
    {
        juce::StringArray notes;
        if (const auto r = presets.loadPst (es2.getFirst(), notes); r.failed()) message (utf8 ("Não foi possível converter"), r.getErrorMessage());
        else if (! notes.isEmpty())
        {
            if (notes.size() > 6) { const int rest = notes.size() - 5; notes.removeRange (5, rest); notes.add (utf8 ("… e mais ") + String (rest) + "."); }
            message ("Preset do ES2 convertido", utf8 ("O som está carregado. O que pode soar diferente do original:\n\n- ") + notes.joinIntoString ("\n- "));
        }
    }
    else
    {
        const auto sum = presets.importPst (es2);
        const int done = sum.converted + sum.existing;
        String text = done == 0 ? utf8 ("Nenhum preset do ES2 (.pst) foi encontrado.") : String (done) + utf8 (" presets prontos em \"Meus presets\", no menu do cabeçalho.");
        if (sum.existing > 0)    text << "\n" << sum.existing << utf8 (" já tinham sido convertidos antes.");
        if (sum.approximate > 0) text << "\n" << sum.approximate << utf8 (" têm alguma parte aproximada (por exemplo, Digiwaves, que no ES3 são ondas próprias).");
        if (! sum.failures.isEmpty())
        {
            text << "\n\n" << sum.failures.size() << utf8 (" não puderam ser convertidos:");
            for (int i = 0; i < juce::jmin (4, sum.failures.size()); ++i) text << "\n- " << sum.failures[i];
        }
        if (sum.report != juce::File()) text << utf8 ("\n\nLista completa: ") << sum.report.getFullPathName();
        message (done == 0 ? utf8 ("Nada para converter") : utf8 ("Presets do ES2 convertidos"), text);
    }
    static_cast<Header&> (*header).refresh();
}

void Panel::resized() {}

void Panel::refreshNow()
{
    for (auto& c : controls) c->refresh();
    static_cast<Control&> (*vector).refresh();
    static_cast<Control&> (*router).refresh();
    advanced->refresh();
    static_cast<Header&> (*header).refresh();
}

void Panel::timerCallback()
{
    if (! isShowing()) return;
    refreshNow();
    if (tagTicks > 0 && --tagTicks == 0) tagView->setVisible (false);
}

void Panel::setRouterPage (bool showRouter)
{
    auto s = processor.uiState();
    s.routerPage = showRouter;
    processor.setUiState (s);
    router->setVisible (showRouter);
    vector->setVisible (! showRouter);
}

void Panel::setAdvancedVisible (bool b) { advanced->setVisible (b); advanced->toFront (false); tagView->toFront (false); }
bool Panel::advancedVisible() const { return advanced != nullptr && advanced->isVisible(); }

// ==================================================================== Services
void Panel::showTag (Point anchor, const String& s)
{
    tagTicks = 0;
    tagView->toFront (false);
    static_cast<TagView&> (*tagView).show (anchor, s);
}

void Panel::hideTag() { tagTicks = 14; }

void Panel::typeText (Rect area, const String& initial, std::function<bool (const String&)> accept)
{
    editor.reset();
    editor = std::make_unique<juce::TextEditor>();
    auto r = area.withSizeKeepingCentre (juce::jlimit (46.0f, 90.0f, area.getWidth() + 8.0f), 15.0f);
    editor->setBounds (r.getSmallestIntegerContainer().constrainedWithin (getLocalBounds()));
    editor->setFont (font (Face::Vector, 6.2f));
    editor->setJustification (juce::Justification::centred);
    editor->setIndents (2, 0);
    editor->setText (initial, juce::dontSendNotification);
    addAndMakeVisible (*editor);
    editor->grabKeyboardFocus();
    editor->selectAll();

    // a caixa e destruida depois que o proprio evento termina
    auto close = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Panel> (this)] { if (safe != nullptr) safe->editor.reset(); }); };
    editor->onEscapeKey = close;
    editor->onFocusLost = close;
    editor->onReturnKey = [this, accept = std::move (accept), close]
    {
        if (accept (editor->getText())) close();
        else editor->applyColourToAllText (Colour (0xffff6a4a));          // texto nao reconhecido: fica vermelho para corrigir
    };
}

juce::PopupMenu Panel::hostMenu (int param)
{
    if (auto* e = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto* context = e->getHostContext())
            if (const auto menu = context->getContextMenuForParameter (&processor.param (param)))
                return menu->getEquivalentPopupMenu();
    return {};
}

void Panel::showMenu (juce::PopupMenu& m, const juce::PopupMenu::Options& options, std::function<void (int)> chosen)
{
    if (onMenu) onMenu (m, std::move (chosen));
    else
    {
        m.setLookAndFeel (&getLookAndFeel());
        m.showMenuAsync (options.withDeletionCheck (*this), std::move (chosen));
    }
}

void Panel::message (const String& title, const String& body)
{
    if (onMessage) onMessage (title, body);
    else juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOk (juce::MessageBoxIconType::NoIcon, title, body, "OK", this), nullptr);
}

} // namespace ui
