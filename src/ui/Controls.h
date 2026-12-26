// Controles do painel. Cada um conhece os parametros que altera, desenha-se em coordenadas do painel
// original e trata mouse, roda, duplo clique (valor padrao) e botao direito (menu de contexto).
#pragma once

#include "Layout.h"
#include "Tips.h"
#include "plugin/PluginProcessor.h"

namespace ui
{

class Commands;
class Dialog;

// O que os controles pedem ao painel que os contem.
class Services
{
public:
    explicit Services (ES3Processor& p) : processor (p), prefs (settings->get()) {}
    virtual ~Services() = default;

    // O valor do que esta sendo mexido, em uma janelinha parada logo abaixo do controle.
    struct Reading { String name, value; };
    virtual void showValue (Rect control, std::vector<Reading>) = 0;
    virtual void hideValue (double afterSeconds = 0.45) = 0;
    virtual void typeText (Rect area, const String& initial, std::function<bool (const String&)> accept) = 0;
    virtual void showMenu (juce::PopupMenu&, const juce::PopupMenu::Options&, std::function<void (int)> chosen) = 0;
    virtual juce::PopupMenu hostMenu (int param) = 0;                   // opcoes de automacao oferecidas pelo host
    virtual int menuRows() const = 0;                                   // quantas linhas de um menu cabem na altura da tela
    virtual void message (const String& title, const String& text) = 0;
    virtual void showHelp (bool terms = false) = 0;                     // o manual ou os termos de uso
    virtual void showReport() = 0;                                      // a pagina de relatar um problema
    virtual void requestScale (float) = 0;                              // tamanho da janela
    virtual void stripChanged() = 0;                                    // Macro, MIDI ou "Macro only"
    virtual Commands& commands() = 0;
    virtual Dialog& dialog() = 0;

