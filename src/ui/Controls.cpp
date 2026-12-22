#include "Controls.h"

#include "dsp/Digiwaves.h"
#include "presets/Randomise.h"

namespace ui
{

namespace P = es3::P;

// ==================================================================== Control
Control::Control (Services& s, Rect area) : services (s)
{
    setBounds (area.getSmallestIntegerContainer());
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);      // as teclas continuam tocando notas no host
    setRepaintsOnMouseActivity (false);
}

void Control::paint (Graphics& g)
{
    g.addTransform (juce::AffineTransform::translation ((float) -getX(), (float) -getY()));
    draw (g);
}

void Control::watch (int p) { watched.push_back ({ p, value (p) }); }

void Control::refresh()
{
    bool changed = false;
    for (auto& w : watched)
        if (const float v = value (w.param); v != w.seen) { w.seen = v; changed = true; }
    if (changed) repaint();
}

juce::PopupMenu::Options Control::menuOptions (Rect area) const
{
    auto* parent = getParentComponent();
    return juce::PopupMenu::Options().withTargetComponent (const_cast<Control*> (this))
        .withTargetScreenArea (parent->localAreaToGlobal (area.getSmallestIntegerContainer()));
}

void Control::typeValue (int p, Rect area)
{
    services.typeText (area, textOf (p), [this, p, safe = juce::Component::SafePointer<Control> (this)] (const String& typed)
    {
        float v = 0.0f;
        if (safe == nullptr || ! es3::textToValue (p, typed.toStdString(), v)) return false;
        setOnce (p, v);
        return true;
    });
}

void Control::tag (int p, Point anchor)
{
    services.showTag (anchor, String (spec (p).name) + ":  " + textOf (p));
}

void Control::paramMenu (int p, Rect area)
{
    juce::PopupMenu m;
    const auto& s = spec (p);
    m.addItem (1, String (s.name) + "  =  " + textOf (p), false);
    m.addSeparator();
    m.addItem (2, utf8 ("Restaurar valor padrão  (") + String::fromUTF8 (es3::valueToText (p, s.def).c_str()) + ")");
    if (s.kind != es3::ParamKind::Toggle) m.addItem (3, utf8 ("Digitar valor…"));
    m.addItem (4, "Copiar valor");
    float pasted = 0.0f;
    const bool canPaste = es3::textToValue (p, juce::SystemClipboard::getTextFromClipboard().substring (0, 40).toStdString(), pasted);
    m.addItem (5, "Colar valor", canPaste);
    if (auto host = services.hostMenu (p); host.getNumItems() > 0)
    {
        m.addSeparator();
        m.addSubMenu (utf8 ("Automação (host)"), host);
    }
    services.showMenu (m, menuOptions (area), [this, p, area, pasted, safe = juce::Component::SafePointer<Control> (this)] (int choice)
    {
        if (safe == nullptr) return;
        if (choice == 2) setOnce (p, spec (p).def);
        if (choice == 3) typeValue (p, area);
        if (choice == 4) juce::SystemClipboard::copyTextToClipboard (textOf (p));
        if (choice == 5) setOnce (p, pasted);
    });
}

void Control::choiceMenu (int p, Rect area)
{
    juce::PopupMenu m;
    const auto& s = spec (p);
    const int current = index (p), first = (int) s.min;
    const bool isController = s.unit == es3::Unit::CtrlNumber;
    if (isController)
    {
        const int heard = services.processor.lastController();
        m.addItem (1000, heard >= 0 ? utf8 ("Learn: usar o último controle movido  (") + String (heard) + ")"
                                    : utf8 ("Learn: mova um controle MIDI e abra este menu de novo"), heard >= 0);
        m.addSeparator();
    }
    const int last = isController ? 119 : (int) s.max;            // 120 a 127 sao mensagens de modo, nao controles
    for (int i = first; i <= last; ++i)
    {
        if (isController && (i == 0 || i == 32)) continue;        // selecao de banco
        if (i > first && isController && (i - 1) % 40 == 0) m.addColumnBreak();
        m.addItem (1 + i - first, String::fromUTF8 (es3::valueToText (p, (float) i).c_str()), true, i == current);
    }
    services.showMenu (m, menuOptions (area).withInitiallySelectedItem (1 + current - first).withItemThatMustBeVisible (1 + current - first),
                     [this, p, first, safe = juce::Component::SafePointer<Control> (this)] (int choice)
    {
        if (safe == nullptr || choice <= 0) return;
        if (choice == 1000) { setOnce (p, (float) services.processor.lastController()); services.processor.clearLastController(); }
        else setOnce (p, (float) (choice - 1 + first));
    });
}

