// O painel completo de 700 x 514: fundo desenhado uma unica vez, controles por cima, cabecalho no
// estilo do Logic e a pagina de ajustes avancados.
#pragma once

#include "Controls.h"

namespace ui
{

// Metal, faixas, visores, textos fixos e trilhos. Fica guardado em imagem ate o tamanho mudar.
class Background final : public juce::Component
{
public:
    Background() { setInterceptsMouseClicks (false, false); setOpaque (true); setBufferedToImage (true); }
    void paint (Graphics&) override;
private:
    void paintUpperMetal (Graphics&);
    void paintOscillators (Graphics&);
    void paintFilters (Graphics&);
    void paintOutput (Graphics&);
    void paintLower (Graphics&);
};

class AdvancedPage;

class Panel final : public juce::Component,
                    public juce::FileDragAndDropTarget,
                    public Services,
                    private juce::Timer
{
public:
    // chamado quando o usuario escolhe um tamanho no menu ou na pagina avancada
    using ScaleRequest = std::function<void (float)>;

    Panel (ES3Processor&, ScaleRequest);
    ~Panel() override;

    void resized() override;
    void setAdvancedVisible (bool);
    bool advancedVisible() const;
    void setRouterPage (bool);
    void refreshNow();                            // usado pelos testes e ao abrir a janela

    // ---- arquivos .es3 e .pst (ou pastas com .pst) arrastados para a janela, ou escolhidos nos menus
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void openPresets (const juce::Array<juce::File>&);

    // ---- Services
    void showTag (Point anchor, const String&) override;
    void hideTag() override;
    void typeText (Rect area, const String& initial, std::function<bool (const String&)> accept) override;
    void showMenu (juce::PopupMenu&, const juce::PopupMenu::Options&, std::function<void (int)> chosen) override;
    juce::PopupMenu hostMenu (int param) override;

    void requestScale (float s) { if (scaleRequest) scaleRequest (s); }
    void message (const String& title, const String& text);
    juce::TextEditor* openTextEditor() const { return editor.get(); }

    // Usados pelos testes automaticos no lugar das janelas de menu e de aviso.
    std::function<void (const juce::PopupMenu&, std::function<void (int)>)> onMenu;
    std::function<void (const String&, const String&)> onMessage;

private:
    template <typename T, typename... Args> T* add (Args&&... args);
    void timerCallback() override;

    ScaleRequest scaleRequest;
    Background background;
    std::vector<std::unique_ptr<Control>> controls;
    std::unique_ptr<juce::Component> header, tagView, router, vector;
    std::unique_ptr<AdvancedPage> advanced;
    std::unique_ptr<juce::TextEditor> editor;
    int tagTicks = 0;
};

} // namespace ui