    ES3Processor& processor;
    juce::SharedResourcePointer<Settings> settings;
    Settings::Values prefs;                                             // copia mantida em dia pelo painel
    int learning = -1;                                                  // Ctrl A a F esperando um controle MIDI se mover
    std::function<String()> audioSystem;                                // so no programa independente: o sistema de som e a placa em uso
    std::function<void()> callAttention;                                // so no programa independente: a janela pode estar atras das outras
};

// Movimento de duracao fixa entre duas posicoes: 0 (desligado) e 1 (ligado).
class Motion
{
public:
    bool step (bool on, double now, float seconds);                     // verdadeiro se a posicao mudou
    float position() const { return phase * phase * phase * (phase * (phase * 6.0f - 15.0f) + 10.0f); }      // parte e chega devagar
private:
    float phase = 0.0f;
    double last = 0.0;
};

// A opcao "Banda" do menu da ressonancia: o formato de cada filtro (parametro "band"). A escolha volta com kBandItem + formato.
constexpr int kBandItem = 40;
void addBandMenu (juce::PopupMenu&, int current);

class Control : public juce::Component,
                public TipSource
{
public:
    Control (Services&, Rect area);
    void paint (Graphics&) final;
    virtual void refresh();                                             // chamada pelo relogio do painel; redesenha se algo mudou
    virtual bool animate (double /*now*/, bool /*instantly*/) { return false; }        // verdadeiro enquanto houver movimento
    int tipAt (Point) const override { return tip::None; }
    Rect tipArea (Point) const override { return getBounds().toFloat(); }

    // A faixa de baixo sobe quando so ela esta a mostra ("Macro only"). O controle muda de lugar, mas continua se
    // desenhando e recebendo o mouse nas coordenadas de sempre.
    void setShift (int dy)                   { setTopLeftPosition (getX(), getY() - shift + dy); shift = dy; }

protected:
    virtual void draw (Graphics&) = 0;            // em coordenadas do painel

    void watch (int param);
    const es3::ParamSpec& spec (int p) const { return es3::spec (p); }
    float value (int p) const                { return services.processor.param (p).get(); }
    bool on (int p) const                    { return value (p) >= 0.5f; }
    int index (int p) const                  { return juce::roundToInt (value (p)); }
    float normalised (int p) const           { return es3::toNormalised (spec (p), value (p)); }
    String textOf (int p) const              { return services.processor.param (p).text (value (p)); }

    void begin (int p, bool joined = false) { services.processor.aboutToChange (String (spec (p).name), joined ? p : -1); services.processor.param (p).beginChangeGesture(); }
    void end (int p)   { services.processor.param (p).endChangeGesture(); }
    void set (int p, float v) { services.processor.param (p).setFromUi (v); }
    void setOnce (int p, float v, bool joined = false) { begin (p, joined); set (p, v); end (p); }

    Point at (Point inside) const            { return inside + getPosition().toFloat().translated (0.0f, (float) -shift); }
    Point at (const juce::MouseEvent& e) const { return at (e.position); }
    Rect area() const                        { return onPanel (getBounds().toFloat(), -1.0f); }
    Rect onPanel (Rect drawn, float way = 1.0f) const { return drawn.translated (0.0f, way * (float) shift); }      // das coordenadas do desenho para a janela
    juce::PopupMenu::Options menuOptions (Rect area) const;          // area em coordenadas do painel

    // O campo em uso fica claro enquanto o botao do mouse esta apertado ou, se ele abriu um menu, ate o menu fechar. Sem
    // transicao, como no ES2. Quem desenha consulta pressed(); o numero pode ser o de um parametro ou outro qualquer.
    bool pressed (int p) const               { return p >= 0 && held == p; }
    void press (int p, bool opensMenu = false) { heldByMenu = opensMenu; if (held != p) { held = p; repaint(); } }
    void mouseReleased()                     { if (! heldByMenu) press (-1); }
    void menuClosed (int p)                  { if (heldByMenu && held == p) press (-1); }

    void paramMenu (int param, Rect area);
    void choiceMenu (int param, Rect area);
    void controllerMenu (int param, Rect area);
    void typeValue (int param, Rect area);
    void showValueOf (int param);
    virtual Rect valueArea (int) const       { return area(); }          // a janelinha com o valor fica abaixo daqui

    Services& services;

private:
    struct Watched { int param; float seen; };
    std::vector<Watched> watched;
    int shift = 0, held = -1;
    bool heldByMenu = false;
};

// Base dos controles que arrastam um parametro por vez.
class ParamControl : public Control
{
public:
    ParamControl (Services& s, Rect area, int mainParam) : Control (s, area), param (mainParam) { if (mainParam >= 0) watch (mainParam); }

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    int tipAt (Point p) const override                                { return paramAt (p); }
    Rect tipArea (Point p) const override                             { const int q = paramAt (p); return q >= 0 ? onPanel (menuArea (q)) : Rect(); }

protected:
    virtual int paramAt (Point) const { return param; }
    virtual float travel (int p) const;                               // pixels para percorrer toda a faixa
    virtual float adjust (int, float v) const { return v; }           // correcoes (degraus, encaixes)
    virtual Rect menuArea (int) const { return area(); }
    virtual bool showsOwnValue() const { return false; }              // visores nao precisam da janelinha com o valor
    virtual Point direction() const { return { 0.0f, -1.0f }; }       // para onde o mouse anda quando o valor aumenta
    float knobTravel (float pixels) const;                            // aplica a velocidade escolhida nos ajustes
    void nudge (int p, float steps, bool fine);

