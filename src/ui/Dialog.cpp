#include "Dialog.h"

namespace ui
{

namespace
{
constexpr float kMargin = 20.0f, kTitleHeight = 26.0f, kCap = 6.6f, kLine = 12.6f, kButtonHeight = 18.0f, kFieldHeight = 18.0f, kAboutTop = 62.0f;

String aboutText()
{
    return say ("Sintetizador de três osciladores inspirado no comportamento do ES2 clássico.\n"
                "\n"
                "Projeto independente, sem fins lucrativos e gratuito. Não é um produto da Apple e não tem vínculo com ela. ES2 e Logic são marcas da Apple Inc.\n"
                "\n"
                "Formas de onda, presets e desenhos são próprios do ES3. As Digiwaves do ES2 não acompanham o programa: só aparecem se você importar as suas.\n"
                "\n"
                "Código aberto sob a licença GNU AGPL versão 3. Feito com JUCE. VST é marca da Steinberg Media Technologies GmbH.",
                "Three-oscillator synthesizer inspired by the behaviour of the classic ES2.\n"
                "\n"
                "An independent, non-profit and free project. It is not an Apple product and is not affiliated with Apple. ES2 and Logic are trademarks of Apple Inc.\n"
                "\n"
                "Waveforms, presets and drawings are ES3's own. The ES2 Digiwaves are not included: they only appear if you import your own.\n"
                "\n"
                "Open source under the GNU AGPL version 3. Made with JUCE. VST is a trademark of Steinberg Media Technologies GmbH.");
}
}

Dialog::Dialog()
{
    setVisible (false);
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (true);
}

Dialog::~Dialog() = default;

// ==================================================================== abrir e fechar
void Dialog::open (const String& t, const String& b, std::vector<Choice> c, float w)
{
    heading = t; body = b; choices = std::move (c); width = w;
    warning.clear();
    accept = nullptr;
    hover = -1;
    kind = Kind::Message;
    ++serial;
    if (editor != nullptr)
    {
        // quem abre esta janela pode ser o proprio campo da anterior: ele so e destruido depois que o evento dele termina
        editor->setVisible (false);
        juce::MessageManager::callAsync ([old = std::shared_ptr<juce::TextEditor> (std::move (editor))] {});
    }
}

void Dialog::layout()
{
    const float extra = (kind == Kind::About ? kAboutTop : 0.0f) + (editor != nullptr ? kFieldHeight + 18.0f : 0.0f);
    const float height = kTitleHeight + 15.0f + extra + textHeight() + 16.0f + kButtonHeight + 13.0f;
    plate = Rect (std::round (width), std::round (juce::jmin (height, (float) kHeight - 16.0f)));
    plate = plate.withPosition (std::round (0.5f * ((float) kWidth - plate.getWidth())), std::round (0.5f * ((float) kHeight - plate.getHeight())));
    if (editor != nullptr)
        editor->setBounds (Rect (plate.getX() + kMargin, buttonArea (0).getY() - 32.0f, plate.getWidth() - 2 * kMargin, kFieldHeight).toNearestInt());
    setVisible (true);
    if (onOpenOrClose) onOpenOrClose();
    toFront (true);
    repaint();
}

float Dialog::textHeight() const
{
    juce::Image dummy (juce::Image::ARGB, 1, 1, true);
    Graphics g (dummy);
    return body.isEmpty() ? 0.0f : paragraph (g, body, Rect (plate.getX(), 0, width - 2 * kMargin, 0), kCap, kLine, {}, Face::Ui, false) + 5.0f;
}

void Dialog::message (const String& t, const String& b)
{
    open (t, b, { { "OK", {} } }, b.length() > 260 ? 440.0f : 380.0f);
    layout();
}

void Dialog::ask (const String& t, const String& b, std::vector<Choice> c)
{
    open (t, b, std::move (c), 380.0f);
    layout();
}

void Dialog::type (const String& t, const String& b, const String& initial, const String& confirmCaption, std::function<String (const String&)> onAccept)
{
    open (t, b, { { confirmCaption, {} }, { say ("Cancelar", "Cancel"), {} } }, 380.0f);
    accept = std::move (onAccept);
    editor = std::make_unique<juce::TextEditor>();
    editor->setFont (font (Face::Ui, 6.8f));
    editor->setIndents (6, 3);
    editor->setText (initial, false);
    editor->setSelectAllWhenFocused (true);
    editor->onReturnKey = [this] { confirm(); };
    editor->onEscapeKey = [this] { close(); };
    editor->onTextChange = [this] { if (warning.isNotEmpty()) { warning.clear(); repaint(); } };
    addAndMakeVisible (*editor);
    layout();
    editor->grabKeyboardFocus();
}

void Dialog::about (std::vector<Choice> c)
{
    open ("ES3 " JucePlugin_VersionString, aboutText(), std::move (c), 452.0f);
    kind = Kind::About;
    layout();
}

void Dialog::close()
{
    setVisible (false);
    if (onOpenOrClose) onOpenOrClose();
    // o campo pode ser quem chamou: so desaparece depois que o proprio evento termina
    juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Dialog> (this)] { if (safe != nullptr && ! safe->isVisible()) safe->editor.reset(); });
}