// ==================================================================== ParamControl
float ParamControl::travel (int p) const
{
    const auto& s = spec (p);
    if (s.kind == es3::ParamKind::Float) return 170.0f;
    return juce::jlimit (30.0f, 400.0f, 4.0f * (s.max - s.min));
}

void ParamControl::nudge (int p, float steps, bool fine)
{
    const auto& s = spec (p);
    if (s.kind != es3::ParamKind::Float) setOnce (p, value (p) + steps);
    else setOnce (p, adjust (p, es3::fromNormalised (s, normalised (p) + steps * (fine ? 0.002f : 0.02f))));
}

void ParamControl::mouseDown (const juce::MouseEvent& e)
{
    const int p = paramAt (at (e));
    if (p < 0) return;
    if (e.mods.isPopupMenu()) { paramMenu (p, menuArea (p)); return; }
    dragging = p;
    position = normalised (p);
    last = horizontal() ? e.position.x : -e.position.y;
    begin (p);
    if (! showsOwnValue()) tag (p, at (e));
}

void ParamControl::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    const float now = horizontal() ? e.position.x : -e.position.y;
    position = juce::jlimit (0.0f, 1.0f, position + (now - last) / travel (dragging) * (e.mods.isShiftDown() ? 0.1f : 1.0f));
    last = now;
    set (dragging, adjust (dragging, es3::fromNormalised (spec (dragging), position)));
    refresh();
    if (! showsOwnValue()) tag (dragging, at (e));
}

void ParamControl::mouseUp (const juce::MouseEvent&)
{
    if (dragging < 0) return;
    end (dragging);
    dragging = -1;
    services.hideTag();
}

void ParamControl::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (const int p = paramAt (at (e)); p >= 0 && ! e.mods.isPopupMenu()) setOnce (p, spec (p).def);
}

void ParamControl::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int p = paramAt (at (e));
    if (p < 0 || w.deltaY == 0.0f || dragging >= 0) return;
    wheelRest += w.deltaY * (w.isReversed ? -1.0f : 1.0f) * 4.0f;          // um "clique" da roda vale cerca de 1
    const bool stepped = spec (p).kind != es3::ParamKind::Float;
    const float steps = stepped ? (float) (int) wheelRest : wheelRest;
    if (steps == 0.0f) return;
    wheelRest -= steps;
    nudge (p, steps, e.mods.isShiftDown());
    refresh();
    if (! showsOwnValue()) { tag (p, at (e)); services.hideTag(); }
}

// ==================================================================== pecas
void RingKnobControl::draw (Graphics& g)
{
    const float angle = scale == Scale::Semitones ? value (param) * 3.75f : -135.0f + 270.0f * normalised (param);
    ringKnobValue (g, knob, angle);
}

float Lcd::travel (int p) const
{
    const auto& s = spec (p);
    if (s.unit == es3::Unit::Cents) return 260.0f;
    if (s.kind == es3::ParamKind::Float) return 200.0f;
    return juce::jlimit (30.0f, 500.0f, 3.5f * (s.max - s.min));
}

void Lcd::mouseDown (const juce::MouseEvent& e)
{
    if (menu && ! e.mods.isPopupMenu()) choiceMenu (param, box);
    else ParamControl::mouseDown (e);
}

void Lcd::draw (Graphics& g)
{
    auto t = textOf (param);
    if (spec (param).unit == es3::Unit::BendDown || spec (param).unit == es3::Unit::Voices
        || (spec (param).unit == es3::Unit::Semitones && spec (param).group == es3::Group::Global))
        t = t.upToFirstOccurrenceOf (" s", false, false);            // faixa do bend: so o numero, como no painel
    t = t.replace (" Hz", "Hz");
    const float cap = 5.9f, w = textWidth (t, cap, Face::Lcd), room = box.getWidth() - 3.0f;
    const float shift = param >= P::CtrlA && param < P::CtrlA + es3::kNumCtrlSlots ? 4.5f : 0.0f;      // centrado com a seta do menu
    const Point c (align == Align::Centre ? box.getCentreX() - shift : (align == Align::Left ? box.getX() + 2.5f : box.getRight() - 2.5f), box.getCentreY());
    if (w <= room) text (g, t, c, cap, col::lcdText, Face::Lcd, align);
    else
    {
        Graphics::ScopedSaveState state (g);                         // textos longos sao estreitados para caber
        g.addTransform (juce::AffineTransform::scale (room / w, 1.0f, c.x, c.y));
        text (g, t, c, cap, col::lcdText, Face::Lcd, align);
    }
}

