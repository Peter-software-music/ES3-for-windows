#include "Panel.h"

namespace ui
{

namespace P = es3::P;

// ==================================================================== valor em uso e aviso de arquivos arrastados
namespace { constexpr float kValueRow = 11.6f, kValueCap = 6.4f; }

void Panel::ValueView::show (Rect control, std::vector<Reading> fresh)
{
    float names = 0.0f, values = 0.0f;
    for (const auto& r : fresh)
    {
        names = std::max (names, textWidth (r.name, kValueCap, Face::UiBold));
        values = std::max (values, textWidth (r.value, kValueCap, Face::Ui));
    }
    const float needed = std::ceil (names + values + 26.0f);
    const bool same = isVisible() && control == place && fresh.size() == shown.size();
    width = same ? std::max (width, needed) : needed;                   // durante o arrasto ela so cresce: o texto nao treme
    place = control;
    shown = std::move (fresh);
    setBounds (beside (control, width + 3.0f, kValueRow * (float) shown.size() + 9.0f, getParentComponent()->getLocalBounds().toFloat()).toNearestInt());
    if (! isVisible()) { setVisible (true); toFront (false); }
    repaint();
}

void Panel::ValueView::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedRight (3.0f).withTrimmedBottom (4.0f);
    notePlate (g, r);
    float y = r.getY() + 2.5f + 0.5f * kValueRow;
    for (const auto& reading : shown)
    {
        text (g, reading.name, { r.getX() + 8.0f, y }, kValueCap, Colour (0xff9be04a), Face::UiBold, Align::Left);
        text (g, reading.value, { r.getRight() - 8.0f, y }, kValueCap, Colour (0xffe2e33c), Face::Ui, Align::Right);
        y += kValueRow;
    }
}

void Panel::DropHint::paint (Graphics& g)
{
    g.fillAll (Colour (0xff021924).withAlpha (0.72f));
    const auto r = getLocalBounds().toFloat().reduced (14.0f);
    juce::Path outline, dashed;
    outline.addRoundedRectangle (r, 10.0f);
    const float dashes[] { 9.0f, 6.0f };
    juce::PathStrokeType (2.0f).createDashedStroke (dashed, outline, dashes, 2);
    g.setColour (Colour (0xff9be04a));
    g.fillPath (dashed);
    text (g, say ("Solte aqui", "Drop here"), r.getCentre().translated (0.0f, -12.0f), 15.0f, Colour (0xff9be04a), Face::UiBold);
    text (g, say ("presets, soundbanks e Digiwaves, em arquivos, pastas ou ZIP", "presets, soundbanks and Digiwaves, as files, folders or ZIP"), r.getCentre().translated (0.0f, 12.0f), 7.4f, juce::Colours::white, Face::Ui);
}

// ==================================================================== montagem
template <typename T, typename... Args>
T* Panel::add (Args&&... args)
{
    auto c = std::make_unique<T> (static_cast<Services&> (*this), std::forward<Args> (args)...);
    auto* raw = c.get();
    addAndMakeVisible (raw);
    controls.push_back (std::move (c));
    return raw;
}

template <typename T, typename... Args>
void Panel::addToDisc (Args&&... args) { discPieces.push_back (add<T> (std::forward<Args> (args)...)); }