    int param;
    int dragging = -1;

private:
    // Onde o mouse esta em relacao a faixa do controle. Pode passar do fim dela: na volta, o valor so anda quando o mouse
    // chega de novo ao ponto em que ele parou.
    float position = 0.0f;
    float wheelRest = 0.0f;
    Point last;
};

// ==================================================================== pecas prontas
class RingKnobControl final : public ParamControl
{
public:
    enum class Scale { Normal, Semitones };
    // oscillatorOn: parametro do botao do oscilador; desligado, uma cortina fecha o anel (nos osciladores 2 e 3, como no original)
    RingKnobControl (Services& s, int p, RingKnob k, Scale scaleToUse = Scale::Normal, int oscillatorOn = -1)
        : ParamControl (s, Rect (k.radius * 2 + 4, k.radius * 2 + 4).withCentre (k.centre), p), knob (k), scale (scaleToUse), power (oscillatorOn) {}
    bool hitTest (int x, int y) override { return at (Point ((float) x, (float) y)).getDistanceFrom (knob.centre) < knob.radius + 2.0f; }
    bool animate (double now, bool instantly) override;
protected:
    void draw (Graphics&) override;
    bool showsOwnValue() const override { return scale == Scale::Semitones; }
private:
    RingKnob knob;
    Scale scale;
    int power;
    Motion closing;
};

// Texto sobre um visor desenhado no fundo. Arrastar altera, duplo clique digita.
class Lcd final : public ParamControl
{
public:
    Lcd (Services& s, int p, Rect area, Align a = Align::Centre, bool isMenu = false)            // isMenu: a seta ao lado tambem abre a lista
        : ParamControl (s, isMenu ? area.withLeft (area.getX() - 11.0f) : area, p), box (area), align (a), menu (isMenu) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent& e) override { if (! menu) ParamControl::mouseDrag (e); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (! menu) typeValue (param, box); }
    void refresh() override;
protected:
    void draw (Graphics&) override;
    float travel (int p) const override;
    bool showsOwnValue() const override { return true; }
private:
    Rect box; Align align; bool menu;
    bool waiting = false, blink = false;      // Learn: esperando um controle MIDI
};

// Luz de selecao: liga uma opcao de um parametro de escolha, ou alterna um parametro liga/desliga.
class Radio final : public ParamControl
{
public:
    Radio (Services& s, int p, int optionToSelect, Point c, const char* label = "")       // option < 0: alterna
        : ParamControl (s, { c.x - 6, c.y - 6, 12.0f + (label[0] != 0 ? 4.0f + textWidth (label, 7.0f, Face::Label) : 0.0f), 12 }, p), centre (c), option (optionToSelect) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    void draw (Graphics& g) override { radio (g, centre, option < 0 ? on (param) : index (param) == option); }
private:
    Point centre; int option;
};

class VSlider final : public ParamControl
{
public:
    enum class Kind { FromBottom, FromCentre, Plain };

