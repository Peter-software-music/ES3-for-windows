#include "Editor.h"

ES3Editor::ES3Editor (ES3Processor& p) : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&look);
    setOpaque (true);
    panel = std::make_unique<ui::Panel> (p, [this] (float s) { applyScale (s); });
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

    auto scale = processor.uiState().scale;
    if (scale <= 0.0f)                                       // primeira abertura: tamanho confortavel para a tela
    {
        scale = 1.0f;
        if (const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (1.0f, 2.0f, std::floor (0.72f * (float) d->userBounds.getHeight() / (float) ui::kHeight * 4.0f) / 4.0f);
    }

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) ui::kWidth / baseHeight());
    getConstrainer()->setSizeLimits (ui::kWidth / 2, baseHeight() / 2, ui::kWidth * 4, baseHeight() * 4);
    applyScale (scale);
}

ES3Editor::~ES3Editor()
{
    keys.removeListener (this);
    keyboard.reset();
    panel.reset();
    setLookAndFeel (nullptr);
}

// O botao "Options" da janela do standalone pertence ao JUCE e nao passa pela traducao.
void ES3Editor::parentHierarchyChanged()
{
    if (keyboard == nullptr) return;
    if (auto* window = getTopLevelComponent(); window != this)
        for (auto* c : window->getChildren())
            if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && b->getButtonText() == "Options")
                b->setButtonText (ui::utf8 ("Opções"));
}

void ES3Editor::applyScale (float s) { setSize (juce::roundToInt ((float) ui::kWidth * s), juce::roundToInt ((float) baseHeight() * s)); }

void ES3Editor::resized()
{
    if (panel == nullptr || getWidth() <= 0) return;
    const float scale = (float) getWidth() / (float) ui::kWidth;
    panel->setTransform (juce::AffineTransform::scale (scale));
    if (keyboard != nullptr)
    {
        keyboard->setBounds (0, ui::kHeight, ui::kWidth, kKeyboardHeight);
        keyboard->setTransform (juce::AffineTransform::scale (scale));
    }
    auto state = processor.uiState();
    state.scale = scale;
    processor.setUiState (state);
}

void ES3Editor::handleNoteOn (juce::MidiKeyboardState*, int, int note, float velocity)
{
    processor.queueMidi (0x90, (juce::uint8) note, (juce::uint8) juce::jlimit (1, 127, juce::roundToInt (velocity * 127.0f)));
}

void ES3Editor::handleNoteOff (juce::MidiKeyboardState*, int, int note, float) { processor.queueMidi (0x80, (juce::uint8) note, 0); }