Panel::Panel (ES3Processor& p, ScaleRequest onScale) : Services (p), scaleRequest (std::move (onScale))
{
    using namespace place;
    setDarkSkin (prefs.skin == Settings::Skin::Dark);
    lookAndFeel.update (prefs.topBar == Settings::TopBar::Modern);
    setLookAndFeel (&lookAndFeel);
    setSize (kWidth, kHeight);
    setMouseClickGrabsKeyboardFocus (false);
    addAndMakeVisible (background);
    background.setBounds (getLocalBounds());

    // ---- osciladores. Nos dois ultimos, a cortina tambem fecha o anel da afinacao, como no original
    add<TrianglePad>();
    for (int o = 0; o < es3::kNumOscs; ++o)
    {
        const auto lcdArea = pitchLcd (pitch[o]);
        add<RingKnobControl> (P::osc (o, P::OCoarse), RingKnob { pitch[o], 22.0f, 0.0f }, RingKnobControl::Scale::Semitones, o > 0 ? P::osc (o, P::OOn) : -1);
        add<Lcd> (P::osc (o, P::OCoarse), lcdArea.withWidth (21.0f), Align::Right);
        add<Lcd> (P::osc (o, P::OFine), lcdArea.withTrimmedLeft (21.0f), Align::Right);
        add<WaveDial> (o);
        add<NumberButton> (o);
    }

    // ---- coluna da esquerda
    add<Lcd> (P::Tune, tune);
    add<RingKnobControl> (P::Analog, RingKnob { analog });
    add<Lcd> (P::Cbd, cbd, Align::Centre, true);
    add<RingKnobControl> (P::Glide, RingKnob { glide });
    add<Lcd> (P::BendUp, bendUp);
    add<Lcd> (P::BendDown, bendDown);

    // ---- teclado
    add<Radio> (P::KeyMode, 0, poly, "poly");
    add<Radio> (P::KeyMode, 1, mono, "mono");
    add<Radio> (P::KeyMode, 2, legato, "legato");
    add<Lcd> (P::Voices, voices);
    add<Radio> (P::Unison, -1, unison, "unison");
    add<Lcd> (P::OscStart, oscStart, Align::Centre, true);
    add<Radio> (P::FltReset, -1, fltReset, "Flt Reset");

    // ---- filtros
    addAndMakeVisible (plate);
    discPieces.push_back (&plate);
    addToDisc<BlendArc>();
    addToDisc<ChainLink> (Point (398.6f, 101.8f), 0.0f, P::Flt1Cut, P::Flt2Cut, false);
    addToDisc<ChainLink> (Point (334.5f, 129.1f), -50.0f, P::Flt1Cut, P::Flt1Res, true);
    addToDisc<ChainLink> (Point (463.1f, 129.1f), 60.0f, P::Flt2Cut, P::Flt2Res, true);
    addToDisc<FlatKnobControl> (P::Flt1Cut, cut1);
    addToDisc<FlatKnobControl> (P::Flt1Res, res1);
    addToDisc<FlatKnobControl> (P::FltDrive, drive);
    addToDisc<FlatKnobControl> (P::Flt2Cut, cut2);
    addToDisc<FlatKnobControl> (P::Flt2Res, res2);
    addToDisc<FlatKnobControl> (P::Flt2Fm, fm2);
    for (int i = 0; i < 5; ++i) addToDisc<DiscRadio> (P::Flt1Mode, i, Point (modeX, modeY[i]), Rect (modeX - 6, modeY[i] - 6, 22, 12));
    for (int i = 0; i < 3; ++i) addToDisc<DiscRadio> (P::Flt2Slope, i, Point (slopeX, slopeY[i]), Rect (slopeX - 18, slopeY[i] - 6, 24, 12));
    addToDisc<DiscRadio> (P::Flt2Fat, -1, Point (slopeX, slopeY[3]), Rect (slopeX - 18, slopeY[3] - 6, 24, 12));
    addToDisc<FilterButton>();
    add<RoutingButton>();
    add<Brand> ([this] { actions.about(); });
    add<RandomBar>();

    // ---- saida e efeitos
    add<RingKnobControl> (P::Volume, RingKnob { volume });
    add<RingKnobControl> (P::SineLevel, RingKnob { sine });
    add<RingKnobControl> (P::DistAmount, RingKnob { distortion });
    add<RingKnobControl> (P::DistTone, RingKnob { tone });
    add<RingKnobControl> (P::ModFxIntensity, RingKnob { intensity });
    add<RingKnobControl> (P::ModFxSpeed, RingKnob { speed });
    add<Radio> (P::DistHard, 0, soft, "Soft");
    add<Radio> (P::DistHard, 1, hard, "Hard");
    add<Radio> (P::ModFxType, 0, chorus, "Chorus");
    add<Radio> (P::ModFxType, 1, flanger, "Flanger");
    add<Radio> (P::ModFxType, 2, phaser, "Phaser");
    add<SquarePad>();

    // ---- LFOs
    using Kind = VSlider::Kind;
    add<VSlider> (P::Lfo1Eg, lfo[0], Kind::FromCentre);
    add<VSlider> (P::Lfo1Rate, lfo[1], Kind::FromBottom);
    add<VSlider> (P::Lfo2Rate, lfo[2], Kind::FromCentre);
    add<Lcd> (P::Lfo1Eg, lfo1Eg);
    add<Lcd> (P::Lfo1Rate, lfo1Rate);
    add<Lcd> (P::Lfo2Rate, lfo2Rate);
    for (int i = 0; i < 7; ++i)
    {
        add<Radio> (P::Lfo1Wave, i, Point (waveLeft, waveRow (i)));
        add<Radio> (P::Lfo2Wave, i, Point (waveRight, waveRow (i)));
    }

    // ---- envelopes
    add<VSlider> (P::Env1AtkMin, env1[0], Kind::Plain, P::Env1AtkMax);
    add<VSlider> (P::Env1Dec, env1[1], Kind::FromBottom);
    add<EnvLetter> (P::Env1Release, Point (env1[1], headingRow));
    add<Lcd> (P::Env1Mode, env1Mode, Align::Centre, true);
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

    // ---- faixa central
    vector = std::make_unique<VectorPage> (*this);
    router = std::make_unique<RouterPage> (*this);
    addChildComponent (*vector);
    addChildComponent (*router);
    add<TargetBox>();
    add<PageButtons> ([this] (bool showRouter) { setRouterPage (showRouter); });
    setRouterPage (processor.uiState().routerPage);

    // ---- faixa de baixo: macros ou controladores MIDI
    addAndMakeVisible (strip);
    stripButtons = add<StripButtons>();
    for (int i = 0; i < (int) std::size (kMacroSpots); ++i) macroControls.push_back (add<RingKnobControl> (kMacroSpots[i].param, macroKnob (i)));
    for (int i = 0; i < es3::kNumCtrlSlots; ++i) midiControls.push_back (add<Lcd> (P::CtrlA + i, ctrl (i), Align::Centre, true));

    // ---- o que fica por cima
    addChildComponent (face);
    face.setBounds (0, kHeader, kWidth, kHeight - kHeader);
    advanced = std::make_unique<AdvancedPage> (*this);
    addChildComponent (*advanced);
    addChildComponent (help);
    help.setBounds (getLocalBounds());
    addChildComponent (report);
    report.setBounds (getLocalBounds());
    header = std::make_unique<Header> (*this, [this] { setAdvancedVisible (! advancedVisible()); });
    addAndMakeVisible (*header);
    header->onExtra = [this] (Header::Button b)
    {
        using Choice = ES3Processor::PanelChoice;
        if (b == Header::Back) called = es3::Synth::Es3;
        setPanelChoice (b == Header::Back ? Choice::Es3 : processor.uiState().panel == Choice::Editing ? Choice::Own : Choice::Editing);
        refreshNow();
    };
    addChildComponent (welcome);
    welcome.setBounds (getLocalBounds());
    for (auto* c : std::initializer_list<juce::Component*> { &valueView, &tipView, &window, &dropHint }) addChildComponent (c);
    window.onOpenOrClose = [this] { arrange(); };
    stripChanged();

    const bool newcomer = prefs.welcomed.isEmpty() && ! userfolder::presets().isDirectory();       // nenhum ES3 foi usado aqui antes
    processor.presets().installFactory();                        // se a pasta nao puder ser gravada, o menu usa os de dentro do programa
    processor.digiwaveLibrary().installNative();
    settingsSeen = settings->revision();
    presetsSeen = watcher->presetsRevision();
    wavesSeen = watcher->digiwavesRevision();
    foldersChanged();                                            // algo pode ter mudado enquanto a janela estava fechada
    if (prefs.welcomed != Settings::installation()) { welcome.open (newcomer ? WelcomePage::View::Steps : WelcomePage::View::Changes); arrange(); }
    refreshNow();
    updates->look();
    startTimerHz (30);
}

