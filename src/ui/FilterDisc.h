// O circulo dos filtros. Em serie os filtros ficam lado a lado, no caminho do som; em paralelo o circulo inteiro gira
// 90 graus e eles ficam um sobre o outro, como no original. Os botoes mudam de lugar sem girar junto.
#pragma once

#include "Background.h"
#include "Controls.h"

namespace ui
{

// O que anda junto com o circulo. As posicoes sao escritas com os filtros em serie; "angle" e quanto ele girou.
class DiscPiece
{
public:
    virtual ~DiscPiece() = default;
    void turn (float degrees) { if (degrees != angle) { angle = degrees; moved(); } }

protected:
    virtual void moved() = 0;
    Point here (Point home) const  { return turned (home, place::disc, angle); }
    Point back (Point panel) const { return turned (panel, place::disc, -angle); }
    juce::Rectangle<int> around (Rect home) const
    { return home.transformedBy (juce::AffineTransform::rotation (juce::degreesToRadians (angle), place::disc.x, place::disc.y)).expanded (0.5f).getSmallestIntegerContainer(); }
    float angle = 0.0f;
};

// A chapa que gira: trilho do Blend, setores, numeros, nomes e os encaixes dos botoes.
class FilterPlate final : public StillLayer,
                          public DiscPiece
{
public:
    FilterPlate();
    void settle (bool atRest);                      // parada, ela guarda a imagem; girando, desenha a cada quadro
private:
    void moved() override { redraw(); }
    void render (Graphics&) override;
    void channels (Graphics&);
};

class DiscControl : public ParamControl,
                    public DiscPiece
{
public:
    DiscControl (Services& s, int p, Rect homeArea) : ParamControl (s, homeArea, p), home (homeArea) {}
    bool hitTest (int x, int y) override { return holds (back ({ (float) (x + getX()) + 0.5f, (float) (y + getY()) + 0.5f })); }
protected:
    virtual bool holds (Point p) const { return home.contains (p); }                // ponto ja levado para a posicao "em serie"
    void moved() override { repaint(); setBounds (around (home)); repaint(); }
    Rect home;
};

class FlatKnobControl final : public DiscControl
{
public:
    FlatKnobControl (Services& s, int p, Point c) : DiscControl (s, p, Rect (42, 42).withCentre (c)), centre (c) { if (band >= 0) watch (band); }
protected:
    bool holds (Point p) const override { return p.getDistanceFrom (centre) < 20.0f; }
    void draw (Graphics& g) override
    {
        flatKnob (g, here (centre), -138.0f + 276.0f * normalised (param));
        if (band >= 0) bandMark (g, here (centre), (es3::ResonanceBand) index (band), modernSkin() ? Colour (0xffe6eef5) : Colour (0xff233b45), modernSkin() ? juce::Colours::black.withAlpha (0.8f) : juce::Colours::white.withAlpha (0.75f));      // gravado no meio do botao
    }
private:
    Point centre;
    const int band = es3::P::bandOf (param);
};

class DiscRadio final : public DiscControl
{
public:
    DiscRadio (Services& s, int p, int optionToSelect, Point c, Rect area) : DiscControl (s, p, area), centre (c), option (optionToSelect) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    void draw (Graphics& g) override { radio (g, here (centre), option < 0 ? on (param) : index (param) == option); }
private:
    Point centre; int option;
};

class FilterButton final : public DiscControl
{
public:
    explicit FilterButton (Services& s) : DiscControl (s, es3::P::FltOn, Rect (37, 37).withCentre (place::filterButton)) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    bool holds (Point p) const override { return Rect (32, 15).withCentre (place::filterButton).contains (turned (p, place::filterButton, 45.0f)); }
    void draw (Graphics&) override;
};

class BlendArc final : public DiscControl
{
public:
    explicit BlendArc (Services& s) : DiscControl (s, es3::P::FltBlend, { 357, 67, 84, 21 }) {}
protected:
    void draw (Graphics& g) override       { sliderThumb (g, polar (place::disc, place::blendRadius, where()), 5.0f); }
    Point direction() const override       { return polar ({}, 1.0f, where() + 90.0f); }                      // ao longo do trilho
    float travel (int) const override      { return juce::degreesToRadians (2.0f * place::blendAngle) * place::blendRadius; }
private:
    float where() const                    { return angle + place::blendAngle * value (param); }
};

// Corrente: move dois parametros de uma vez. No modo cruzado, vertical = Cut e horizontal = Res.
class ChainLink final : public Control,
                        public DiscPiece
{
public:
    ChainLink (Services& s, Point c, float rotation, int a, int b, bool crossed)
        : Control (s, Rect (18, 18).withCentre (c)), centre (c), degrees (rotation), first (a), second (b), cross (crossed) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int tipAt (Point) const override { return ! cross ? tip::ChainCuts : (first == es3::P::Flt1Cut ? tip::ChainOne : tip::ChainTwo); }
protected:
    void draw (Graphics& g) override { chain (g, here (centre), degrees + angle, col::label()); }
    void moved() override            { repaint(); setBounds (around (Rect (18, 18).withCentre (centre))); repaint(); }
private:
    Point centre; float degrees; int first, second; bool cross;
    float a0 = 0, b0 = 0; bool active = false;
};

// Botao "series" / "parallel", fora do circulo. O nome diz qual esta em uso.
class RoutingButton final : public ParamControl
{
public:
    explicit RoutingButton (Services& s) : ParamControl (s, Rect (36, 14).withCentre (place::routing), es3::P::FltSeries) {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    void draw (Graphics&) override;
};

} // namespace ui
