// Faixa escura central: envelope vetorial ou Router, mais os alvos X/Y e a selecao de pagina.
#pragma once

#include "Controls.h"

namespace ui
{

class VectorPage final : public ParamControl
{
public:
    explicit VectorPage (Services&);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

protected:
    void draw (Graphics&) override;
    int paramAt (Point) const override;
    Rect menuArea (int p) const override;
    float travel (int p) const override;
    float adjust (int p, float v) const override;
    bool horizontal() const override { return dragging == es3::P::VecLoopRate && ! rateByNumber; }
    bool showsOwnValue() const override { return true; }

private:
    bool rateByNumber = false;
    int count() const    { return index (es3::P::VecCount); }
    int sustain() const  { return juce::jmin (index (es3::P::VecSustain), count()) - 1; }
    int loop() const     { return juce::jmin (index (es3::P::VecLoop) - 1, sustain()); }
    float xOf (int point) const { return 12.7f + 574.75f * (float) point / (float) (count() - 1); }
    int nearest (float x) const;
    int segmentAt (float x) const;                       // ponto a direita do trecho sob x
    double loopCycle() const;                            // soma dos trechos do loop (ms), 0 se nao se aplica
    void drawPoint (Graphics&, Point, bool selected) const;
    void pointMenu (Point);
    void addPoint (float x);
    void deletePoint (int);
    void writePoints (const std::vector<std::array<float, es3::P::kPointFields>>&);
    std::vector<std::array<float, es3::P::kPointFields>> readPoints() const;
    void fixTiming();
};

class RouterPage final : public ParamControl
{
public:
    explicit RouterPage (Services&);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

protected:
    void draw (Graphics&) override;
    int paramAt (Point) const override;
    Rect menuArea (int p) const override;
    float travel (int p) const override { return spec (p).kind == es3::ParamKind::Float ? 67.0f : ParamControl::travel (p); }
    bool showsOwnValue() const override { return true; }

private:
    void intensityTag (int p, Point);
    bool both = false; int slotBoth = 0; float a0 = 0, b0 = 0;
};

// X Target / Int / Y Target / Int
class TargetBox final : public ParamControl
{
public:
    explicit TargetBox (Services&);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
protected:
    void draw (Graphics&) override;
    int paramAt (Point) const override;
    Rect menuArea (int p) const override;
    bool showsOwnValue() const override { return true; }
};

// Botoes Router e Vector e o menu Vector Mode
class PageButtons final : public ParamControl
{
public:
    PageButtons (Services&, std::function<void (bool router)> onChange);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override {}
    void mouseDoubleClick (const juce::MouseEvent&) override {}
protected:
    void draw (Graphics&) override;
    int paramAt (Point p) const override { return p.y > 326 ? (int) es3::P::VecMode : -1; }
private:
    std::function<void (bool)> changed;
};

} // namespace ui