Panel::~Panel()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

// ==================================================================== relogio
bool Panel::animate (double seconds, bool instantly)
{
    instantly = instantly || ! prefs.animations;
    bool moving = false;
    const bool parallel = processor.param (P::FltSeries).get() < 0.5f;
    if (turning.step (parallel, seconds, instantly ? 0.0f : 1.5f))
    {
        moving = true;
        discAngle = 90.0f * turning.position();                  // em paralelo, um filtro fica sobre o outro
        for (auto* piece : discPieces) piece->turn (discAngle);
    }
    plate.settle (! moving);
    for (auto& c : controls) moving = c->animate (seconds, instantly) || moving;
    return moving;
}

void Panel::refreshNow()
{
    if (settings->revision() != settingsSeen) settingsChanged();
    for (auto& c : controls) c->refresh();
    vector->refresh();
    router->refresh();
    advanced->refresh();
    chooseFace();
    header->refresh (advancedVisible(), extra());
    animate (clock, true);
    plate.settle (true);
}

void Panel::tick (double seconds)
{
    clock = seconds;
    if (settings->revision() != settingsSeen) settingsChanged();
    if (watcher->presetsRevision() != presetsSeen || watcher->digiwavesRevision() != wavesSeen)
    {
        presetsSeen = watcher->presetsRevision();
        wavesSeen = watcher->digiwavesRevision();
        foldersChanged();
    }
    for (auto& c : controls) c->refresh();
    vector->refresh();
    router->refresh();
    advanced->refresh();
    listen (seconds);
    chooseFace();
    header->refresh (advancedVisible(), extra());
    learn();
    announceUpdate();
    arrange();
    const bool moving = animate (seconds, false);
    if (const int interval = moving ? 16 : 33; isTimerRunning() && getTimerInterval() != interval) startTimer (interval);

    if (valueUntil > 0.0 && seconds > valueUntil) { valueUntil = 0.0; valueView.setVisible (false); }
    updateTip (seconds);
}

