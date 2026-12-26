#include "AudioPage.h"

namespace standalone
{

using namespace ui;

namespace
{
const Rect kPlate { 62, 88, 576, 338 }, kSound { 76, 126, 366, 256 }, kMidi { 450, 126, 174, 256 };
constexpr float kFirstRow = 168.0f, kRowStep = 23.0f, kBoxLeft = 196.0f, kBoxWidth = 232.0f, kKeyboardStep = 16.0f;
constexpr int kMostKeyboards = 11;

String samples (int n, double rate) { return String (n) + say (" amostras  (", " samples  (") + String (1000.0 * n / juce::jmax (1.0, rate), 1) + " ms)"; }
Colour warning() { return nightSkin() ? Colour (0xffffa63d) : Colour (0xffa33a00); }
}

AudioPage::AudioPage (Services& s, juce::AudioDeviceManager& m, std::function<void()> saved) : services (s), manager (m), onSaved (std::move (saved))
{
    setVisible (false);
    setBounds (0, 0, kWidth, kHeight);
    setWantsKeyboardFocus (true);
    manager.addChangeListener (this);
}

AudioPage::~AudioPage() { manager.removeChangeListener (this); }

void AudioPage::open()
{
    choices.forget();
    problem.clear();
    hover = -1;
    inputs = standalone::keyboards();
    status = statusLine();
    setVisible (true);
    if (isShowing()) grabKeyboardFocus();
    repaint();
}

void AudioPage::close() { setVisible (false); }

void AudioPage::visibilityChanged() { if (isVisible()) startTimerHz (4); else stopTimer(); }

// ==================================================================== o que mudou por fora
void AudioPage::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (! isVisible()) return;
    inputs = standalone::keyboards();
    status = statusLine();
    repaint();
}

void AudioPage::timerCallback()
{
    const auto now = statusLine();
    if (now != status) { status = now; repaint(); }
}

String AudioPage::statusLine() const
{
    auto* device = manager.getCurrentAudioDevice();
    if (device == nullptr) return {};
    const double rate = juce::jmax (1.0, device->getCurrentSampleRate());
    const int own = device->getXRunCount(), gaps = own >= 0 ? own : manager.getXRunCount();
    return say ("Atraso até a saída: cerca de ", "Delay to the output: about ") + String (juce::roundToInt (1000.0 * device->getOutputLatencyInSamples() / rate)) + " ms"
         + say ("     Falhas no som: ", "     Dropouts: ") + String (gaps);
}

// ==================================================================== botoes
Rect AudioPage::areaOf (Button b) const
{
    const float bottom = kPlate.getBottom() - 32.0f;
    switch (b)
    {
        case Type: case Output: case Rate: case Size: return { kBoxLeft, kFirstRow - 7.5f + kRowStep * (float) (int) b, kBoxWidth, 15.0f };
        case Test:   return { kSound.getX(), bottom, 84.0f, 18.0f };
        case Driver: { auto* d = manager.getCurrentAudioDevice(); return d != nullptr && d->hasControlPanel() ? Rect (kSound.getX() + 92.0f, bottom, 104.0f, 18.0f) : Rect(); }
        case Close:  return { kMidi.getRight() - 84.0f, bottom, 84.0f, 18.0f };
        default:     return {};
    }
}

Rect AudioPage::keyboardArea (int i) const { return { kMidi.getX() + 10.0f, kFirstRow - 8.0f + kKeyboardStep * (float) i, kMidi.getWidth() - 20.0f, kKeyboardStep }; }

String AudioPage::valueOf (Button b) const
{
    auto* device = manager.getCurrentAudioDevice();
    if (b == Type) return Choices::shown (manager.getCurrentAudioDeviceType());
    if (device == nullptr) return b == Output ? say ("Nenhuma saída de som", "No sound output") : String ("-");
    if (b == Output) return manager.getAudioDeviceSetup().outputDeviceName;
    if (b == Rate) return String (juce::roundToInt (device->getCurrentSampleRate())) + " Hz";
    return samples (device->getCurrentBufferSizeSamples(), device->getCurrentSampleRate());
}

int AudioPage::buttonAt (Point p) const
{
    for (int b = 0; b < kButtons; ++b) if (areaOf ((Button) b).contains (p)) return b;
    for (int i = 0; i < juce::jmin (kMostKeyboards, inputs.size()); ++i) if (keyboardArea (i).contains (p)) return kButtons + i;
    return -1;
}

