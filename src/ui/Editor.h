// Janela do plugin: aplica a escala ao painel de 700 x 514 e, no standalone, mostra um teclado.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Panel.h"

class ES3Editor final : public juce::AudioProcessorEditor,
                        private juce::MidiKeyboardState::Listener
{
public:
    explicit ES3Editor (ES3Processor&);
    ~ES3Editor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;
    void parentHierarchyChanged() override;

    ui::Panel& getPanel() { return *panel; }

private:
    void handleNoteOn (juce::MidiKeyboardState*, int, int note, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState*, int, int note, float) override;
    void applyScale (float);
    int baseHeight() const { return ui::kHeight + (keyboard != nullptr ? kKeyboardHeight : 0); }

    static constexpr int kKeyboardHeight = 52;

    ES3Processor& processor;
    ui::ClassicLook look;
    std::unique_ptr<ui::Panel> panel;
    juce::MidiKeyboardState keys;
    std::unique_ptr<juce::MidiKeyboardComponent> keyboard;      // so no standalone
    juce::TooltipWindow tips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ES3Editor)
};
