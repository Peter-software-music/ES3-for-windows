// O programa independente: o ES3 ligado na placa de som e nos teclados MIDI, e a janela em que ele aparece.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "AudioPage.h"
#include "plugin/PluginProcessor.h"
#include "ui/Editor.h"

namespace standalone
{

// A placa de som, os teclados e o ES3. Tudo o que o usuario escolhe fica em "settings", nos mesmos campos das versoes anteriores.
class Host final
{
public:
    explicit Host (juce::PropertySet* settings, std::unique_ptr<juce::AudioDeviceManager> = std::make_unique<Devices>());
    ~Host();

    ES3Processor& processor()            { return *plugin; }
    juce::AudioDeviceManager& devices()  { return *manager; }
    juce::PropertySet* settings()        { return properties; }
    void saveAudio();
    void saveSound();

private:
    void welcome();                                         // um teclado que nunca apareceu aqui comeca ligado

    juce::PropertySet* properties;
    std::unique_ptr<ES3Processor> plugin;
    std::unique_ptr<juce::AudioDeviceManager> manager;
    juce::AudioProcessorPlayer player;
    juce::MidiDeviceListConnection plugged;
};

class WindowLook final : public juce::LookAndFeel_V4
{
public:
    void drawDocumentWindowTitleBar (juce::DocumentWindow&, juce::Graphics&, int w, int h, int, int, const juce::Image*, bool) override;
    juce::Button* createDocumentWindowButton (int type) override;
    void positionDocumentWindowButtons (juce::DocumentWindow&, int x, int y, int w, int h, juce::Button* minimise, juce::Button* maximise, juce::Button* close, bool) override;
    void fillResizableWindowBackground (juce::Graphics&, int w, int h, const juce::BorderSize<int>&, juce::ResizableWindow&) override;
    void drawResizableWindowBorder (juce::Graphics&, int, int, const juce::BorderSize<int>&, juce::ResizableWindow&) override {}
};

class Window final : public juce::DocumentWindow,
                     private juce::Timer
{
public:
    explicit Window (Host&);
    ~Window() override;

    void openAudio();
    AudioPage& audioPage()       { return *audio; }
    ES3Editor& editor()          { return *view; }
    juce::Button& audioButton()  { return button; }

    void closeButtonPressed() override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    class AudioButton final : public juce::Button           // abre a pagina; avisa quando nao ha saida de som
    {
    public:
        AudioButton() : Button ("Audio") { setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
        int width() const;
        void paintButton (juce::Graphics&, bool over, bool down) override;
        bool silent = false;
    };
    // A borda da janela segue as mesmas proporcoes do painel.
    class Limits final : public juce::BorderedComponentBoundsConstrainer
    {
    public:
        explicit Limits (Window& w) : window (w) {}
        juce::ComponentBoundsConstrainer* getWrappedConstrainer() const override { return window.view != nullptr ? window.view->getConstrainer() : nullptr; }
        juce::BorderSize<int> getAdditionalBorder() const override;
    private:
        Window& window;
    };

    void timerCallback() override;
    juce::Rectangle<int> firstPlace() const;

    Host& host;
    ui::DrawingCache drawings;                              // as letras da barra existem antes e depois do painel
    WindowLook windowLook;
    juce::SharedResourcePointer<Settings> preferences;
    int preferencesSeen = -1;
    AudioButton button;
    ES3Editor* view = nullptr;                              // pertence a janela
    AudioPage* audio = nullptr;                             // pertence ao painel
    Limits limits { *this };
};

} // namespace standalone