void AudioPage::menu (Button b, std::vector<std::pair<String, String>> rows, int current, std::function<String (int)> choose)
{
    juce::PopupMenu m;
    if (rows.empty()) m.addItem (-1, say ("Nenhuma opção", "No options"), false);
    for (int i = 0; i < (int) rows.size(); ++i)
    {
        juce::PopupMenu::Item item (rows[(size_t) i].first);
        item.itemID = i + 1;
        item.isTicked = i == current;
        item.shortcutKeyDescription = rows[(size_t) i].second;
        m.addItem (std::move (item));
    }
    const auto field = localAreaToGlobal (areaOf (b).toNearestInt());
    const auto options = juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (field).withMinimumWidth (field.getWidth());
    services.showMenu (m, options, [safe = juce::Component::SafePointer<AudioPage> (this), choose = std::move (choose), current] (int chosen)
    {
        if (safe == nullptr || chosen <= 0 || chosen - 1 == current) return;
        juce::MouseCursor::showWaitCursor();                // abrir a placa pode levar um instante
        safe->problem = choose (chosen - 1);
        juce::MouseCursor::hideWaitCursor();
        if (safe->problem.isEmpty() && safe->onSaved) safe->onSaved();
        safe->status = safe->statusLine();
        safe->repaint();
    });
}

void AudioPage::click (Button b)
{
    using Rows = std::vector<std::pair<String, String>>;
    auto* device = manager.getCurrentAudioDevice();
    const auto type = manager.getCurrentAudioDeviceType();
    auto otherMode = [type] (const String& t) { return t == type ? String() : Choices::shown (t); };
    switch (b)
    {
        case Type:
        {
            Rows rows;
            const auto all = choices.types();
            for (const auto& t : all) rows.push_back ({ Choices::shown (t), {} });
            menu (b, rows, all.indexOf (type), [this, all] (int i) { return choices.setType (all[i]); });
            break;
        }
        case Output:
        {
            Rows rows;
            const auto all = choices.outputs();
            for (const auto& o : all) rows.push_back ({ o, {} });
            menu (b, rows, device != nullptr ? all.indexOf (manager.getAudioDeviceSetup().outputDeviceName) : -1, [this, all] (int i) { return choices.setOutput (all[i]); });
            break;
        }
        case Rate:
        {
            Rows rows;
            int current = -1;
            const auto all = choices.rates();
            for (const auto& r : all)
            {
                if (r.type == type && r.hz == juce::roundToInt (device->getCurrentSampleRate())) current = (int) rows.size();
                rows.push_back ({ String (r.hz) + " Hz", otherMode (r.type) });
            }
            menu (b, rows, current, [this, all] (int i) { return choices.setRate (all[(size_t) i]); });
            break;
        }
        case Size:
        {
            Rows rows;
            int current = -1;
            juce::MouseCursor::showWaitCursor();
            const auto all = choices.sizes();
            juce::MouseCursor::hideWaitCursor();
            for (const auto& s : all)
            {
                if (s.type == type && s.samples == device->getCurrentBufferSizeSamples()) current = (int) rows.size();
                rows.push_back ({ samples (s.samples, device->getCurrentSampleRate()), otherMode (s.type) });
            }
            menu (b, rows, current, [this, all] (int i) { return choices.setSize (all[(size_t) i]); });
            break;
        }
        case Test:   manager.playTestSound(); break;
        case Driver: showDriver(); break;
        case Close:  close(); break;
        default: break;
    }
}

// O painel do proprio driver, como o do ASIO: o que mudar la so vale com a placa aberta de novo.
void AudioPage::showDriver()
{
    auto* device = manager.getCurrentAudioDevice();
    if (device == nullptr || ! device->showControlPanel()) return;
    manager.closeAudioDevice();
    manager.restartLastAudioDevice();
    if (onSaved) onSaved();
    repaint();
}

void AudioPage::toggleKeyboard (int i)
{
    if (! juce::isPositiveAndBelow (i, inputs.size())) return;
    const auto keyboard = inputs[i];
    const bool on = ! manager.isMidiInputDeviceEnabled (keyboard.identifier);
    manager.setMidiInputDeviceEnabled (keyboard.identifier, on);
    problem = on && ! manager.isMidiInputDeviceEnabled (keyboard.identifier)
            ? keyboard.name + say (" não abriu: outro programa pode estar usando este teclado.", " did not open: another program may be using this keyboard.") : String();
    if (onSaved) onSaved();
    repaint();
}

// ==================================================================== mouse e teclado
void AudioPage::mouseDown (const juce::MouseEvent& e)
{
    const int b = buttonAt (e.position);
    if (b >= kButtons) toggleKeyboard (b - kButtons);
    else if (b >= 0) click ((Button) b);
    else if (! kPlate.contains (e.position)) close();
}

