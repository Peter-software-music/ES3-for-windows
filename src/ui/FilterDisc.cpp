#include "FilterDisc.h"

#include "Modern.h"

namespace ui
{

namespace P = es3::P;

// ==================================================================== chapa giratoria
FilterPlate::FilterPlate()
{
    setInterceptsMouseClicks (false, false);
    setBounds (Rect (198, 198).withCentre (place::disc).getSmallestIntegerContainer());
}

void FilterPlate::settle (bool atRest)
{
    if (still == atRest) return;
    still = atRest;
    redraw();
}

void FilterPlate::render (Graphics& g)
{
    if (modernSkin()) modern::filterPlate (g, angle);
    else channels (g);
    auto number = [&] (const char* s, float x) { text (g, s, here ({ x, 183.0f }), 12.0f, modernSkin() ? look().value.withAlpha (0.55f) : metal (0xff9db1b8), modernSkin() ? Face::Title : Face::VectorBold, Align::Centre, -38.0f + angle); };
    number ("1", 362.2f);
    number ("2", 438.6f);

    for (auto k : { place::cut1, place::res1, place::drive, place::cut2, place::res2, place::fm2 }) flatKnobSocket (g, here (k));

    auto slanted = [&] (const char* s, float x, float y, Align a = Align::Centre)
    {
        if (modernSkin()) modern::name (g, s, here ({ x, y }), a, 0.0f, -45.0f + angle);
        else text (g, s, here ({ x, y }), 7.0f, col::label(), Face::Label, a, -45.0f + angle);
    };
    slanted ("Blend", 398.6f, 87.6f);
    slanted ("Cut", 330.8f, 115.2f);  slanted ("Res", 319.8f, 136.4f);  slanted ("Drive", 332.6f, 205.4f);
    slanted ("Cut", 466.6f, 116.6f);  slanted ("Res", 477.0f, 134.2f);  slanted ("FM", 467.0f, 208.0f);
    const char* modes[] = { "Lo", "Hi", "Peak", "BR", "BP" };
    for (int i = 0; i < 5; ++i) slanted (modes[i], place::modeX + 7.8f, place::modeY[i] - 2.0f, Align::Left);
    const char* slopes[] = { "12dB", "18dB", "24dB", "fat" };
    for (int i = 0; i < 4; ++i) slanted (slopes[i], place::slopeX - 7.4f, place::slopeY[i] + 2.4f, Align::Right);
}

// O rebaixo do Blend no aro e os setores escuros de cada filtro
void FilterPlate::channels (Graphics& g)
{
    const Pixels px (g);
    const auto c = place::disc;
    const float one = px.line (1.0f);
    const auto spin = juce::AffineTransform::rotation (juce::degreesToRadians (angle), c.x, c.y);
    auto m = [] (juce::uint32 colour) { return metal (colour); };

    // ---- canal do Blend: um rebaixo no aro, com o trilho preto
    const float edge = place::blendAngle + 2.2f, r = place::blendRadius;
    arc (g, c, 94.1f, angle - edge, angle + edge, 6.6f, m (0xff93abb2));
    arc (g, c, 96.9f, angle - edge, angle + edge, one, m (0xff6f8f9a));
    for (float side : { -1.0f, 1.0f })
    {
        const float a = angle + side * edge;
        g.setColour (m (0xffeef4f5));
        g.drawLine ({ polar (c, 89.4f, a), polar (c, 97.6f, a) }, one);
        g.setColour (m (0xff6f8f9a));
        g.drawLine ({ polar (c, 90.4f, a - side * 0.7f), polar (c, 96.6f, a - side * 0.7f) }, one);
    }
    arc (g, c, r - 1.5f, angle - place::blendAngle, angle + place::blendAngle, px.line (1.2f), m (0xffd9e4e7));
    arc (g, c, r, angle - place::blendAngle, angle + place::blendAngle, px.line (1.8f), Colour (0xff10222a));

    // ---- setores escuros que ligam os botoes de cada filtro
    for (float side : { -1.0f, 1.0f })
    {
        const float inner = side < 0 ? 23.6f : 22.0f, outer = 66.5f, half = std::acos (inner / outer);
        juce::Path p;
        for (int i = 0; i <= 48; ++i)
        {
            const float a = -half + 2.0f * half * (float) i / 48.0f;
            const Point q (c.x + side * outer * std::cos (a), c.y + outer * std::sin (a));
            if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
        }
        p.closeSubPath();
        p.applyTransform (spin);
        g.setColour (m (0xffdfe8ea).withAlpha (0.35f));
        g.fillPath (p, juce::AffineTransform::translation (0.6f * one, one));
        g.setColour (m (0xff687f89));
        g.fillPath (p);
    }
}

// ==================================================================== pecas do circulo
void DiscRadio::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, option < 0 ? (on (param) ? 0.0f : 1.0f) : (float) option);
    refresh();
}

void FilterButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, on (param) ? 0.0f : 1.0f);
    refresh();
}

void FilterButton::draw (Graphics& g)
{
    const auto c = here (place::filterButton);
    const float degrees = -45.0f + angle, one = Pixels (g).line (1.0f);
    {
        Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (degrees), c.x, c.y));
        const auto r = Rect (32, 15).withCentre (c);
        if (modernSkin()) modern::key (g, r, 3.0f, on (param));
        else
        {
        g.setColour (metal (0xffd5dfe2));
        g.fillRoundedRectangle (r.expanded (0.6f).translated (0.0f, 0.5f), 2.8f);
        g.setColour (metal (0xff43595f));
        g.fillRoundedRectangle (r, 2.6f);
        g.setGradientFill (juce::ColourGradient (metal (0xff64787f), 0, r.getY(), metal (0xff80929a), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r.reduced (one), 2.0f);
        }
    }
    if (modernSkin()) text (g, "FILTER", c, 6.2f, on (param) ? juce::Colours::white : look().off, Face::Heavy, Align::Centre, degrees);
    else text (g, "Filter", c, 7.6f, on (param) ? look().on : look().off, Face::VectorBold, Align::Centre, degrees);
}

void ChainLink::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    a0 = normalised (first); b0 = normalised (second);
    active = true;
    begin (first); begin (second);
}

void ChainLink::mouseDrag (const juce::MouseEvent& e)
{
    if (! active) return;
    const float k = e.mods.isShiftDown() ? 0.1f : 1.0f;
    const float up = -(float) e.getDistanceFromDragStartY() / 170.0f * k, across = (float) e.getDistanceFromDragStartX() / 170.0f * k;
    set (first, es3::fromNormalised (spec (first), a0 + up));
    set (second, es3::fromNormalised (spec (second), b0 + (cross ? across : up)));
    services.showValue (getBounds().toFloat(), { { String (spec (first).name), textOf (first) }, { String (spec (second).name), textOf (second) } });
}

void ChainLink::mouseUp (const juce::MouseEvent&)
{
    if (! active) return;
    active = false;
    end (first); end (second);
    services.hideValue();
}

void RoutingButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, on (param) ? 0.0f : 1.0f);
    refresh();
}

void RoutingButton::draw (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto r = px (Rect (34, 11).withCentre (place::routing));
    if (modernSkin()) { modern::key (g, r, 3.0f, false); modern::name (g, textOf (param), r.getCentre(), Align::Centre, r.getWidth() - 3.0f); return; }
    g.setColour (metal (0xfff4f8f9).withAlpha (0.65f));
    g.drawRoundedRectangle (r.reduced (0.5f * one).translated (0.4f * one, one), 3.0f, one);
    g.setColour (metal (0xff4b6871));
    g.drawRoundedRectangle (r.reduced (0.5f * one), 3.0f, one);
    text (g, textOf (param), r.getCentre(), 6.0f, ink (0xff2c4650), Face::Small);
}

} // namespace ui