void Radio::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, option < 0 ? (on (param) ? 0.0f : 1.0f) : (float) option);
    refresh();
}

// ==================================================================== sliders
void VSlider::orangeTrack (Graphics& g, float y, float height) const
{
    g.setColour (Colour (0xffcf9159));
    g.fillRect (Rect (x - 1.3f, y, 2.2f, height));
    g.setColour (Colour (0xffeecfab));
    g.fillRect (Rect (x + 0.9f, y, 1.0f, height));
}

void VSlider::draw (Graphics& g)
{
    const float y = yOf (param), centre = 0.5f * (top + bottom);
    if (upper >= 0)
    {
        const float yu = yOf (upper);
        orangeTrack (g, std::min (y, yu), std::fabs (y - yu));
        if (std::fabs (y - yu) < 0.5f) { sliderThumb (g, { x, y }, 6.0f, true); return; }
        for (bool isUpper : { true, false })
        {
            const float yy = isUpper ? yu : y;
            Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (Rect (x - 9, isUpper ? yy - 9 : yy, 18, 9).getSmallestIntegerContainer());
            sliderThumb (g, { x, yy }, 6.0f, true);
        }
        return;
    }
    if (kind == Kind::FromBottom) orangeTrack (g, y, bottom + 4.0f - y);
    if (kind == Kind::FromCentre) orangeTrack (g, std::min (y, centre), std::fabs (y - centre));
    sliderThumb (g, { x, y });
}

void VSlider::mouseDown (const juce::MouseEvent& e)
{
    const float my = at (e).y;
    both = upper >= 0 && ! e.mods.isPopupMenu() && my > yOf (upper) + 5.0f && my < yOf (param) - 5.0f;
    if (! both) { ParamControl::mouseDown (e); return; }
    grabLow = normalised (param); grabHigh = normalised (upper); grabY = my;
    begin (param); begin (upper);
}

void VSlider::mouseDrag (const juce::MouseEvent& e)
{
    if (both)
    {
        float d = (grabY - at (e).y) / (bottom - top);
        d = juce::jlimit (-grabLow, 1.0f - grabHigh, d);
        set (param, es3::fromNormalised (spec (param), grabLow + d));
        set (upper, es3::fromNormalised (spec (upper), grabHigh + d));
        refresh();
        tag (param, at (e));
        return;
    }
    ParamControl::mouseDrag (e);
    if (upper >= 0 && dragging >= 0 && normalised (param) > normalised (upper))       // as metades nao se cruzam: uma empurra a outra
    {
        const int other = dragging == param ? upper : param;
        setOnce (other, value (dragging));
        refresh();
    }
}

void VSlider::mouseUp (const juce::MouseEvent& e)
{
    if (both) { end (param); end (upper); both = false; services.hideTag(); }
    else ParamControl::mouseUp (e);
}

void VSlider::mouseDoubleClick (const juce::MouseEvent& e)
{
    ParamControl::mouseDoubleClick (e);
    if (upper >= 0) { setOnce (param, spec (param).def); setOnce (upper, spec (upper).def); }
}

// ==================================================================== mostrador de onda
WaveDial::WaveDial (Services& s, int oscillator, Point c)
    : ParamControl (s, Rect (76, 76).withCentre (c), P::osc (oscillator, P::OWave)), osc (oscillator), digi (P::osc (oscillator, P::ODigi)), centre (c)
{
    watch (digi);
}

int WaveDial::paramAt (Point p) const { return nameArea().contains (p) ? digi : param; }

float WaveDial::adjust (int p, float v) const
{
    if (p != param) return v;
    const float start = continuousStart();
    return v < start ? std::round (v) : v;             // formas fixas se encaixam; o trecho final e continuo
}

