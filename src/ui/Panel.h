// O painel completo de 700 x 514: fundo guardado em imagem, controles por cima, a barra superior, a pagina de ajustes e
// as janelas desenhadas dentro dele. Um relogio acompanha o som e move o que esta em movimento.
#pragma once

#include "Advanced.h"
#include "Commands.h"
#include "Dialog.h"
#include "Faces.h"
#include "FilterDisc.h"
#include "Header.h"
#include "Help.h"
#include "Look.h"
#include "Report.h"
#include "Strip.h"
#include "VectorRouter.h"
#include "Welcome.h"
#include "plugin/UpdateNotice.h"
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

    // "Macro only": so a barra superior e a faixa dos macros. A pagina avancada e as janelas pedem o painel inteiro de volta
    // enquanto estao abertas. A altura e a do proprio componente; onLayout avisa quando ela muda.
    std::function<void()> onLayout;
    bool isCompact() const                    { return compact; }

    // Uma pagina por cima do painel, so do programa independente: a de audio e MIDI
    void setOverlay (std::unique_ptr<juce::Component>);

    // ---- presets, soundbanks e Digiwaves arrastados para a janela
    bool isInterestedInFileDrag (const juce::StringArray& paths) override   { return Commands::accepts (paths); }
    void fileDragEnter (const juce::StringArray&, int, int) override        { dropHint.setVisible (true); dropHint.toFront (false); }
    void fileDragExit (const juce::StringArray&) override                   { dropHint.setVisible (false); }
    void filesDropped (const juce::StringArray&, int, int) override;

    // ---- Services
    void showValue (Rect control, std::vector<Reading>) override;
    void hideValue (double afterSeconds) override;
    void typeText (Rect area, const String& initial, std::function<bool (const String&)> accept) override;
    void showMenu (juce::PopupMenu&, const juce::PopupMenu::Options&, std::function<void (int)> chosen) override;
    int menuRows() const override;
    juce::PopupMenu hostMenu (int param) override;
    void message (const String& title, const String& text) override;
    void showHelp (bool terms) override;
    void showReport() override;
    void requestScale (float s) override      { if (scaleRequest) scaleRequest (juce::jlimit (0.5f, 4.0f, s)); }
    void stripChanged() override;
    Commands& commands() override             { return actions; }
    Dialog& dialog() override                 { return window; }

    juce::TextEditor* openTextEditor() const  { return editor.get(); }
    int tipShown() const                      { return tipView.key(); }
    std::vector<Reading> valueShown() const   { return valueView.isVisible() ? valueView.readings() : std::vector<Reading>(); }
    juce::Rectangle<int> valueBounds() const  { return valueView.getBounds(); }
    float filterAngle() const                 { return discAngle; }
    AdvancedPage& advancedPage()              { return *advanced; }
    HelpPage& helpPage()                      { return help; }
    ReportPage& reportPage()                  { return report; }
    WelcomePage& welcomePage()                { return welcome; }
    FacePanel& facePanel()                    { return face; }
    Header& topBar()                          { return *header; }

    // Usados pelos testes automaticos: o menu e entregue no lugar de aparecer, e cada aviso e contado.
    std::function<void (const juce::PopupMenu&, std::function<void (int)>)> onMenu;
    std::function<void (const String&, const String&)> onMessage;
    std::function<Point()> mousePosition;                       // no lugar do mouse de verdade
    std::function<bool (int)> keyDown;                          // no lugar do teclado do computador

private:
    template <typename T, typename... Args> T* add (Args&&... args);
    template <typename T, typename... Args> void addToDisc (Args&&... args);
    void timerCallback() override             { tick (juce::Time::getMillisecondCounterHiRes() * 0.001); }
    bool animate (double seconds, bool instantly);
    void settingsChanged();
    void foldersChanged();
    void arrange();                                             // o painel inteiro ou so a barra e a faixa dos macros
    void learn();
    void announceUpdate();
    void leaveWelcome (WelcomePage::Next);
    void listen (double seconds);                               // nomes digitados no teclado do computador
    void chooseFace();
    void setPanelChoice (ES3Processor::PanelChoice);
    Header::Extra extra() const;
    bool covered() const                      { return window.isOpen() || welcome.isVisible() || report.isVisible() || (overlay != nullptr && overlay->isVisible()); }
    void updateTip (double seconds);
    const TipSource* tipSourceAt (Point) const;
    int tipKeyAt (Point) const;
    String tipValue (int key) const;

    class ValueView final : public juce::Component              // o nome e o valor do que esta sendo mexido
    {
    public:
        ValueView() { setInterceptsMouseClicks (false, false); setVisible (false); }
        void show (Rect control, std::vector<Reading>);
        const std::vector<Reading>& readings() const { return shown; }
        void paint (Graphics&) override;
    private:
        std::vector<Reading> shown;
        Rect place;
        float width = 0.0f;
    };
    class DropHint final : public juce::Component
    {
    public:
        DropHint() { setInterceptsMouseClicks (false, false); setVisible (false); }
        void paint (Graphics&) override;
    };

    DrawingCache drawings;                                      // letras e pecas: ficam na memoria enquanto houver um painel aberto
    juce::SharedResourcePointer<FolderWatcher> watcher;
    juce::SharedResourcePointer<UpdateNotice> updates;
    double nextLook = 0.0;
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
    HelpPage help { [this] { help.setVisible (false); arrange(); } };
    ReportPage report { *this, [this] { report.setVisible (false); arrange(); } };
    WelcomePage welcome { *this, [this] (WelcomePage::Next next) { leaveWelcome (next); } };
    FacePanel face { *this };
    StripPlate strip;
    std::vector<Control*> macroControls, midiControls;          // o que a faixa de baixo mostra em cada modo
    StripButtons* stripButtons = nullptr;
    bool compact = false;
    ValueView valueView;
    TipView tipView;
    std::unique_ptr<juce::Component> overlay;
    Dialog window;
    DropHint dropHint;
    std::unique_ptr<juce::TextEditor> editor;

    Motion turning;
    float discAngle = 0.0f;
    int settingsSeen = 0, presetsSeen = 0, wavesSeen = 0;
    double clock = juce::Time::getMillisecondCounterHiRes() * 0.001;        // do ultimo passo
    double valueUntil = 0.0;                                    // 0 = nao vai sumir sozinho
    Point mouseSeen { -1.0f, -1.0f };
    double mouseStill = 0.0;                                    // desde quando o mouse esta parado
    double tipWarm = 0.0;                                       // ate aqui, a dica do proximo controle aparece na hora
    int tipRefused = tip::None;                                 // o controle em uso: quem ja esta mexendo nele nao precisa da dica
    int menusOpen = 0;

    String typed;                                               // as ultimas letras
    double typedAt = 0.0;
    std::array<bool, 10> pressed {};
    es3::Synth called = es3::Synth::Es3;                        // de quem e o painel, se o preset em uso for dele
    bool hasFace = false;                                       // o preset em uso tem um painel proprio, a mostra ou nao
};

} // namespace ui