void Panel::settingsChanged()
{
    settingsSeen = settings->revision();
    const auto before = prefs;
    prefs = settings->get();
    setDarkSkin (prefs.skin == Settings::Skin::Dark);
    lookAndFeel.update (prefs.topBar == Settings::TopBar::Modern);
    if (prefs.language != before.language) processor.presets().rescan();          // nomes das categorias de fabrica
    if (prefs.waves != before.waves) foldersChanged();
    background.redraw();
    plate.redraw();
    strip.redraw();
    header->redraw();
    advanced->redraw();
    help.redraw();
    report.redraw();
    welcome.redraw();
    face.redraw();
    tipView.setVisible (false);
    repaint();
    if (auto* parent = getParentComponent()) parent->repaint();
}

void Panel::foldersChanged()
{
    processor.presets().rescan();
    processor.digiwaveLibrary().rescan();
    processor.updateDigiwaves();
}

// ==================================================================== paginas
void Panel::setRouterPage (bool showRouter)
{
    auto s = processor.uiState();
    s.routerPage = showRouter;
    processor.setUiState (s);
    router->setVisible (showRouter);
    vector->setVisible (! showRouter);
}

void Panel::stripChanged()
{
    const auto s = processor.uiState();
    strip.show (! s.midiStrip);
    for (auto* c : macroControls) c->setVisible (! s.midiStrip);
    for (auto* c : midiControls) c->setVisible (s.midiStrip);
    arrange();
}