void WaveDial::drawBody (Graphics& g, Point c)
{
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillEllipse (Rect (76, 76).withCentre (c.translated (0.5f, 0.7f)));
    g.setColour (Colour (0xff57727d));
    g.fillEllipse (Rect (76, 76).withCentre (c.translated (-0.4f, -0.5f)));
    juce::ColourGradient back (Colour (0xff010d12), c.x, c.y - 37, Colour (0xff001620), c.x, c.y + 37, false);
    back.addColour (0.42, Colour (0xff011b25));
    back.addColour (0.80, Colour (0xff022c3b));
    g.setGradientFill (back);
    g.fillEllipse (Rect (74, 74).withCentre (c));
}

void WaveDial::draw (Graphics& g)
{
    const float v = value (param), start = continuousStart();
    const int fixed = v < start ? juce::roundToInt (v) : -1;
    struct Item { int step; Icon icon; float radius; };
    static const Item one[] = { { 1, Icon::Triangle, 29.0f }, { 2, Icon::Saw, 28.0f }, { 3, Icon::Square, 29.3f }, { 4, Icon::Pulse, 29.2f }, { 5, Icon::Sine, 27.6f } };
    static const Item two[] = { { 4, Icon::Triangle, 28.0f }, { 5, Icon::Saw, 28.0f }, { 6, Icon::Square, 27.5f } };
    auto colourFor = [&] (int step) { return step == fixed || (fixed < 0 && step == (int) start) ? col::lime : col::iconOff; };
    auto place = [&] (float step, float radius) { return polar (centre, radius, 180.0f + 30.0f * step); };

    // marcas do anel
    g.setColour (col::iconOff);
    for (int i = 0; i <= 11; ++i)
        g.drawLine ({ polar (centre, 18.8f, 180.0f + 30.0f * (float) i), polar (centre, 21.0f, 180.0f + 30.0f * (float) i) }, 0.8f);

    if (fixed < 0 && v > start + 0.02f)               // trecho continuo: FM (osc 1) ou largura de pulso (osc 2 e 3)
        arc (g, centre, 19.6f, 180.0f + 30.0f * start, 180.0f + 30.0f * v, 3.6f, col::lime);

    if (osc == 0)
    {
        for (const auto& i : one) icon (g, i.icon, place ((float) i.step, i.radius), i.icon == Icon::Saw ? 8.0f : 11.0f, 5.6f, colourFor (i.step), 1.05f);
        text (g, "FM", place (11.05f, 28.6f), 5.5f, colourFor (5), Face::Lcd);
    }
    else
    {
        for (const auto& i : two) icon (g, i.icon, place ((float) i.step, i.radius), i.icon == Icon::Saw ? 8.0f : 11.0f, 5.6f, colourFor (i.step), 1.05f);
        icon (g, Icon::Square, place (3.12f, 29.0f), 11.0f, 5.0f, colourFor (3), 1.05f);
        icon (g, Icon::Saw, place (1.92f, 29.0f), 8.0f, 5.4f, colourFor (2), 1.05f);
        const bool sync = fixed == 2 || fixed == 3;
        text (g, "sync", place (2.52f, 28.0f), 3.9f, sync ? col::lime : col::iconOff, Face::Lcd);
        text (g, osc == 1 ? "Ring" : "Noise", place (1.18f, 28.0f), 4.4f, colourFor (1), Face::Lcd);
        icon (g, Icon::ThinPulse, place (11.0f, 30.0f), 11.0f, 5.8f, colourFor ((int) start), 1.05f);
    }

    const auto name = String (es3::digiwaveNames()[(size_t) juce::jlimit (0, es3::kNumDigiwaves - 1, index (digi) - 1)]);
    text (g, name, centre.translated (0, 29.8f), 5.6f, colourFor (0), Face::Lcd);

    dialKnob (g, centre, 180.0f + 30.0f * (fixed >= 0 ? (float) fixed : v));
}

void WaveDial::digiMenu()
{
    juce::PopupMenu m;
    const auto& names = es3::digiwaveNames();
    for (int i = 0; i < es3::kNumDigiwaves; ++i)
    {
        if (i > 0 && i % 25 == 0) m.addColumnBreak();
        m.addItem (i + 1, String (i + 1) + "  " + String (names[(size_t) i]), true, index (digi) == i + 1);
    }
    services.showMenu (m, menuOptions (nameArea()), [this, safe = juce::Component::SafePointer<WaveDial> (this)] (int choice)
    {
        if (safe == nullptr || choice <= 0) return;
        setOnce (digi, (float) choice);
        setOnce (param, 0.0f);
    });
}

