// Controles do painel. Cada um conhece os parametros que altera, desenha-se em coordenadas do painel
// original e trata mouse, roda, duplo clique (valor padrao) e botao direito (menu de contexto).
#pragma once

#include "Theme.h"
#include "plugin/PluginProcessor.h"

namespace ui
{

inline String utf8 (const char* s) { return String::fromUTF8 (s); }

// O que os controles pedem ao painel que os contem.
class Services
{
public:
    explicit Services (ES3Processor& p) : processor (p) {}
    virtual ~Services() = default;

    virtual void showTag (Point anchor, const String& text) = 0;       // etiqueta com o valor, como no Logic
    virtual void hideTag() = 0;
    virtual void typeText (Rect area, const String& initial, std::function<bool (const String&)> accept) = 0;
    virtual void showMenu (juce::PopupMenu&, const juce::PopupMenu::Options&, std::function<void (int)> chosen) = 0;
    virtual juce::PopupMenu hostMenu (int param) = 0;                   // opcoes de automacao oferecidas pelo host

    ES3Processor& processor;
};

class Control : public juce::Component
{
public:
    Control (Services&, Rect area);
    void paint (Graphics&) final;
    virtual void refresh();                       // chamada pelo relogio do painel; redesenha se algo mudou

protected:
    virtual void draw (Graphics&) = 0;            // em coordenadas do painel

    void watch (int param);
    const es3::ParamSpec& spec (int p) const { return es3::spec (p); }
    float value (int p) const                { return services.processor.param (p).get(); }
    bool on (int p) const                    { return value (p) >= 0.5f; }
    int index (int p) const                  { return juce::roundToInt (value (p)); }
    float normalised (int p) const           { return es3::toNormalised (spec (p), value (p)); }
    String textOf (int p) const              { return String::fromUTF8 (es3::valueToText (p, value (p)).c_str()); }

    void begin (int p) { services.processor.param (p).beginChangeGesture(); }
    void end (int p)   { services.processor.param (p).endChangeGesture(); }
    void set (int p, float v) { services.processor.param (p).setFromUi (v); }
    void setOnce (int p, float v) { begin (p); set (p, v); end (p); }

    Point at (const juce::MouseEvent& e) const { return e.position + getPosition().toFloat(); }
    juce::PopupMenu::Options menuOptions (Rect area) const;          // area em coordenadas do painel

    void paramMenu (int param, Rect area);
    void choiceMenu (int param, Rect area);
    void typeValue (int param, Rect area);
    void tag (int param, Point anchor);

    Services& services;

private:
    struct Watched { int param; float seen; };
    std::vector<Watched> watched;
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

protected:
    virtual int paramAt (Point) const { return param; }
    virtual float travel (int p) const;                               // pixels para percorrer toda a faixa
    virtual float adjust (int, float v) const { return v; }           // correcoes (degraus, encaixes)
    virtual Rect menuArea (int) const { return getBounds().toFloat(); }
    virtual bool showsOwnValue() const { return false; }              // visores nao precisam da etiqueta
    virtual bool horizontal() const { return false; }
    void nudge (int p, float steps, bool fine);

    int param;
    int dragging = -1;

private:
    float position = 0.0f, last = 0.0f, wheelRest = 0.0f;
};

// ==================================================================== pecas prontas
class RingKnobControl final : public ParamControl
{
public:
    enum class Scale { Normal, Semitones };
    RingKnobControl (Services& s, int p, RingKnob k, Scale scaleToUse = Scale::Normal)
        : ParamControl (s, Rect (k.radius * 2 + 4, k.radius * 2 + 4).withCentre (k.centre), p), knob (k), scale (scaleToUse) {}
    bool hitTest (int x, int y) override { return Point ((float) (x + getX()), (float) (y + getY())).getDistanceFrom (knob.centre) < knob.radius + 2.0f; }
protected:
    void draw (Graphics&) override;
    bool showsOwnValue() const override { return scale == Scale::Semitones; }
private:
    RingKnob knob;
    Scale scale;
};

class FlatKnobControl final : public ParamControl
{
public:
    FlatKnobControl (Services& s, int p, Point c) : ParamControl (s, Rect (44, 44).withCentre (c), p), centre (c) {}
    bool hitTest (int x, int y) override { return Point ((float) (x + getX()), (float) (y + getY())).getDistanceFrom (centre) < 20.0f; }
protected:
    void draw (Graphics& g) override { flatKnob (g, centre, -138.0f + 276.0f * normalised (param)); }
private:
    Point centre;
};

// Texto sobre um visor desenhado no fundo. Arrastar altera, duplo clique digita.
class Lcd final : public ParamControl
{
public:
    Lcd (Services& s, int p, Rect area, Align a = Align::Centre, bool isMenu = false)
        : ParamControl (s, area, p), box (area), align (a), menu (isMenu) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent& e) override { if (! menu) ParamControl::mouseDrag (e); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (! menu) typeValue (param, box); }
protected:
    void draw (Graphics&) override;
    float travel (int p) const override;
    bool showsOwnValue() const override { return true; }
private:
    Rect box; Align align; bool menu;
};