void Panel::arrange()
{
    const bool small = processor.uiState().macroOnly && ! face.isVisible() && ! advancedVisible() && ! help.isVisible() && ! covered();
    if (small != compact)
    {
        compact = small;
        const int dy = small ? kHeader - kStripTop : 0;
        strip.setShift (dy);
        stripButtons->setShift (dy);
        for (const auto* some : { &macroControls, &midiControls }) for (auto* c : *some) c->setShift (dy);
        editor.reset();
        tipView.setVisible (false);
        valueView.setVisible (false);
        setSize (kWidth, small ? kHeader + kStripHeight : kHeight);
        if (onLayout) onLayout();
    }
    window.setBounds (getLocalBounds());
    dropHint.setBounds (getLocalBounds());
    if (overlay != nullptr) overlay->setBounds (0, 0, kWidth, kHeight);
}

void Panel::setOverlay (std::unique_ptr<juce::Component> page)
{
    overlay = std::move (page);
    if (overlay != nullptr) addChildComponent (*overlay, getIndexOfChildComponent (&window));
    arrange();
}

void Panel::setAdvancedVisible (bool b)
{
    advanced->setVisible (b);
    help.setVisible (false);
    report.setVisible (false);
    arrange();
    editor.reset();
    tipView.setVisible (false);
    advanced->refresh();
    header->refresh (b, extra());
}

// ==================================================================== arquivos arrastados
void Panel::filesDropped (const juce::StringArray& paths, int, int)
{
    dropHint.setVisible (false);
    Commands::Files files;
    for (const auto& path : paths) files.add (juce::File (path));
    // o programa de onde os arquivos vieram fica esperando a resposta: a importacao comeca depois
    juce::MessageManager::callAsync ([files, safe = juce::Component::SafePointer<Panel> (this)] { if (safe != nullptr) safe->actions.receive (files, true); });
}

// Learn: o proximo controle MIDI que se mexer passa a ser o deste visor.
void Panel::learn()
{
    if (learning < 0 || processor.lastController() < 0) return;
    const int param = learning;
    learning = -1;
    processor.aboutToChange (String (es3::spec (param).name));
    auto& p = processor.param (param);
    p.beginChangeGesture();
    p.setFromUi ((float) processor.lastController());
    p.endChangeGesture();
    processor.clearLastController();
    hideValue (0.0);
}

void Panel::showHelp (bool terms)
{
    editor.reset();
    tipView.setVisible (false);
    valueView.setVisible (false);
    help.open (terms);
    arrange();
}

void Panel::showReport()
{
    editor.reset();
    tipView.setVisible (false);
    valueView.setVisible (false);
    help.setVisible (false);
    report.open();
    arrange();
}

// So depois de fechadas as boas-vindas contam como vistas nesta instalacao.
void Panel::leaveWelcome (WelcomePage::Next next)
{
    welcome.setVisible (false);
    settings->change ([] (Settings::Values& v) { v.welcomed = Settings::installation(); });
    arrange();
    if (next == WelcomePage::Next::Help) showHelp (false);
    if (next == WelcomePage::Next::Import) setAdvancedVisible (true);
    if (next == WelcomePage::Next::Presets) header->click (Header::Name);
}

// ==================================================================== paineis alternativos
Header::Extra Panel::extra() const { return face.isVisible() ? Header::Extra::Shown : hasFace ? Header::Extra::Editing : Header::Extra::None; }

void Panel::setPanelChoice (ES3Processor::PanelChoice c)
{
    auto s = processor.uiState();
    s.panel = c;
    processor.setUiState (s);
}

// Um preset RX1, RXM, RXP, RXE ou RFM2 traz o painel dele. Sem acompanhar os presets, o painel so aparece quando chamado pelo
// nome, e fica enquanto os presets forem do mesmo sintetizador.
void Panel::chooseFace()
{
    using Choice = ES3Processor::PanelChoice;
    const auto origin = processor.presetInfo().synth();
    const auto choice = processor.uiState().panel;
    if (prefs.followSynth) called = origin;
    else if (called != origin) called = es3::Synth::Es3;
    hasFace = called == origin && choice != Choice::Es3 && ! es3::familyControls (origin).empty();
    face.show (hasFace && choice == Choice::Own ? origin : es3::Synth::Es3);
    face.refresh();
}