    VSlider (Services& s, int p, float centreX, Kind k, int upperParam = -1)        // upperParam: metade de cima do Attack
        : ParamControl (s, Rect (centreX - 9, place::sliderTop - 9, 18, place::sliderBottom - place::sliderTop + 18), p), x (centreX), kind (k), upper (upperParam)
    { if (upper >= 0) watch (upper); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
protected:
    void draw (Graphics&) override;
    float travel (int) const override { return place::sliderBottom - place::sliderTop; }
    int paramAt (Point p) const override { return upper >= 0 && p.y < 0.5f * (yOf (param) + yOf (upper)) ? upper : param; }
private:
    float yOf (int p) const { return place::sliderBottom - (place::sliderBottom - place::sliderTop) * normalised (p); }
    float x; Kind kind; int upper;
    bool both = false; float grabLow = 0, grabHigh = 0, grabY = 0;
};

// Mostrador escuro com as formas de onda de um oscilador. Desligado, duas cortinas o fecham.
class WaveDial final : public ParamControl
{
public:
    WaveDial (Services&, int oscillator);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh() override;
    bool animate (double now, bool instantly) override;
    bool hitTest (int x, int y) override { return Point ((float) (x + getX()), (float) (y + getY())).getDistanceFrom (centre) < place::dialRadius; }
protected:
    void draw (Graphics&) override;
    int paramAt (Point) const override;
    float travel (int p) const override { return knobTravel (p == param ? 150.0f : 260.0f); }
    float adjust (int p, float v) const override;
private:
    Rect nameArea() const { return Rect (42, 11).withCentre (centre.translated (0, 29.5f)); }
    void digiwaveMenu();
    float continuousStart() const { return osc == 0 ? es3::kOsc1ContinuousStart : es3::kOsc23ContinuousStart; }
    int osc, digi;
    Point centre;
    Motion closing;
    String seenName; bool seenMissing = false;
};

// Numero que liga e desliga um oscilador.
class NumberButton final : public ParamControl
{
public:
    NumberButton (Services& s, int oscillator)
        : ParamControl (s, Rect (17, 22).withCentre (place::number[oscillator]), es3::P::osc (oscillator, es3::P::OOn)), centre (place::number[oscillator]), label (oscillator + 1) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    void draw (Graphics&) override;
private:
    Point centre; int label;
};

// Letra D/R do Envelope 1: um clique alterna entre Attack/Decay e Attack/Release.
class EnvLetter final : public ParamControl
{
public:
    EnvLetter (Services& s, int p, Point c) : ParamControl (s, Rect (16, 12).withCentre (c), p), centre (c) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    void draw (Graphics&) override;
private:
    Point centre;
};

// Triangulo de mistura e quadrado XY: editam o ponto selecionado do Vector Envelope (ponto 1 com o vetor desligado).
class PadControl : public Control
{
public:
    PadControl (Services&, Rect area, int fieldX, int fieldY);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void refresh() override;
    Rect tipArea (Point) const override { return getBounds().toFloat(); }
protected:
    virtual Point toPanel (float x, float y) const = 0;
    virtual void fromPanel (Point, float& x, float& y) const = 0;
    int point() const;
    int paramX() const { return es3::P::point (point(), fx); }
    int paramY() const { return es3::P::point (point(), fy); }
    void drawNode (Graphics&, Point) const;
    void drawHandle (Graphics&) const;
    bool moving() const { return dragX >= 0; }                       // so entao os numeros aparecem, como no ES2
    static void drawNumber (Graphics&, const String&, Point, Align);
private:
    void move (const juce::MouseEvent&);
    int fx, fy, seenPoint = -1, dragX = -1, dragY = -1;
    float seenX = -9, seenY = -9;
};

std::array<String, 3> mixPercent (float x, float y);        // a parte de cada oscilador, como aparece no triangulo
String padNumber (float);                                   // "-0.44", "0.84"

class TrianglePad final : public PadControl
{
public:
    explicit TrianglePad (Services& s) : PadControl (s, { 228, 126, 70, 78 }, es3::P::PtMixX, es3::P::PtMixY) {}
    static constexpr float left = 235.0f, right = 289.0f, top = 134.0f, bottom = 197.0f;
    int tipAt (Point) const override { return tip::Triangle; }
protected:
    void draw (Graphics&) override;
    Point toPanel (float x, float y) const override { return { left + (right - left) * x, bottom + (top - bottom) * y }; }
    void fromPanel (Point, float& x, float& y) const override;
};

class SquarePad final : public PadControl
{
public:
    explicit SquarePad (Services& s) : PadControl (s, { 624, 129, 75, 76 }, es3::P::PtPadX, es3::P::PtPadY) {}
    static constexpr float left = 631.0f, right = 692.0f, top = 136.0f, bottom = 197.0f;
    int tipAt (Point) const override { return tip::Square; }
protected:
    void draw (Graphics&) override;
    Point toPanel (float x, float y) const override { return { left + (right - left) * 0.5f * (x + 1), bottom + (top - bottom) * 0.5f * (y + 1) }; }
    void fromPanel (Point p, float& x, float& y) const override
    {
        x = juce::jlimit (-1.0f, 1.0f, 2 * (p.x - left) / (right - left) - 1);
        y = juce::jlimit (-1.0f, 1.0f, 2 * (p.y - bottom) / (top - bottom) - 1);
    }
};

// RND: botao, intensidade e grupo. Intensidade e grupo pertencem a interface, nao ao som.
class RandomBar final : public Control
{
public:
    explicit RandomBar (Services&);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh() override {}
    int tipAt (Point) const override;
    Rect tipArea (Point) const override;
protected:
    void draw (Graphics&) override;
private:
    void roll();
    bool pressed = false, sliding = false;
    es3::Random rng;
};

// O nome "ES3" do painel: abre as informacoes do sintetizador. Fica verde com o mouse em cima, para mostrar que e um botao.
class Brand final : public Control
{
public:
    Brand (Services& s, std::function<void()> onClick) : Control (s, place::brand.expanded (2, 1)), clicked (std::move (onClick)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void mouseEnter (const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { over = false; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override  { if (getLocalBounds().toFloat().contains (e.position)) clicked(); }
    int tipAt (Point) const override                   { return tip::Brand; }
protected:
    void draw (Graphics&) override;
private:
    std::function<void()> clicked;
    bool over = false;
};

} // namespace ui
