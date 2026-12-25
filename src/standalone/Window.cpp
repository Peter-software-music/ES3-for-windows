#include "Window.h"

namespace standalone
{

using namespace ui;

namespace
{
constexpr int kBar = 28;                                    // altura da barra do titulo

bool modern() { return juce::SharedResourcePointer<Settings>()->get().topBar == Settings::TopBar::Modern; }
Colour barInk() { return modern() ? Colour (0xffd6d6d8) : ink (0xff10191d); }

// Minimizar e fechar: tracos finos, que acendem com o mouse.
class ControlButton final : public juce::Button
{
public:
    explicit ControlButton (int t) : Button (t == juce::DocumentWindow::closeButton ? "Close" : "Minimise"), closes (t == juce::DocumentWindow::closeButton) { setWantsKeyboardFocus (false); }

    void paintButton (Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat();
        if (over || down)
        {
            g.setColour (closes ? Colour (down ? 0xffa11f14 : 0xffc42b1c) : barInk().withAlpha (down ? 0.24f : 0.14f));
            g.fillRect (r);
        }
        const auto c = r.getCentre();
        const float k = 5.0f, one = Pixels (g).line (1.2f);
        g.setColour (closes && (over || down) ? juce::Colours::white : barInk());
        if (closes)
        {
            g.drawLine (c.x - k, c.y - k, c.x + k, c.y + k, one);
            g.drawLine (c.x - k, c.y + k, c.x + k, c.y - k, one);
        }
        else g.fillRect (Pixels (g) (Rect (c.x - k, c.y, 2.0f * k, one)));
    }

private:
    bool closes;
};
}

// ==================================================================== o ES3 na placa de som
Host::Host (juce::PropertySet* p, std::unique_ptr<juce::AudioDeviceManager> m) : properties (p), manager (std::move (m))
{
    using Processor = juce::AudioProcessor;
    juce::PluginHostType::jucePlugInClientCurrentWrapperType = Processor::wrapperType_Standalone;
    Processor::setTypeOfNextNewPlugin (Processor::wrapperType_Standalone);
    plugin = std::make_unique<ES3Processor>();
    Processor::setTypeOfNextNewPlugin (Processor::wrapperType_Undefined);
    plugin->disableNonMainBuses();                          // sem Side Chain: o programa nao ouve a placa
    plugin->setRateAndBufferSizeDetails (44100, 512);

    manager->addAudioCallback (&player);
    manager->addMidiInputDeviceCallback ({}, &player);
    const auto saved = properties != nullptr ? properties->getXmlValue ("audioSetup") : nullptr;
    manager->initialise (0, 2, saved.get(), true);
    welcome();
    plugged = juce::MidiDeviceListConnection::make ([this] { welcome(); });

    juce::MemoryBlock state;
    if (properties != nullptr && state.fromBase64Encoding (properties->getValue ("filterState")) && state.getSize() > 0)
        plugin->setStateInformation (state.getData(), (int) state.getSize());
    player.setProcessor (plugin.get());
}

Host::~Host()
{
    plugged = {};
    saveAudio();
    player.setProcessor (nullptr);
    manager->removeMidiInputDeviceCallback ({}, &player);
    manager->removeAudioCallback (&player);
    manager->closeAudioDevice();
}

void Host::welcome()
{
    if (properties == nullptr) return;
    auto seen = juce::StringArray::fromLines (properties->getValue ("midiSeen"));
    seen.removeEmptyStrings();
    const int before = seen.size();
    for (const auto& keyboard : keyboards())
        if (! seen.contains (keyboard.identifier))
        {
            seen.add (keyboard.identifier);
            manager->setMidiInputDeviceEnabled (keyboard.identifier, true);
        }
    if (seen.size() != before) properties->setValue ("midiSeen", seen.joinIntoString ("\n"));
}

void Host::saveAudio()
{
    if (properties == nullptr) return;
    const auto xml = manager->createStateXml();
    properties->setValue ("audioSetup", xml.get());
    if (auto* file = dynamic_cast<juce::PropertiesFile*> (properties)) file->saveIfNeeded();
}

void Host::saveSound()
{
    if (properties == nullptr) return;
    juce::MemoryBlock state;
    plugin->getStateInformation (state);
    properties->setValue ("filterState", state.toBase64Encoding());
    if (auto* file = dynamic_cast<juce::PropertiesFile*> (properties)) file->saveIfNeeded();
}

// ==================================================================== a moldura
void WindowLook::fillResizableWindowBackground (Graphics& g, int w, int h, const juce::BorderSize<int>& border, juce::ResizableWindow&)
{
    const float bar = (float) (kBar + border.getTop());
    const auto top = modern() ? Colour (0xff1d1d1f) : metal (0xffb2bcc1), low = modern() ? Colour (0xff161617) : metal (0xff97a2a8);      // continua na barra do ES3
    g.fillAll (modern() ? Colour (0xff0c0c0d) : metal (0xff6d7a81));
    g.setGradientFill (juce::ColourGradient (top, 0, 0, low, 0, bar, false));
    g.fillRect (Rect (0, 0, (float) w, bar));
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRect (Rect (0, 0, (float) w, (float) h), Pixels (g).line (1.0f));
}

void WindowLook::drawDocumentWindowTitleBar (juce::DocumentWindow& window, Graphics& g, int, int h, int, int, const juce::Image*, bool)
{
    const float y = 0.5f * (float) h;
    const auto colour = barInk().withMultipliedAlpha (window.isActiveWindow() ? 1.0f : 0.6f);
    discLogo (g, { 16.0f, y }, 8.5f);
    text (g, window.getName(), { 31.0f, y }, 9.0f, colour, Face::UiBold, Align::Left);
}

juce::Button* WindowLook::createDocumentWindowButton (int type) { return new ControlButton (type); }

void WindowLook::positionDocumentWindowButtons (juce::DocumentWindow&, int x, int y, int w, int h, juce::Button* minimise, juce::Button* maximise, juce::Button* close, bool)
{
    int right = x + w;
    for (auto* b : { close, maximise, minimise })
        if (b != nullptr) { right -= 42; b->setBounds (right, y, 42, h); }
}

int Window::AudioButton::width() const
{
    return juce::roundToInt (textWidth (getButtonText(), 8.0f, Face::UiBold)) + (silent ? 36 : 24);
}

void Window::AudioButton::paintButton (Graphics& g, bool over, bool down)
{
    const Pixels px (g);
    const auto r = px (getLocalBounds().toFloat().reduced (0.5f));
    if (modern())
    {
        g.setColour (Colour (down ? 0xff4a4a4e : over ? 0xff3a3a3d : 0xff2b2b2d));
        g.fillRoundedRectangle (r, 4.0f);
    }
    else
    {
        g.setColour (metal (0xff2b3b44));
        g.fillRoundedRectangle (r, 4.0f);
        g.setGradientFill (juce::ColourGradient (metal (over ? 0xffd0d9dd : 0xffbcc6cb), 0, r.getY(), metal (down ? 0xff7d8b93 : 0xff97a4ab), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r.reduced (px.line (1.0f)), 3.4f);
    }
    float x = r.getX() + 12.0f;
    if (silent)
    {
        g.setColour (Colour (0xffffa63d));
        g.fillEllipse (Rect (7.0f, 7.0f).withCentre ({ x + 1.0f, r.getCentreY() }));
        x += 12.0f;
    }
    ui::text (g, getButtonText(), { x, r.getCentreY() }, 8.0f, barInk(), Face::UiBold, Align::Left);
}

// ==================================================================== a janela
Window::Window (Host& h) : DocumentWindow ("ES3", juce::Colours::black, minimiseButton | closeButton, false), host (h)
{
    setLookAndFeel (&windowLook);
    setTitleBarHeight (kBar);
    setTitleBarButtonsRequired (minimiseButton | closeButton, false);
    Component::addAndMakeVisible (button);
    button.onClick = [this] { if (audio->isVisible()) audio->close(); else openAudio(); };

    view = dynamic_cast<ES3Editor*> (host.processor().createEditorAndMakeActive());
    jassert (view != nullptr);
    auto page = std::make_unique<AudioPage> (view->getPanel(), host.devices(), [this] { host.saveAudio(); });
    audio = page.get();
    view->getPanel().setOverlay (std::move (page));
    view->getPanel().audioSystem = [this]
    {
        const auto* device = host.devices().getCurrentAudioDevice();
        return device != nullptr ? device->getTypeName() + ", " + device->getName() : say ("nenhuma saída de som", "no sound output");
    };

    setConstrainer (&limits);
    setContentOwned (view, true);
    setResizable (true, false);
    timerCallback();
    addToDesktop();                                         // so agora, com tudo pronto: cada ajuste acima criaria a janela de novo
    setBoundsConstrained (firstPlace());
    startTimerHz (4);
}

Window::~Window()
{
    stopTimer();
    if (auto* p = host.settings())
    {
        p->setValue ("windowX", getX());
        p->setValue ("windowY", getY());
    }
    host.processor().editorBeingDeleted (view);
    clearContentComponent();
    view = nullptr;
    setConstrainer (nullptr);
    setLookAndFeel (nullptr);
}

// Onde a janela estava da ultima vez, se ainda couber em alguma tela; senao, no meio.
juce::Rectangle<int> Window::firstPlace() const
{
    const auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto size = getLocalBounds();
    if (displays.displays.isEmpty()) return size;
    constexpr int none = -100000;
    auto* p = host.settings();
    const int x = p != nullptr ? p->getIntValue ("windowX", none) : none, y = p != nullptr ? p->getIntValue ("windowY", none) : none;
    if (x == none || y == none) return size.withCentre (displays.getPrimaryDisplay()->userBounds.toNearestInt().getCentre());
    const auto screen = displays.getDisplayForRect (size.withPosition (x, y))->userBounds.toNearestInt();
    return size.withPosition (juce::jlimit (screen.getX(), juce::jmax (screen.getX(), screen.getRight() - size.getWidth()), x),
                              juce::jlimit (screen.getY(), juce::jmax (screen.getY(), screen.getBottom() - size.getHeight()), y));
}

juce::BorderSize<int> Window::Limits::getAdditionalBorder() const
{
    juce::BorderSize<int> frame;
    if (auto* peer = window.getPeer())
        if (const auto native = peer->getFrameSizeIfPresent()) frame = *native;
    return frame.addedTo (window.getContentComponentBorder());
}

void Window::timerCallback()
{
    const bool silent = host.devices().getCurrentAudioDevice() == nullptr;
    if (preferences->revision() == preferencesSeen && silent == button.silent) return;
    preferencesSeen = preferences->revision();
    button.silent = silent;
    button.setButtonText (say ("Áudio e MIDI", "Audio & MIDI"));
    resized();
    repaint();
}

void Window::resized()
{
    DocumentWindow::resized();
    button.setBounds (getTitleBarArea().getX() + 66, getTitleBarArea().getY() + 5, button.width(), kBar - 9);
}

void Window::openAudio()
{
    audio->open();
}

void Window::closeButtonPressed()
{
    host.saveSound();
    juce::JUCEApplicationBase::quit();
}

// Dentro de um programa de musica, estas teclas sao dele. Aqui nao ha outro dono.
bool Window::keyPressed (const juce::KeyPress& k)
{
    using juce::KeyPress; using juce::ModifierKeys;
    auto& processor = host.processor();
    if (k == KeyPress ('z', ModifierKeys::commandModifier, 0)) { processor.undo(); return true; }
    if (k == KeyPress ('y', ModifierKeys::commandModifier, 0) || k == KeyPress ('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0)) { processor.redo(); return true; }
    return DocumentWindow::keyPressed (k);
}

} // namespace standalone