// So consulta o estado das teclas, sem pedir o teclado para si: as notas e os atalhos do programa de musica continuam funcionando.
void Panel::listen (double seconds)
{
    static const char* letters = "ERSXMPF123";                  // as que formam os nomes
    const bool here = keyDown != nullptr || (isShowing() && editor == nullptr && menusOpen == 0 && ! covered() && (isMouseOver (true) || hasKeyboardFocus (true)));
    if (typed.isNotEmpty() && seconds - typedAt > 2.0) typed = {};
    String now;
    for (size_t i = 0; i < pressed.size(); ++i)
    {
        const int code = letters[i];
        auto down = [this] (int key) { return keyDown != nullptr ? keyDown (key) : juce::KeyPress::isKeyCurrentlyDown (key); };
        const bool d = here && (down (code) || (code < 'A' && down (juce::KeyPress::numberPad0 + (code - '0'))));
        if (d && ! pressed[i]) now << String::charToString ((juce::juce_wchar) code);
        pressed[i] = d;
    }
    if (now.isEmpty()) return;
    typedAt = seconds;

    // teclas apertadas quase juntas chegam no mesmo passo do relogio: vale a ordem que continua um nome
    auto name = [] (es3::Synth s) { return String (es3::synthInfo (s).name); };
    auto continues = [&] (const String& text)
    {
        for (int length = juce::jmin (4, text.length()); length > 0; --length)
            for (int s = 0; s < es3::kNumSynths; ++s) if (name ((es3::Synth) s).startsWith (text.getLastCharacters (length))) return length;
        return 0;
    };
    while (now.isNotEmpty())
    {
        int best = 0;
        for (int i = 1; i < now.length(); ++i)
            if (continues (typed + now.substring (i, i + 1)) > continues (typed + now.substring (best, best + 1))) best = i;
        typed = (typed + now.substring (best, best + 1)).getLastCharacters (8);
        now = now.substring (0, best) + now.substring (best + 1);
        const auto origin = processor.presetInfo().synth();
        const bool home = typed.endsWith (name (es3::Synth::Es3));
        if (! home && (es3::familyControls (origin).empty() || ! typed.endsWith (name (origin)))) continue;
        typed = {};
        called = home ? es3::Synth::Es3 : origin;
        setPanelChoice (home ? ES3Processor::PanelChoice::Es3 : ES3Processor::PanelChoice::Own);
    }
}

// Uma versao pode sair com o ES3 aberto ha horas: a consulta se repete enquanto a janela existir.
void Panel::announceUpdate()
{
    if (nextLook == 0.0) nextLook = clock + UpdateNotice::kEverySeconds;                  // a primeira foi feita ao abrir
    if (clock >= nextLook) { nextLook = clock + UpdateNotice::kEverySeconds; updates->look(); }
    if (! updates->waiting() || covered() || menusOpen > 0 || editor != nullptr || juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) return;
    if (const auto version = updates->take(); version.isNotEmpty())
    {
        actions.newVersion (version);
        if (callAttention) callAttention();
    }
}

// ==================================================================== janela de ajuda
const TipSource* Panel::tipSourceAt (Point p) const
{
    if (covered()) return nullptr;
    for (auto* c = const_cast<Panel*> (this)->getComponentAt (p); c != nullptr && c != this; c = c->getParentComponent())
        if (const auto* source = dynamic_cast<const TipSource*> (c)) return source;
    return nullptr;
}

int Panel::tipKeyAt (Point p) const { const auto* source = tipSourceAt (p); return source != nullptr ? source->tipAt (p) : (int) tip::None; }

String Panel::tipValue (int key) const
{
    if (key >= 0 && key < es3::kNumParams) { const auto& p = processor.param (key); return p.text (p.get()); }
    if (key == tip::Undo) return processor.undoName();
    if (key == tip::Redo) return processor.redoName();
    return {};
}

