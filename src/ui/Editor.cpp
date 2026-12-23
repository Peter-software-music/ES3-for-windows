#include "Editor.h"

ES3Editor::ES3Editor (ES3Processor& p) : AudioProcessorEditor (p), processor (p)
{
    setOpaque (true);
    panel = std::make_unique<ui::Panel> (p, [this] (float s) { applyScale (s); rememberScale(); });
    addAndMakeVisible (*panel);

    if (juce::JUCEApplicationBase::isStandaloneApp())
    {
        keyboard = std::make_unique<juce::MidiKeyboardComponent> (keys, juce::MidiKeyboardComponent::horizontalKeyboard);
        keyboard->setAvailableRange (24, 107);
        keyboard->setOctaveForMiddleC (3);                   // C3 = nota 60, como no Logic
        keyboard->setKeyWidth (700.0f / 49.0f);
        addAndMakeVisible (*keyboard);
        keyboard->setWantsKeyboardFocus (true);              // as teclas A, W, S, E, D... do computador tambem tocam
        keys.addListener (this);
    }

    // primeira abertura: o ultimo tamanho escolhido, ou um confortavel para a tela
    auto scale = processor.uiState().scale;
    if (scale <= 0.0f) scale = panel->prefs.scale;
    if (scale <= 0.0f)
    {
        scale = 1.0f;
        if (const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (1.0f, 2.0f, std::floor (0.72f * (float) d->userBounds.getHeight() / (float) ui::kHeight * 4.0f) / 4.0f);
    }

    // no programa independente, a janela inteira, com a barra de titulo e o teclado, precisa caber na tela
    if (const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay(); d != nullptr && keyboard != nullptr)
    {
        const float fits = juce::jmin ((float) (d->userBounds.getHeight() - 36) / (float) baseHeight(), (float) (d->userBounds.getWidth() - 10) / (float) ui::kWidth);
        scale = juce::jmax (0.5f, juce::jmin (scale, std::floor (20.0f * fits) / 20.0f));
    }

    setResizable (true, true);
    layoutChanged();
    applyScale (scale);
    panel->onLayout = [this] { const float now = (float) getWidth() / (float) ui::kWidth; layoutChanged(); applyScale (now); };
    if (auto* corner = resizableCorner.get()) corner->setLookAndFeel (&panel->getLookAndFeel());
    opened = true;
}

ES3Editor::~ES3Editor()
{
    if (sizeChanged) rememberScale();                        // o canto da janela foi arrastado
    if (auto* corner = resizableCorner.get()) corner->setLookAndFeel (nullptr);
    keys.removeListener (this);
    keyboard.reset();
    panel.reset();
}

// O botao "Options" da janela do programa independente pertence ao JUCE e nao passa pela traducao.
void ES3Editor::translateOptions()
{
    if (keyboard == nullptr) return;
    if (auto* window = getTopLevelComponent(); window != this)
        for (auto* c : window->getChildren())
            if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && (b->getButtonText() == "Options" || b->getButtonText() == utf8 ("Opções")))
                b->setButtonText (say ("Opções", "Options"));
}

void ES3Editor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff26343c));                   // so aparece na fracao de pixel que a escala pode deixar na borda
    translateOptions();
}

void ES3Editor::layoutChanged()
{
    getConstrainer()->setSizeLimits (ui::kWidth / 2, baseHeight() / 2, ui::kWidth * 4, baseHeight() * 4);
    getConstrainer()->setFixedAspectRatio ((double) ui::kWidth / baseHeight());
}

void ES3Editor::applyScale (float s)
{
    setSize (juce::roundToInt ((float) ui::kWidth * s), juce::roundToInt ((float) baseHeight() * s));
}

// O tamanho escolhido vale para as proximas janelas. Um projeto que abre no tamanho dele nao muda esta escolha.
void ES3Editor::rememberScale()
{
    panel->settings->change ([s = (float) getWidth() / (float) ui::kWidth] (Settings::Values& v) { v.scale = s; });
    sizeChanged = false;
}

void ES3Editor::resized()
{
    if (panel == nullptr || getWidth() <= 0) return;
    sizeChanged = opened;
    auto state = processor.uiState();
    state.scale = (float) getWidth() / (float) ui::kWidth;
    processor.setUiState (state);
    place();
}

// O painel comeca sempre em um pixel inteiro da tela. No programa independente, com a tela do Windows em 125% ou 150%, a
// barra de titulo pode terminar no meio de um pixel, e tudo ficaria borrado.
void ES3Editor::place()
{
    if (panel == nullptr || getWidth() <= 0) return;
    const float scale = (float) getWidth() / (float) ui::kWidth;
    juce::Point<float> nudge;
    if (auto* peer = getPeer())
    {
        const float k = (float) peer->getPlatformScaleFactor() * getDesktopScaleFactor();
        const auto at = peer->getComponent().getLocalPoint (this, juce::Point<float>()) * k;
        nudge = (at.roundToInt().toFloat() - at) / k;
    }
    const auto transform = juce::AffineTransform::scale (scale).translated (nudge);
    panel->setTransform (transform);
    if (keyboard != nullptr)
    {
        keyboard->setBounds (0, panel->getHeight(), ui::kWidth, kKeyboardHeight);
        keyboard->setTransform (transform);
    }
}

void ES3Editor::handleNoteOn (juce::MidiKeyboardState*, int, int note, float velocity)
{
    processor.queueMidi (0x90, (juce::uint8) note, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (velocity * 127.0f)));
}

void ES3Editor::handleNoteOff (juce::MidiKeyboardState*, int, int note, float) { processor.queueMidi (0x80, (juce::uint8) note, 0); }
