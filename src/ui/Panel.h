// O painel completo de 700 x 514: fundo guardado em imagem, controles por cima, a barra superior, a pagina de ajustes e
// as janelas desenhadas dentro dele. Um relogio acompanha o som e move o que esta em movimento.
#pragma once

#include "Advanced.h"
#include "Commands.h"
#include "Dialog.h"
#include "FilterDisc.h"
#include "Header.h"
#include "Look.h"
#include "VectorRouter.h"
#include "plugin/UserFolder.h"

namespace ui
{

class Panel final : public juce::Component,
                    public juce::FileDragAndDropTarget,
                    public Services,
                    private juce::Timer
{
public:
    // chamada quando o usuario escolhe um tamanho no menu ou na pagina avancada
    using ScaleRequest = std::function<void (float)>;

    Panel (ES3Processor&, ScaleRequest);
    ~Panel() override;

    void setAdvancedVisible (bool);
    bool advancedVisible() const              { return advanced->isVisible(); }
    void setRouterPage (bool);
    void refreshNow();                        // tudo em dia e parado na posicao final: ao abrir a janela e nos testes
    void tick (double seconds);               // um passo do relogio; devolve o controle logo

    // ---- presets, soundbanks e Digiwaves arrastados para a janela
    bool isInterestedInFileDrag (const juce::StringArray& paths) override   { return Commands::accepts (paths); }
    void fileDragEnter (const juce::StringArray&, int, int) override        { dropHint.setVisible (true); dropHint.toFront (false); }
    void fileDragExit (const juce::StringArray&) override                   { dropHint.setVisible (false); }
    void filesDropped (const juce::StringArray&, int, int) override;

    // ---- Services
    void showTag (Point anchor, const String&) override;
    void hideTag() override;
    void typeText (Rect area, const String& initial, std::function<bool (const String&)> accept) override;
    void showMenu (juce::PopupMenu&, const juce::PopupMenu::Options&, std::function<void (int)> chosen) override;
    juce::PopupMenu hostMenu (int param) override;
    void message (const String& title, const String& text) override;
    void requestScale (float s) override      { if (scaleRequest) scaleRequest (s); }
    Commands& commands() override             { return actions; }
    Dialog& dialog() override                 { return window; }

    juce::TextEditor* openTextEditor() const  { return editor.get(); }
    int tipShown() const                      { return tipView.key(); }
    float filterAngle() const                 { return discAngle; }
    AdvancedPage& advancedPage()              { return *advanced; }
    Header& topBar()                          { return *header; }

    // Usados pelos testes automaticos: o menu e entregue no lugar de aparecer, e cada aviso e contado.
    std::function<void (const juce::PopupMenu&, std::function<void (int)>)> onMenu;
    std::function<void (const String&, const String&)> onMessage;
    std::function<Point()> mousePosition;                       // no lugar do mouse de verdade

private:
    template <typename T, typename... Args> T* add (Args&&... args);
    template <typename T, typename... Args> void addToDisc (Args&&... args);
    void timerCallback() override             { tick (juce::Time::getMillisecondCounterHiRes() * 0.001); }
    bool animate (double seconds, bool instantly);
    void settingsChanged();
    void foldersChanged();
    void updateTip (double seconds);
    int tipKeyAt (Point) const;
    String tipValue (int key) const;

    class TagView final : public juce::Component
    {
    public:
        TagView() { setInterceptsMouseClicks (false, false); setVisible (false); }
        void show (Point anchor, const String&);
        void paint (Graphics&) override;
    private:
        String shown;
    };
    class DropHint final : public juce::Component
    {
    public:
        DropHint() { setInterceptsMouseClicks (false, false); setVisible (false); }
        void paint (Graphics&) override;
    };

    DrawingCache drawings;                                      // letras e pecas: ficam na memoria enquanto houver um painel aberto
    juce::SharedResourcePointer<FolderWatcher> watcher;
    Look lookAndFeel;
    ScaleRequest scaleRequest;
    Commands actions { *this };

    Background background;
    FilterPlate plate;
    std::vector<std::unique_ptr<Control>> controls;
    std::vector<DiscPiece*> discPieces;                         // o que gira com o circulo dos filtros
    std::unique_ptr<VectorPage> vector;
    std::unique_ptr<RouterPage> router;
    std::unique_ptr<Header> header;
    std::unique_ptr<AdvancedPage> advanced;
    TagView tagView;
    TipView tipView;
    Dialog window;
    DropHint dropHint;
    std::unique_ptr<juce::TextEditor> editor;

    Motion turning;
    float discAngle = 0.0f;
    int settingsSeen = 0, presetsSeen = 0, wavesSeen = 0;
    double clock = juce::Time::getMillisecondCounterHiRes() * 0.001;        // do ultimo passo
    double tagUntil = 0.0;                                      // 0 = nao vai sumir sozinha
    Point mouseSeen { -1.0f, -1.0f };
    double mouseStill = 0.0;                                    // desde quando o mouse esta parado
    bool tipDone = false;                                       // ja mostrou (ou nao deve mostrar) neste lugar
    int menusOpen = 0;
};

} // namespace ui