void WaveDial::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    if (e.mods.isPopupMenu()) { if (paramAt (p) == digi) digiMenu(); else ParamControl::mouseDown (e); return; }
    if (paramAt (p) == digi)                                   // o nome seleciona a Digiwave; arrastar troca de onda
    {
        if (index (param) != 0 || value (param) > 0.5f) setOnce (param, 0.0f);
        ParamControl::mouseDown (e);
        return;
    }
    if (p.getDistanceFrom (centre) > 21.5f)                    // clique em um icone
    {
        float a = juce::radiansToDegrees (std::atan2 (p.x - centre.x, centre.y - p.y)) - 180.0f;
        while (a < 0.0f) a += 360.0f;
        const float step = a / 30.0f;
        if (step > 11.5f) setOnce (param, 0.0f);
        else setOnce (param, step < continuousStart() + 0.5f ? std::round (step) : juce::jmin (step, es3::kWaveMax));
        refresh();
    }
    ParamControl::mouseDown (e);
}

// ==================================================================== botoes que acendem
void GlowButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, on (param) ? 0.0f : 1.0f);
    refresh();
}

void GlowButton::draw (Graphics& g)
{
    const bool lit = on (param);
    if (style == Style::Number)
    {
        const auto r = Rect (14.4f, 19.0f).withCentre (centre);
        g.setColour (Colour (0xff4a626c));
        g.fillRoundedRectangle (r, 3.4f);
        g.setGradientFill (juce::ColourGradient (Colour (0xff61767f), r.getX(), r.getY(), Colour (0xff7e939b), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r.reduced (1.0f), 2.7f);
        g.setColour (Colour (0xffa9bac0));
        g.drawRoundedRectangle (r.reduced (1.4f), 2.6f, 0.6f);
        if (lit) text (g, label, centre.translated (0.0f, 0.0f), 11.0f, col::lime.withAlpha (0.35f), Face::VectorBold);
        text (g, label, centre, 10.0f, lit ? Colour (0xff74c43c) : Colour (0xff42565f), Face::VectorBold);
    }
    else if (style == Style::Filter)
    {
        Graphics::ScopedSaveState state (g);
        g.addTransform (juce::AffineTransform::rotation (juce::degreesToRadians (-45.0f), centre.x, centre.y));
        const auto r = Rect (32.0f, 15.0f).withCentre (centre);
        g.setColour (Colour (0xffc6d3d7));
        g.fillRoundedRectangle (r.translated (0.4f, 0.8f), 2.0f);
        g.setGradientFill (juce::ColourGradient (Colour (0xff4c626c), r.getX(), r.getY(), Colour (0xff7d9199), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (Colour (0xff3d525b));
        g.drawRoundedRectangle (r, 2.0f, 0.8f);
        text (g, label, centre, 7.4f, lit ? Colour (0xff78c652) : Colour (0xff3b4e57), Face::VectorBold);
    }
    else
    {
        const auto r = Rect (32.0f, 10.4f).withCentre (centre);
        g.setColour (Colour (0xffb9cacf));
        g.drawRoundedRectangle (r.translated (0.3f, 0.6f), 2.6f, 0.8f);
        g.setColour (Colour (0xff4b6871));
        g.drawRoundedRectangle (r, 2.6f, 0.8f);
        text (g, textOf (param), centre, 5.4f, Colour (0xff2c4650), Face::Label);
    }
}

void EnvLetter::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, on (param) ? 0.0f : 1.0f);
    refresh();
}

void EnvLetter::draw (Graphics& g)
{
    g.setColour (Colour (0x885f7a84));
    g.drawRoundedRectangle (Rect (11.4f, 9.4f).withCentre (centre), 2.4f, 0.7f);
    text (g, on (param) ? "R" : "D", centre, 5.4f, Colour (0xff3a525c), Face::Label);
}

// ==================================================================== Blend e correntes
namespace
{
constexpr float kBlendRadius = 89.5f, kBlendAngle = 22.8f;
const Point kFilterCentre { 399.0f, 165.0f };
}

BlendArc::BlendArc (Services& s) : ParamControl (s, { 358, 68, 82, 22 }, P::FltBlend) {}

void BlendArc::draw (Graphics& g)
{
    sliderThumb (g, polar (kFilterCentre, kBlendRadius, kBlendAngle * value (param)), 4.6f);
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
    services.showTag (at (e), String (spec (first).name) + ":  " + textOf (first) + "    " + String (spec (second).name) + ":  " + textOf (second));
}

void ChainLink::mouseUp (const juce::MouseEvent&)
{
    if (! active) return;
    active = false;
    end (first); end (second);
    services.hideTag();
}

// ==================================================================== triangulo e quadrado
PadControl::PadControl (Services& s, Rect area, int fieldX, int fieldY) : Control (s, area), fx (fieldX), fy (fieldY) {}

int PadControl::point() const
{
    if (index (P::VecMode) == 0) return 0;
    return juce::jlimit (1, index (P::VecCount), index (P::VecSelected)) - 1;
}

void PadControl::refresh()
{
    const int p = point();
    const float x = value (paramX()), y = value (paramY());
    if (p != seenPoint || x != seenX || y != seenY) { seenPoint = p; seenX = x; seenY = y; repaint(); }
}

void PadControl::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        const int px = paramX(), py = paramY();
        m.addItem (1, "Ponto " + String (point() + 1) + ":  x = " + textOf (px) + "   y = " + textOf (py), false);
        m.addSeparator();
        m.addItem (2, utf8 ("Restaurar posição padrão"));
        m.addItem (3, utf8 ("Digitar x…"));
        m.addItem (4, utf8 ("Digitar y…"));
        if (auto h = services.hostMenu (px); h.getNumItems() > 0) m.addSubMenu (utf8 ("Automação de x (host)"), h);
        if (auto h = services.hostMenu (py); h.getNumItems() > 0) m.addSubMenu (utf8 ("Automação de y (host)"), h);
        const auto area = getBounds().toFloat();
        services.showMenu (m, menuOptions (area), [this, px, py, area, safe = juce::Component::SafePointer<PadControl> (this)] (int choice)
        {
            if (safe == nullptr) return;
            const auto box = Rect (44, 13).withCentre (area.getCentre());
            if (choice == 2) { setOnce (px, spec (px).def); setOnce (py, spec (py).def); }
            if (choice == 3) typeValue (px, box);
            if (choice == 4) typeValue (py, box);
        });
        return;
    }
    dragX = paramX(); dragY = paramY();
    begin (dragX); begin (dragY);
    move (e);
}