void Dialog::confirm()
{
    if (accept == nullptr || editor == nullptr) { press (0); return; }
    const auto ask = accept;                               // a resposta pode abrir outra janela no lugar desta
    const int before = serial;
    const auto problem = ask (editor->getText().trim());
    if (problem.isNotEmpty()) { warning = problem; repaint(); }
    else if (serial == before) close();
}

void Dialog::press (int button)
{
    if (! juce::isPositiveAndBelow (button, (int) choices.size())) return;
    if (accept != nullptr && button == 0) { confirm(); return; }
    const auto action = choices[(size_t) button].action;
    close();
    if (action) action();
}

// ==================================================================== mouse e teclado
Rect Dialog::buttonArea (int i) const
{
    const float w = choices.size() > 2 ? 96.0f : 84.0f, gap = 10.0f, total = (float) choices.size() * w + (float) (choices.size() - 1) * gap;
    return { std::round (plate.getCentreX() - 0.5f * total + (float) i * (w + gap)), plate.getBottom() - 13.0f - kButtonHeight, w, kButtonHeight };
}

int Dialog::buttonAt (Point p) const
{
    for (int i = 0; i < (int) choices.size(); ++i) if (buttonArea (i).contains (p)) return i;
    return -1;
}

void Dialog::mouseDown (const juce::MouseEvent& e)
{
    if (const int b = buttonAt (e.position); b >= 0) press (b);
    else if (! plate.contains (e.position) && choices.size() == 1) close();      // um aviso simples tambem fecha com um clique fora
}

void Dialog::mouseMove (const juce::MouseEvent& e)
{
    const int now = buttonAt (e.position);
    if (now != hover) { hover = now; repaint(); }
}

bool Dialog::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { close(); return true; }
    if (k == juce::KeyPress::returnKey) { confirm(); return true; }
    return false;
}

// ==================================================================== desenho
void Dialog::paint (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    g.fillAll (juce::Colours::black.withAlpha (darkSkin() ? 0.55f : 0.42f));
    raisedPlate (g, plate, 7.0f);

    // ---- tarja do titulo, da cor dos mostradores
    const auto r = px (plate).reduced (2.0f * one);
    {
        Graphics::ScopedSaveState state (g);
        juce::Path shape;
        shape.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), kTitleHeight, 5.0f, 5.0f, true, true, false, false);
        g.setGradientFill (juce::ColourGradient (Colour (0xff021b27), 0, r.getY(), Colour (0xff043044), 0, r.getY() + kTitleHeight, false));
        g.fillPath (shape);
        g.setColour (Colour (0xff1c7f9a));
        g.fillRect (px (Rect (r.getX(), r.getY() + kTitleHeight - one, r.getWidth(), one)));
    }
    discLogo (g, { r.getX() + 15.0f, r.getY() + 0.5f * kTitleHeight }, 7.5f);
    text (g, heading, { r.getX() + 29.0f, r.getY() + 0.5f * kTitleHeight }, 7.8f, Colour (0xff9be04a), Face::UiBold, Align::Left, 0.0f, r.getWidth() - 40.0f);

    float y = r.getY() + kTitleHeight + 13.0f;
    if (kind == Kind::About)
    {
        const auto strong = ink (0xff10262f), soft = ink (0xff3c5661);
        discLogo (g, { plate.getX() + kMargin + 22.0f, y + 23.0f }, 22.0f);
        const float x = plate.getX() + kMargin + 58.0f;
        text (g, "Peter Afton", { x, y + 12.0f }, 9.4f, strong, Face::UiBold, Align::Left);
        text (g, say ("criador geral", "creator"), { x + 104.0f, y + 12.6f }, 6.8f, soft, Face::Ui, Align::Left);
        text (g, "Adriel Gibran", { x, y + 34.0f }, 9.4f, strong, Face::UiBold, Align::Left);
        text (g, say ("programador e co-criador", "programmer and co-creator"), { x + 104.0f, y + 34.6f }, 6.8f, soft, Face::Ui, Align::Left);
        g.setColour (metal (0xff7598a4));
        g.fillRect (px (Rect (plate.getX() + kMargin, y + 52.0f, plate.getWidth() - 2 * kMargin, one)));
        y += kAboutTop;
    }
    paragraph (g, body, { plate.getX() + kMargin, y, plate.getWidth() - 2 * kMargin, 0 }, kCap, kLine, ink (0xff10262f));

    if (editor != nullptr)
    {
        lcd (g, editor->getBounds().toFloat());
        if (warning.isNotEmpty())
            text (g, warning, { plate.getX() + kMargin, editor->getBottom() + 8.0f }, 6.0f, darkSkin() ? Colour (0xffffa63d) : Colour (0xffa33a00), Face::UiBold, Align::Left, 0.0f, plate.getWidth() - 2 * kMargin);
    }
    for (int i = 0; i < (int) choices.size(); ++i) bevelButton (g, buttonArea (i), choices[(size_t) i].caption, i == hover);
}

} // namespace ui
