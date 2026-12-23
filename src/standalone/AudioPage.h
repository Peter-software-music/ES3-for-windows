// "Audio e MIDI" do programa independente: por onde o som sai, com que taxa e buffer, e quais teclados o ES3 ouve.
#pragma once

#include "AudioModes.h"
#include "ui/Controls.h"

namespace standalone
{

class AudioPage final : public juce::Component,
                        private juce::ChangeListener,
                        private juce::Timer
{
public:
    // saved e chamada depois de cada mudanca que deu certo
    AudioPage (ui::Services&, juce::AudioDeviceManager&, std::function<void()> saved);
    ~AudioPage() override;

    void open();
    void close();

    enum Button { Type, Output, Rate, Size, Test, Driver, Close, kButtons };
    ui::Rect areaOf (Button) const;                         // vazia quando o botao nao aparece
    ui::Rect keyboardArea (int) const;
    void click (Button);
    void toggleKeyboard (int);
    const juce::Array<juce::MidiDeviceInfo>& keyboards() const  { return inputs; }
    const String& notice() const                                { return problem; }
    String valueOf (Button) const;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override           { if (hover != -1) { hover = -1; repaint(); } }
    bool keyPressed (const juce::KeyPress&) override;
    void visibilityChanged() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void menu (Button, std::vector<std::pair<String, String>> rows, int current, std::function<String (int)> choose);
    String statusLine() const;
    int buttonAt (ui::Point) const;                         // os teclados vem depois dos botoes
    void showDriver();

    ui::Services& services;
    juce::AudioDeviceManager& manager;
    std::function<void()> onSaved;
    Choices choices { manager };
    juce::Array<juce::MidiDeviceInfo> inputs;
    String problem, status;
    int hover = -1;
};

} // namespace standalone