void PadControl::move (const juce::MouseEvent& e)
{
    float x = 0, y = 0;
    fromPanel (at (e), x, y);
    set (dragX, x);
    set (dragY, y);
    refresh();
}

void PadControl::mouseDrag (const juce::MouseEvent& e) { if (dragX >= 0) move (e); }

void PadControl::mouseUp (const juce::MouseEvent&)
{
    if (dragX < 0) return;
    end (dragX); end (dragY);
    dragX = dragY = -1;
}

void PadControl::mouseDoubleClick (const juce::MouseEvent&)
{
    setOnce (paramX(), spec (paramX()).def);
    setOnce (paramY(), spec (paramY()).def);
}

void PadControl::drawHandle (Graphics& g, Point p) const
{
    const auto r = Rect (8.4f, 8.4f).withCentre (p);
    juce::Path box, dashed;
    box.addRectangle (r);
    const float dashes[] = { 2.0f, 1.2f };
    juce::PathStrokeType (1.0f).createDashedStroke (dashed, box, dashes, 2);
    g.setColour (Colour (0xff3a9db4));
    g.fillPath (dashed);
    g.setColour (col::lime);
    g.fillEllipse (Rect (3.6f, 3.6f).withCentre (p));
}

void TrianglePad::fromPanel (Point p, float& x, float& y) const
{
    x = juce::jlimit (0.0f, 1.0f, (p.x - left) / (right - left));
    const float half = 0.5f * x;
    y = juce::jlimit (0.5f - half, 0.5f + half, (p.y - bottom) / (top - bottom));
}

void TrianglePad::draw (Graphics& g)
{
    const Point a (left, 0.5f * (top + bottom)), b (right, top), c (right, bottom);
    juce::Path t;
    t.addTriangle (a.x, a.y, b.x, b.y, c.x, c.y);
    g.setColour (Colour (0xff3f6b79));
    g.strokePath (t, juce::PathStrokeType (1.0f));
    for (auto p : { a, b, c })
    {
        g.setColour (col::navy);
        g.fillEllipse (Rect (4.0f, 4.0f).withCentre (p));
        g.setColour (Colour (0xff5c8a99));
        g.drawEllipse (Rect (4.0f, 4.0f).withCentre (p), 0.9f);
    }
    drawHandle (g, toPanel (value (paramX()), value (paramY())));
}