// A primeira dica espera o mouse parar um instante. Com ela a mostra, a do controle seguinte vem na hora, como no Serum.
void Panel::updateTip (double seconds)
{
    constexpr double kDelay = 0.6, kWarm = 0.8;
    const auto mouse = mousePosition ? mousePosition() : getMouseXYRelative().toFloat();
    if (mouse.getDistanceFrom (mouseSeen) > 1.5f) { mouseSeen = mouse; mouseStill = seconds; }

    const auto* source = prefs.tips ? tipSourceAt (mouse) : nullptr;
    if (source != nullptr && ! mousePosition)
    {
        // so com o mouse realmente sobre esta janela, e nao sobre outra que a cobre
        const auto* under = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
        if (under == nullptr || (under != this && ! isParentOf (under))) source = nullptr;
    }
    const int key = source != nullptr ? source->tipAt (mouse) : (int) tip::None;
    if (juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown() || menusOpen > 0 || editor != nullptr || covered() || valueView.isVisible() || compact)
    {
        tipView.setVisible (false);
        tipRefused = key;
        tipWarm = 0.0;
        mouseStill = seconds;
        return;
    }
    if (key != tipRefused) tipRefused = tip::None;
    if (key == tip::None || key == tipRefused) { tipView.setVisible (false); return; }
    if (tipView.key() == key) { tipView.update (tipValue (key)); tipWarm = seconds + kWarm; return; }        // andar dentro do mesmo controle nao fecha a janela
    if (seconds > tipWarm && seconds - mouseStill < kDelay) { tipView.setVisible (false); return; }

    auto content = tipFor (key);
    if (key == tip::PresetName)
        if (const auto comment = processor.presets().currentComment(); comment.isNotEmpty()) content = { processor.presets().currentName(), comment };
    auto control = source->tipArea (mouse);
    if (control.isEmpty() || control.getHeight() > 120.0f) control = Rect (2.0f, 26.0f).withCentre (mouse);
    tipView.show (key, content, control, tipValue (key));
    tipWarm = seconds + kWarm;
}

// ==================================================================== Services
void Panel::showValue (Rect control, std::vector<Reading> readings) { valueUntil = 0.0; valueView.show (control, std::move (readings)); }
void Panel::hideValue (double after)                                { valueUntil = clock + after + 1.0e-6; }

void Panel::typeText (Rect area, const String& initial, std::function<bool (const String&)> accept)
{
    editor.reset();
    editor = std::make_unique<juce::TextEditor>();
    const auto r = area.withSizeKeepingCentre (juce::jlimit (46.0f, 90.0f, area.getWidth() + 8.0f), 15.0f);
    editor->setBounds (r.getSmallestIntegerContainer().constrainedWithin (getLocalBounds()));
    editor->setFont (font (Face::Ui, 6.6f));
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

int Panel::menuRows() const
{
    const float scale = juce::jmax (0.1f, juce::Component::getApproximateScaleFactorForComponent (this));
    const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds());
    const float height = display != nullptr ? (float) display->userBounds.getHeight() : 900.0f;
    return juce::jmax (8, (int) ((height / scale - 34.0f) / (float) Look::rowHeight (Look::capFor (scale))));
}

void Panel::showMenu (juce::PopupMenu& m, const juce::PopupMenu::Options& options, std::function<void (int)> chosen)
{
    tipView.setVisible (false);
    lookAndFeel.setMenuScale (juce::Component::getApproximateScaleFactorForComponent (this));
    if (onMenu) { onMenu (m, std::move (chosen)); return; }
    m.setLookAndFeel (&lookAndFeel);
    ++menusOpen;
    m.showMenuAsync (options.withDeletionCheck (*this), [this, safe = juce::Component::SafePointer<Panel> (this), done = std::move (chosen)] (int choice)
    {
        if (safe == nullptr) return;
        --menusOpen;
        done (choice);
    });
}

void Panel::message (const String& title, const String& body)
{
    tipView.setVisible (false);
    window.message (title, body);
    if (onMessage) onMessage (title, body);
}

} // namespace ui