// Luz de selecao: liga uma opcao de um parametro de escolha, ou alterna um parametro liga/desliga.
class Radio final : public ParamControl
{
public:
    Radio (Services& s, int p, int optionToSelect, Point c, float labelWidth)       // option < 0: alterna
        : ParamControl (s, Rect (c.x - 5, c.y - 5.5f, 11.0f + labelWidth, 11), p), centre (c), option (optionToSelect) {}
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
    static constexpr float top = 389.0f, bottom = 451.0f;

    VSlider (Services& s, int p, float centreX, Kind k, int upperParam = -1)        // upperParam: metade de cima do Attack
        : ParamControl (s, Rect (centreX - 8, top - 8, 16, bottom - top + 16), p), x (centreX), kind (k), upper (upperParam)
    { if (upper >= 0) watch (upper); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
protected:
    void draw (Graphics&) override;
    float travel (int) const override { return bottom - top; }
    int paramAt (Point p) const override { return upper >= 0 && p.y < 0.5f * (yOf (param) + yOf (upper)) ? upper : param; }
private:
    void orangeTrack (Graphics&, float y, float height) const;
    float yOf (int p) const { return bottom - (bottom - top) * normalised (p); }
    float x; Kind kind; int upper;
    bool both = false; float grabLow = 0, grabHigh = 0, grabY = 0;
};

// Mostrador escuro com as formas de onda de um oscilador.
class WaveDial final : public ParamControl
{
public:
    WaveDial (Services&, int oscillator, Point centre);
    void mouseDown (const juce::MouseEvent&) override;
    bool hitTest (int x, int y) override { return Point ((float) (x + getX()), (float) (y + getY())).getDistanceFrom (centre) < 37.0f; }
    static void drawBody (Graphics&, Point centre);
protected:
    void draw (Graphics&) override;
    int paramAt (Point) const override;
    float travel (int p) const override { return p == param ? 150.0f : 260.0f; }
    float adjust (int p, float v) const override;
private:
    Rect nameArea() const { return Rect (30, 10).withCentre (centre.translated (0, 29.5f)); }
    void digiMenu();
    float continuousStart() const { return osc == 0 ? es3::kOsc1ContinuousStart : es3::kOsc23ContinuousStart; }
    int osc, digi; Point centre;
};

// Botao com texto ou numero que acende (osciladores 1-3, Filter, series/parallel).
class GlowButton final : public ParamControl
{
public:
    enum class Style { Number, Filter, Config };
    GlowButton (Services& s, int p, Style st, Point c, Rect area, String caption)
        : ParamControl (s, area, p), style (st), centre (c), label (std::move (caption)) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    void draw (Graphics&) override;
private:
    Style style; Point centre; String label;
};

// Letra D/R do Envelope 1: um clique alterna entre Attack/Decay e Attack/Release.
class EnvLetter final : public ParamControl
{
public:
    EnvLetter (Services& s, int p, Point c) : ParamControl (s, Rect (15, 11).withCentre (c), p), centre (c) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    void draw (Graphics&) override;
private:
    Point centre;
};

class BlendArc final : public ParamControl
{
public:
    explicit BlendArc (Services&);
protected:
    void draw (Graphics&) override;
    bool horizontal() const override { return true; }
    float travel (int) const override { return 72.0f; }
};

// Corrente: move dois parametros de uma vez. No modo cruzado, vertical = Cut e horizontal = Res.
class ChainLink final : public Control
{
public:
    ChainLink (Services& s, Point c, float rotation, int a, int b, bool crossed)
        : Control (s, Rect (18, 14).withCentre (c)), centre (c), degrees (rotation), first (a), second (b), cross (crossed) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
protected:
    void draw (Graphics& g) override { chain (g, centre, degrees, col::label); }
private:
    Point centre; float degrees; int first, second; bool cross;
    float a0 = 0, b0 = 0; bool active = false;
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
protected:
    virtual Point toPanel (float x, float y) const = 0;
    virtual void fromPanel (Point, float& x, float& y) const = 0;
    int point() const;
    int paramX() const { return es3::P::point (point(), fx); }
    int paramY() const { return es3::P::point (point(), fy); }
    void drawHandle (Graphics&, Point) const;
private:
    void move (const juce::MouseEvent&);
    int fx, fy, seenPoint = -1, dragX = -1, dragY = -1;
    float seenX = -9, seenY = -9;
};

class TrianglePad final : public PadControl
{
public:
    explicit TrianglePad (Services& s) : PadControl (s, { 228, 126, 70, 78 }, es3::P::PtMixX, es3::P::PtMixY) {}
    static constexpr float left = 235.0f, right = 289.0f, top = 134.0f, bottom = 197.0f;
protected:
    void draw (Graphics&) override;
    Point toPanel (float x, float y) const override { return { left + (right - left) * x, bottom + (top - bottom) * y }; }
    void fromPanel (Point, float& x, float& y) const override;
};

class SquarePad final : public PadControl
{
public:
    explicit SquarePad (Services& s) : PadControl (s, { 622, 127, 76, 80 }, es3::P::PtPadX, es3::P::PtPadY) {}
    static constexpr float left = 630.6f, right = 691.6f, top = 135.6f, bottom = 197.0f;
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
protected:
    void draw (Graphics&) override;
private:
    bool pressed = false, sliding = false;
    es3::Random rng;
};

} // namespace ui