void SquarePad::draw (Graphics& g)
{
    const Rect r (left, top, right - left, bottom - top);
    g.setColour (Colour (0xff3b626e));
    g.drawLine (r.getCentreX(), top, r.getCentreX(), bottom, 1.0f);
    g.drawLine (left, r.getCentreY(), right, r.getCentreY(), 1.0f);
    g.setColour (Colour (0xff5b8390));
    g.drawRect (r, 1.1f);
    for (auto p : { r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight() })
    {
        g.setColour (col::navy);
        g.fillEllipse (Rect (4.2f, 4.2f).withCentre (p));
        g.setColour (Colour (0xff6c96a3));
        g.drawEllipse (Rect (4.2f, 4.2f).withCentre (p), 0.9f);
    }
    drawHandle (g, toPanel (value (paramX()), value (paramY())));
}

// ==================================================================== RND
namespace
{
const Rect kRandomSlider { 362.0f, 266.4f, 56.0f, 0.0f };        // curso do botao deslizante
const Rect kRandomMenu { 465.0f, 261.6f, 64.0f, 9.8f };
}

RandomBar::RandomBar (Services& s) : Control (s, { 314, 259, 217, 16 }), rng ((std::uint32_t) juce::Random::getSystemRandom().nextInt()) {}

void RandomBar::draw (Graphics& g)
{
    const auto state = services.processor.uiState();
    radio (g, { 320.6f, 266.6f }, pressed);
    sliderThumb (g, { kRandomSlider.getX() + kRandomSlider.getWidth() * state.rndAmount, 266.6f }, 4.6f);
    const auto& names = es3::randomGroupNames();
    const auto name = String (names[(size_t) juce::jlimit (0, (int) names.size() - 1, state.rndGroup)]);
    const auto c = kRandomMenu.withTrimmedLeft (10.0f).getCentre();
    const float w = textWidth (name, 5.8f, Face::Lcd), room = 51.0f;
    Graphics::ScopedSaveState save (g);
    if (w > room) g.addTransform (juce::AffineTransform::scale (room / w, 1.0f, c.x, c.y));
    text (g, name, c, 5.8f, col::lcdText, Face::Lcd);
}

void RandomBar::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    if (p.x >= kRandomMenu.getX() - 2)
    {
        juce::PopupMenu m;
        const auto& names = es3::randomGroupNames();
        const int current = services.processor.uiState().rndGroup;
        for (int i = 0; i < (int) names.size(); ++i) m.addItem (i + 1, String (names[(size_t) i]), true, i == current);
        services.showMenu (m, menuOptions (kRandomMenu), [this, safe = juce::Component::SafePointer<RandomBar> (this)] (int choice)
        {
            if (safe == nullptr || choice <= 0) return;
            auto s = services.processor.uiState();
            s.rndGroup = choice - 1;
            services.processor.setUiState (s);
            repaint();
        });
    }
    else if (p.x >= kRandomSlider.getX() - 8 && p.x <= kRandomSlider.getRight() + 8) { sliding = true; mouseDrag (e); }
    else if (p.x < 345)
    {
        pressed = true;
        const auto s = services.processor.uiState();
        auto patch = services.processor.getPatch();
        es3::randomise (patch, s.rndGroup, s.rndAmount * s.rndAmount, rng);
        services.processor.setPatch (patch);
        repaint();
    }
}

void RandomBar::mouseDrag (const juce::MouseEvent& e)
{
    if (! sliding) return;
    auto s = services.processor.uiState();
    s.rndAmount = juce::jlimit (0.0f, 1.0f, (at (e).x - kRandomSlider.getX()) / kRandomSlider.getWidth());
    services.processor.setUiState (s);
    services.showTag (at (e), "RND Int:  " + String (juce::roundToInt (s.rndAmount * 100.0f)) + "%");
    repaint();
}

void RandomBar::mouseUp (const juce::MouseEvent&)
{
    if (sliding) services.hideTag();
    pressed = sliding = false;
    repaint();
}

} // namespace ui