void AudioPage::mouseMove (const juce::MouseEvent& e)
{
    if (const int now = buttonAt (e.position); now != hover) { hover = now; repaint(); }
}

bool AudioPage::keyPressed (const juce::KeyPress& k)
{
    if (k != juce::KeyPress::escapeKey && k != juce::KeyPress::returnKey) return false;
    close();
    return true;
}

// ==================================================================== desenho
void AudioPage::paint (Graphics& g)
{
    windowPlate (g, kPlate, say ("Áudio e MIDI", "Audio & MIDI"));
    card (g, kSound, say ("Som", "Sound"));
    card (g, kMidi, say ("Teclados MIDI", "MIDI keyboards"));

    const auto strong = ink (0xff1b3039), soft = ink (0xff3c5661);
    const char* names[][2] = { { "Sistema", "System" }, { "Saída", "Output" }, { "Taxa de amostragem", "Sample rate" }, { "Tamanho do buffer", "Buffer size" } };
    const bool working = manager.getCurrentAudioDevice() != nullptr;
    for (int i = Type; i <= Size; ++i)
    {
        const auto r = areaOf ((Button) i);
        text (g, say (names[i][0], names[i][1]), { kSound.getX() + 14.0f, r.getCentreY() }, 6.4f, strong, Face::Ui, Align::Left);
        popupBox (g, r, valueOf ((Button) i), hover == i, working || i <= Output);
    }

    const Rect about { kSound.getX() + 14.0f, areaOf (Size).getBottom() + 16.0f, kSound.getWidth() - 28.0f, 0.0f };
    const bool trouble = problem.isNotEmpty();
    const auto body = trouble ? problem
                    : ! working ? say ("O ES3 não encontrou por onde tocar. Ligue um fone ou uma caixa de som, ou escolha outro sistema acima.", "ES3 found nowhere to play. Connect headphones or speakers, or choose another system above.")
                    : Choices::about (manager.getCurrentAudioDeviceType());
    const float used = paragraph (g, body, about, 6.2f, 12.0f, trouble || ! working ? warning() : soft, trouble || ! working ? Face::UiBold : Face::Ui);
    if (working)
        paragraph (g, say ("Buffer menor: responde mais rápido ao teclado. Maior: evita falhas em computadores lentos.", "Smaller buffer: faster response to the keyboard. Larger: avoids dropouts on slow computers."),
                   about.translated (0.0f, used + 6.0f), 6.2f, 12.0f, soft);
    text (g, status, { about.getX(), kSound.getBottom() - 14.0f }, 6.2f, strong, Face::UiBold, Align::Left, 0.0f, about.getWidth());

    // ---- teclados
    const int shown = juce::jmin (kMostKeyboards, inputs.size());
    for (int i = 0; i < shown; ++i)
    {
        const auto r = keyboardArea (i);
        radio (g, { r.getX() + 9.0f, r.getCentreY() }, manager.isMidiInputDeviceEnabled (inputs[i].identifier));
        text (g, inputs[i].name, { r.getX() + 20.0f, r.getCentreY() }, 6.4f, strong, Face::Ui, Align::Left, 0.0f, r.getWidth() - 22.0f);
    }
    const Rect hint { kMidi.getX() + 14.0f, kFirstRow - 4.0f + (shown > 0 ? kKeyboardStep * (float) shown + 8.0f : 0.0f), kMidi.getWidth() - 28.0f, 0.0f };
    if (shown < 9)
        paragraph (g, shown == 0 ? say ("Nenhum teclado encontrado. Ligue um: ele aparece aqui na hora e já começa a tocar.\n\nSem ele, use o mouse no teclado da janela ou as teclas A, W, S, E, D, F…",
                                        "No keyboard found. Plug one in: it appears here at once and is ready to play.\n\nWithout one, use the mouse on the keyboard of the window or the keys A, W, S, E, D, F…")
                                 : say ("Um teclado novo já entra ligado.", "A new keyboard starts turned on."), hint, 6.2f, 12.0f, soft);

    bevelButton (g, areaOf (Test), say ("Testar o som", "Test the sound"), hover == Test, working);
    if (const auto r = areaOf (Driver); ! r.isEmpty()) bevelButton (g, r, say ("Painel do driver", "Driver panel"), hover == Driver);
    bevelButton (g, areaOf (Close), say ("Fechar", "Close"), hover == Close);
}

} // namespace standalone
