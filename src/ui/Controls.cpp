#include "Controls.h"

#include "Commands.h"
#include "Modern.h"
#include "dsp/Digiwaves.h"
#include "presets/Randomise.h"

namespace ui
{

namespace P = es3::P;

bool Motion::step (bool on, double now, float seconds)
{
    const float goal = on ? 1.0f : 0.0f, elapsed = last > 0.0 ? (float) juce::jlimit (0.0, 0.1, now - last) : 0.0f;
    last = now;
    if (phase == goal) return false;
    if (seconds <= 0.0f) phase = goal;
    else phase = juce::jlimit (0.0f, 1.0f, phase + (on ? elapsed : -elapsed) / seconds);
    return true;
}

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
    g.addTransform (juce::AffineTransform::translation ((float) -getX(), (float) (shift - getY())));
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
        .withTargetScreenArea (parent->localAreaToGlobal (onPanel (area).getSmallestIntegerContainer()));
}

void Control::typeValue (int p, Rect area)
{
    services.typeText (onPanel (area), textOf (p), [this, p, safe = juce::Component::SafePointer<Control> (this)] (const String& typed)
    {
        float v = 0.0f;
        if (safe == nullptr || ! services.processor.param (p).parse (typed, v)) return false;
        setOnce (p, v);
        return true;
    });
}

void Control::showValueOf (int p) { services.showValue (onPanel (valueArea (p)), { { String (spec (p).name), textOf (p) } }); }

void addBandMenu (juce::PopupMenu& m, int current)
{
    const String names[] { say ("Automática  (shelf só com o Cut no máximo)", "Automatic  (shelf only with Cut at maximum)"), say ("Pico largo", "Wide peak"),
                           say ("Pico estreito", "Narrow peak"), say ("Shelf  (tudo acima de 8 kHz)", "Shelf  (everything above 8 kHz)") };
    juce::PopupMenu bands;
    for (int i = 0; i < (int) std::size (names); ++i) bands.addItem (kBandItem + i, names[i], true, i == current);
    m.addSubMenu (say ("Banda", "Band"), bands);
}

void Control::paramMenu (int p, Rect area)
{
    const int band = es3::P::bandOf (p);
    juce::PopupMenu m;
    const auto& s = spec (p);
    auto& parameter = services.processor.param (p);
    m.addItem (1, String (s.name) + "  =  " + textOf (p), false);
    m.addSeparator();
    m.addItem (2, say ("Restaurar valor padrão  (", "Reset to default  (") + parameter.text (services.prefs.defaultOf (p)) + ")");
    if (s.kind != es3::ParamKind::Toggle) m.addItem (3, say ("Digitar valor…", "Type a value…"));
    m.addItem (4, say ("Copiar valor", "Copy value"));
    float pasted = 0.0f;
    const bool canPaste = parameter.parse (juce::SystemClipboard::getTextFromClipboard().substring (0, 40), pasted);
    m.addItem (5, say ("Colar valor", "Paste value"), canPaste);
    if (band >= 0)
    {
        m.addSeparator();
        addBandMenu (m, index (band));
    }
    m.addSeparator();
    auto& processor = services.processor;
    m.addItem (6, say ("Desfazer", "Undo") + (processor.canUndo() ? ": " + processor.undoName() : String()), processor.canUndo());
    m.addItem (7, say ("Refazer", "Redo") + (processor.canRedo() ? ": " + processor.redoName() : String()), processor.canRedo());
    if (auto host = services.hostMenu (p); host.getNumItems() > 0)
    {
        m.addSeparator();
        m.addSubMenu (say ("Automação (host)", "Automation (host)"), host);
    }
    press (p, true);
    services.showMenu (m, menuOptions (area), [this, p, area, pasted, band, safe = juce::Component::SafePointer<Control> (this)] (int choice)
    {
        if (safe == nullptr) return;
        menuClosed (p);
        if (choice >= kBandItem && band >= 0) setOnce (band, (float) (choice - kBandItem));
        if (choice == 2) setOnce (p, services.prefs.defaultOf (p));
        if (choice == 3) typeValue (p, area);
        if (choice == 4) juce::SystemClipboard::copyTextToClipboard (textOf (p));
        if (choice == 5) setOnce (p, pasted);
        if (choice == 6) services.processor.undo();
        if (choice == 7) services.processor.redo();
    });
}

void Control::choiceMenu (int p, Rect area)
{
    if (spec (p).unit == es3::Unit::CtrlNumber) { controllerMenu (p, area); return; }
    juce::PopupMenu m;
    const auto& s = spec (p);
    const int current = index (p), first = (int) s.min, count = (int) s.max - first + 1;
    const int rows = juce::jmin (count > 31 ? (count + 1) / 2 : count, services.menuRows());       // nunca mais alto que a tela
    for (int i = 0; i < count; ++i)
    {
        if (i > 0 && i % rows == 0) m.addColumnBreak();
        m.addItem (1 + i, services.processor.param (p).text ((float) (first + i)), true, first + i == current);
    }
    press (p, true);
    services.showMenu (m, menuOptions (area).withInitiallySelectedItem (1 + current - first), [this, p, first, safe = juce::Component::SafePointer<Control> (this)] (int choice)
    {
        if (safe == nullptr) return;
        menuClosed (p);
        if (choice > 0) setOnce (p, (float) (choice - 1 + first));
    });
}

// Ctrl A a F: Learn, os controles mais usados e a lista completa em quatro blocos.
void Control::controllerMenu (int p, Rect area)
{
    constexpr int kLearn = 1000;
    juce::PopupMenu m;
    const int current = index (p);
    auto add = [&] (juce::PopupMenu& menu, int cc) { menu.addItem (1 + cc, services.processor.param (p).text ((float) cc), true, cc == current); };
    m.addItem (kLearn, services.learning == p ? say ("Cancelar Learn", "Cancel Learn") : String ("Learn"));
    m.addSeparator();
    for (int cc : { 1, 2, 4, 7, 10, 11, 64, 71, 72, 73, 74, 91, 93 }) add (m, cc);
    m.addSeparator();
    for (auto [first, last] : { std::pair { 1, 31 }, { 33, 63 }, { 64, 95 }, { 96, 119 } })          // 0 e 32 escolhem bancos; 120 a 127 sao mensagens de modo
    {
        juce::PopupMenu block;
        for (int cc = first; cc <= last; ++cc)
        {
            if (cc == (first + last) / 2 + 1) block.addColumnBreak();
            add (block, cc);
        }
        m.addSubMenu (String (first) + utf8 (" – ") + String (last), block, true, nullptr, current >= first && current <= last);
    }
    services.showMenu (m, menuOptions (area), [this, p, area, safe = juce::Component::SafePointer<Control> (this)] (int choice)
    {
        if (safe == nullptr || choice <= 0) return;
        const bool cancel = services.learning == p;
        services.learning = -1;
        services.hideValue (0.0);
        if (choice != kLearn) { setOnce (p, (float) (choice - 1)); return; }
        if (cancel) return;
        services.processor.clearLastController();
        services.learning = p;
        services.showValue (onPanel (area), { { "Learn", say ("mova um controle MIDI", "move a MIDI control") } });
        services.hideValue (6.0);
    });
}

// ==================================================================== ParamControl
float ParamControl::knobTravel (float pixels) const
{
    constexpr float factor[] = { 2.0f, 1.0f, 0.55f };
    return pixels * factor[(size_t) juce::jlimit (0, 2, services.prefs.knobSpeed)];
}

float ParamControl::travel (int p) const
{
    const auto& s = spec (p);
    if (s.kind == es3::ParamKind::Float) return knobTravel (170.0f);
    return knobTravel (juce::jlimit (30.0f, 400.0f, 4.0f * (s.max - s.min)));
}

void ParamControl::nudge (int p, float steps, bool fine)
{
    const auto& s = spec (p);
    if (s.kind != es3::ParamKind::Float) setOnce (p, value (p) + steps, true);
    else setOnce (p, adjust (p, es3::fromNormalised (s, normalised (p) + steps * (fine ? 0.002f : 0.02f))), true);
}

void ParamControl::mouseDown (const juce::MouseEvent& e)
{
    const int p = paramAt (at (e));
    if (p < 0) return;
    if (e.mods.isPopupMenu()) { paramMenu (p, menuArea (p)); return; }
    dragging = p;
    press (p);
    position = normalised (p);
    last = e.position;
    begin (p);
    if (! showsOwnValue()) showValueOf (p);
}

void ParamControl::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0) return;
    const auto moved = e.position - last, along = direction();
    position += (moved.x * along.x + moved.y * along.y) / travel (dragging) * (e.mods.isShiftDown() ? 0.1f : 1.0f);
    last = e.position;
    set (dragging, adjust (dragging, es3::fromNormalised (spec (dragging), juce::jlimit (0.0f, 1.0f, position))));
    refresh();
    if (! showsOwnValue()) showValueOf (dragging);
}

void ParamControl::mouseUp (const juce::MouseEvent&)
{
    mouseReleased();
    if (dragging < 0) return;
    end (dragging);
    dragging = -1;
    services.hideValue();
}

void ParamControl::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (const int p = paramAt (at (e)); p >= 0 && ! e.mods.isPopupMenu()) setOnce (p, services.prefs.defaultOf (p));
}

void ParamControl::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const int p = paramAt (at (e));
    if (p < 0 || w.deltaY == 0.0f || dragging >= 0 || ! services.prefs.wheel) return;
    wheelRest += w.deltaY * (w.isReversed ? -1.0f : 1.0f) * 4.0f;          // um "clique" da roda vale cerca de 1
    const bool stepped = spec (p).kind != es3::ParamKind::Float;
    const float steps = stepped ? (float) (int) wheelRest : wheelRest;
    if (steps == 0.0f) return;
    wheelRest -= steps;
    nudge (p, steps, e.mods.isShiftDown());
    refresh();
    if (! showsOwnValue()) { showValueOf (p); services.hideValue(); }
}

// ==================================================================== pecas
bool RingKnobControl::animate (double now, bool instantly)
{
    if (power < 0 || ! closing.step (! on (power), now, instantly ? 0.0f : (on (power) ? 1.05f : 0.75f))) return false;
    repaint();
    return true;
}

void RingKnobControl::draw (Graphics& g)
{
    knob.closed = closing.position();
    ringKnobValue (g, knob, scale == Scale::Semitones ? value (param) * 3.75f : -135.0f + 270.0f * normalised (param));
}

float Lcd::travel (int p) const
{
    const auto& s = spec (p);
    if (s.unit == es3::Unit::Cents) return knobTravel (260.0f);
    if (s.kind == es3::ParamKind::Float) return knobTravel (200.0f);
    return knobTravel (juce::jlimit (30.0f, 500.0f, 3.5f * (s.max - s.min)));
}

void Lcd::mouseDown (const juce::MouseEvent& e)
{
    if (menu && ! e.mods.isPopupMenu()) choiceMenu (param, box);
    else ParamControl::mouseDown (e);
}

void Lcd::refresh()
{
    ParamControl::refresh();
    const bool lit = services.learning == param && juce::Time::getMillisecondCounter() % 900 < 600;
    if ((services.learning == param) != waiting || lit != blink) { waiting = services.learning == param; blink = lit; repaint(); }
}

void Lcd::draw (Graphics& g)
{
    if (waiting)
    {
        if (blink) text (g, "Learn", box.getCentre(), 7.0f, Colour (0xffffb04a), Face::Lcd);
        return;
    }
    auto t = textOf (param);
    if (spec (param).unit == es3::Unit::BendDown || spec (param).unit == es3::Unit::Voices
        || (spec (param).unit == es3::Unit::Semitones && spec (param).group == es3::Group::Global))
        t = t.upToFirstOccurrenceOf (" s", false, false);            // faixa do bend: so o numero, como no painel
    t = t.replace (" Hz", "Hz");
    const Point c (align == Align::Centre ? box.getCentreX() : (align == Align::Left ? box.getX() + 2.5f : box.getRight() - 2.5f), box.getCentreY());
    text (g, t, c, 7.0f, col::lcdText(), Face::Lcd, align, 0.0f, box.getWidth() - 3.0f);
}

void Radio::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, option < 0 ? (on (param) ? 0.0f : 1.0f) : (float) option);
    refresh();
}

// ==================================================================== sliders
void VSlider::draw (Graphics& g)
{
    const Pixels px (g);
    const float y = yOf (param), centre = place::sliderCentre;
    auto fill = [&] (float from, float to)                          // dentro do risco escuro do trilho
    {
        g.setColour (look().value);
        g.fillRect (Rect::leftTopRightBottom (px (px (x) - 1.0f), px (std::min (from, to)), px (px (x) + 1.0f), px (std::max (from, to))));
    };
    if (upper >= 0)
    {
        const float yu = yOf (upper);
        fill (y, yu);
        if (std::fabs (y - yu) < 0.5f) { sliderThumb (g, { x, y }, 6.0f, true); return; }
        for (bool isUpper : { true, false })
        {
            const float yy = px (isUpper ? yu : y);
            Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (Rect (x - 9, isUpper ? yy - 9 : yy, 18, 9).getSmallestIntegerContainer());
            sliderThumb (g, { x, yy }, 6.0f, true);
        }
        return;
    }
    if (kind == Kind::FromBottom) fill (y, place::sliderBottom);
    if (kind == Kind::FromCentre) fill (y, centre);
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
        float d = (grabY - at (e).y) / travel (param);
        d = juce::jlimit (-grabLow, 1.0f - grabHigh, d);
        set (param, es3::fromNormalised (spec (param), grabLow + d));
        set (upper, es3::fromNormalised (spec (upper), grabHigh + d));
        refresh();
        services.showValue (onPanel (area()), { { String (spec (param).name), textOf (param) }, { String (spec (upper).name), textOf (upper) } });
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
    if (both) { end (param); end (upper); both = false; services.hideValue(); }
    else ParamControl::mouseUp (e);
}

void VSlider::mouseDoubleClick (const juce::MouseEvent& e)
{
    ParamControl::mouseDoubleClick (e);
    if (upper < 0) return;
    const ES3Processor::ChangeGroup together (services.processor, String (spec (param).name));
    setOnce (param, services.prefs.defaultOf (param));
    setOnce (upper, services.prefs.defaultOf (upper));
}

// ==================================================================== mostrador de onda
WaveDial::WaveDial (Services& s, int oscillator)
    : ParamControl (s, Rect (78, 78).withCentre (place::dial[oscillator]), P::osc (oscillator, P::OWave)), osc (oscillator), digi (P::osc (oscillator, P::ODigi)), centre (place::dial[oscillator])
{
    watch (digi);
}

int WaveDial::paramAt (Point p) const { return nameArea().contains (p) ? digi : param; }

float WaveDial::adjust (int p, float v) const
{
    if (p == digi) return juce::jlimit (1.0f, (float) services.processor.digiwaveCount (osc), v);        // um banco importado pode ter menos ondas
    const float start = continuousStart();
    return v < start ? std::round (v) : v;             // formas fixas se encaixam; o trecho final e continuo
}

void WaveDial::refresh()
{
    ParamControl::refresh();
    const auto name = services.processor.digiwaveName (osc, index (digi));
    const bool missing = services.processor.digiwaveMissing (osc);
    if (name != seenName || missing != seenMissing) { seenName = name; seenMissing = missing; repaint(); }
}

bool WaveDial::animate (double now, bool instantly)
{
    const bool open = on (P::osc (osc, P::OOn));
    if (! closing.step (! open, now, instantly ? 0.0f : (open ? 1.05f : 0.75f))) return false;
    repaint();
    return true;
}

void WaveDial::draw (Graphics& g)
{
    const Pixels px (g);
    const auto& skin = look();
    const auto c = px (centre);
    const float v = value (param), start = continuousStart();
    const int fixed = v < start ? juce::roundToInt (v) : -1;
    const bool sweeping = fixed < 0;                               // trecho continuo: FM (osc 1) ou largura de pulso (osc 2 e 3)
    struct Item { int step; Icon icon; float radius; };
    static const Item one[] = { { 1, Icon::Triangle, 29.0f }, { 2, Icon::Saw, 28.0f }, { 3, Icon::Square, 29.3f }, { 4, Icon::Pulse, 29.2f }, { 5, Icon::Sine, 27.6f } };
    static const Item two[] = { { 4, Icon::Triangle, 28.0f }, { 5, Icon::Saw, 28.0f }, { 6, Icon::Square, 27.5f } };
    auto colourFor = [&] (int step) { return step == fixed || (sweeping && step == (int) start) ? skin.lit : skin.glyph; };
    auto spot = [&] (float step, float radius) { return polar (c, radius, 180.0f + 30.0f * step); };

    shutters (g, c, place::dialRadius, 17.8f, closing.position());

    // ---- marcas das formas fixas e meia-lua do trecho continuo
    for (int i = 0; i <= (int) start; ++i)
    {
        g.setColour (colourFor (i));
        g.drawLine ({ spot ((float) i, 17.6f), spot ((float) i, 21.4f) }, px.line (1.0f));
    }
    auto crescent = [&] (float from, float to, Colour colour)
    {
        juce::Path p;
        const int steps = 40;
        for (int side : { 0, 1 })
            for (int i = 0; i <= steps; ++i)
            {
                const float t = side == 0 ? (float) i / steps : 1.0f - (float) i / steps, a = from + t * (to - from);
                const float whole = (a - (180.0f + 30.0f * start)) / (500.0f - (180.0f + 30.0f * start));       // termina em 140 graus
                const float width = 3.6f * std::sin (juce::MathConstants<float>::pi * std::pow (juce::jlimit (0.0f, 1.0f, 0.30f + 0.70f * whole), 1.15f));
                const auto q = polar (c, side == 0 ? 17.0f : 17.6f + width, a);
                if (side == 0 && i == 0) p.startNewSubPath (q); else p.lineTo (q);
            }
        p.closeSubPath();
        g.setColour (colour);
        g.fillPath (p);
    };
    const float first = 180.0f + 30.0f * start;
    crescent (first, 500.0f, skin.horn);
    if (sweeping && v > start + 0.02f) crescent (first, juce::jmin (500.0f, 180.0f + 30.0f * v), skin.lit);

    // ---- icones
    auto draw = [&] (const Item& i) { icon (g, i.icon, spot ((float) i.step, i.radius), i.icon == Icon::Saw ? 8.0f : 11.0f, 5.6f, colourFor (i.step), 1.0f); };
    if (osc == 0)
    {
        for (const auto& i : one) draw (i);
        text (g, "FM", spot (10.7f, 28.4f), 6.0f, sweeping ? skin.lit : skin.glyph, Face::Lcd);
    }
    else
    {
        for (const auto& i : two) draw (i);
        icon (g, Icon::Square, spot (3.12f, 29.0f), 11.0f, 5.0f, colourFor (3), 1.0f);
        icon (g, Icon::Saw, spot (1.92f, 29.0f), 8.0f, 5.4f, colourFor (2), 1.0f);
        text (g, "sync", spot (2.52f, 27.6f), 5.0f, fixed == 2 || fixed == 3 ? skin.lit : skin.glyph, Face::Lcd);
        text (g, osc == 1 ? "Ring" : "Noise", spot (1.18f, 28.0f), 5.0f, colourFor (1), Face::Lcd, Align::Centre, 0.0f, 13.5f);
        icon (g, Icon::ThinPulse, spot (11.0f, 30.0f), 11.0f, 5.8f, colourFor ((int) start), 1.0f);
    }

    // ---- Digiwave. Ambar: a onda pedida pelo preset ainda nao foi importada, e uma nativa toca no lugar
    const auto name = seenName.isNotEmpty() ? seenName : services.processor.digiwaveName (osc, index (digi));
    text (g, name, c.translated (0, 29.8f), 6.0f, seenMissing ? Colour (darkSkin() ? 0xffb05a00u : 0xffffa63du) : colourFor (0), Face::Lcd, Align::Centre, 0.0f, 40.0f);

    dialKnob (g, centre, 180.0f + 30.0f * (fixed >= 0 ? (float) fixed : v));
}

void WaveDial::mouseUp (const juce::MouseEvent& e)
{
    const bool clickedName = dragging == digi && ! e.mouseWasDraggedSinceMouseDown();
    ParamControl::mouseUp (e);
    if (clickedName) digiwaveMenu();
}

void WaveDial::digiwaveMenu()
{
    services.commands().digiwaveMenu (osc, menuOptions (nameArea()));
}

void WaveDial::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    if (e.mods.isPopupMenu()) { if (paramAt (p) == digi) digiwaveMenu(); else ParamControl::mouseDown (e); return; }
    if (paramAt (p) == digi)                                   // o nome poe a Digiwave em uso; arrastar troca de onda, um clique abre a lista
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

// ==================================================================== botoes
void NumberButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, on (param) ? 0.0f : 1.0f);
    refresh();
}

void NumberButton::draw (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto r = px (Rect (15, 20).withCentre (centre));
    if (modernSkin()) { modern::key (g, r, 4.0f, on (param)); text (g, String (label), r.getCentre(), 10.0f, on (param) ? juce::Colours::white : look().off, Face::Title); return; }
    g.setColour (metal (0xffa9bac0));
    g.fillRoundedRectangle (r.translated (0.0f, one), 4.0f);
    g.setColour (metal (0xff43595f));
    g.fillRoundedRectangle (r, 4.0f);
    g.setGradientFill (juce::ColourGradient (metal (0xff64787f), 0, r.getY(), metal (0xff80929a), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r.reduced (one), 3.2f);
    text (g, String (label), r.getCentre(), 11.0f, on (param) ? look().on : look().off, Face::VectorBold);
}

void EnvLetter::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) paramMenu (param, getBounds().toFloat());
    else setOnce (param, on (param) ? 0.0f : 1.0f);
    refresh();
}

void EnvLetter::draw (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto r = px (Rect (13, 10).withCentre (centre));
    if (modernSkin()) { modern::key (g, r, 2.6f, false); text (g, on (param) ? "R" : "D", r.getCentre(), 6.0f, look().value, Face::Heavy); return; }
    g.setColour (metal (0xfff4f8f9).withAlpha (0.8f));
    g.drawRoundedRectangle (r.reduced (0.5f * one).translated (one, one), 3.0f, one);
    g.setColour (metal (0xff7598a4));
    g.drawRoundedRectangle (r.reduced (0.5f * one), 3.0f, one);
    text (g, on (param) ? "R" : "D", centre, 7.0f, ink (0xff43565e), Face::Label);
}

void Brand::draw (Graphics& g)
{
    const auto c = place::brand.getCentre();
    if (modernSkin()) { text (g, "es3", c, 14.5f, over ? look().value : Colour (0xfff0f5f9), Face::Title); return; }
    if (over) text (g, "es3", c, 13.6f, darkSkin() ? Colour (0xff9be04a) : Colour (0xff4ea51c), Face::VectorBold);
    else      text (g, "es3", c, 13.6f, darkSkin() ? Colour (0xff6d8b9a) : Colour (0xff4b626c), Face::VectorBold);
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

// Texto claro sobre um retangulo translucido, como no ES2.
void PadControl::drawNumber (Graphics& g, const String& s, Point c, Align align)
{
    const float w = textWidth (s, 6.4f, Face::Ui) + 4.0f, x = align == Align::Left ? c.x : (align == Align::Right ? c.x - w : c.x - 0.5f * w);
    const auto box = Pixels (g) (Rect (x, c.y - 4.6f, w, 9.2f));
    g.setColour (darkSkin() ? Colour (0xb3f2f6f7) : Colour (0x8c54707c));
    g.fillRoundedRectangle (box, 1.6f);
    text (g, s, box.getCentre(), 6.4f, darkSkin() ? Colour (0xff12303c) : Colour (0xffeaf1f3), Face::Ui);
}

void PadControl::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        const int px = paramX(), py = paramY();
        m.addItem (1, say ("Ponto ", "Point ") + String (point() + 1) + ":  x = " + textOf (px) + "   y = " + textOf (py), false);
        m.addSeparator();
        m.addItem (2, say ("Restaurar posição padrão", "Reset to default position"));
        m.addItem (3, say ("Digitar x…", "Type x…"));
        m.addItem (4, say ("Digitar y…", "Type y…"));
        if (auto h = services.hostMenu (px); h.getNumItems() > 0) m.addSubMenu (say ("Automação de x (host)", "Automation of x (host)"), h);
        if (auto h = services.hostMenu (py); h.getNumItems() > 0) m.addSubMenu (say ("Automação de y (host)", "Automation of y (host)"), h);
        const auto area = getBounds().toFloat();
        services.showMenu (m, menuOptions (area), [this, px, py, area, safe = juce::Component::SafePointer<PadControl> (this)] (int choice)
        {
            if (safe == nullptr) return;
            const auto box = Rect (44, 13).withCentre (area.getCentre());
            if (choice == 2) { const ES3Processor::ChangeGroup together (services.processor, String (spec (px).name)); setOnce (px, services.prefs.defaultOf (px)); setOnce (py, services.prefs.defaultOf (py)); }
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
    repaint();
}

void PadControl::mouseDoubleClick (const juce::MouseEvent&)
{
    const ES3Processor::ChangeGroup together (services.processor, String (spec (paramX()).name));
    setOnce (paramX(), services.prefs.defaultOf (paramX()));
    setOnce (paramY(), services.prefs.defaultOf (paramY()));
}

void PadControl::drawNode (Graphics& g, Point p) const
{
    const Pixels px (g);
    const auto c = Point (px.mid (p.x), px.mid (p.y));
    g.setColour (look().glassMid);
    g.fillEllipse (Rect (4.6f, 4.6f).withCentre (c));
    g.setColour (look().node);
    g.drawEllipse (Rect (4.6f, 4.6f).withCentre (c), px.line (1.0f));
}

void PadControl::drawHandle (Graphics& g) const                              // quadrado tracejado com o ponto verde
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto p = toPanel (value (paramX()), value (paramY()));
    const Point c (px.mid (p.x), px.mid (p.y));
    g.setColour (darkSkin() ? Colour (0xff2c6577) : modernSkin() ? look().value : Colour (0xff3fa9c2));
    for (int i = 0; i < 4; ++i)                                              // cantos e meios de cada lado
        for (float d : { -4.0f, 0.0f, 4.0f })
        {
            const float w = d == 0.0f ? 2.0f : 1.5f, out = 4.0f, s = i % 2 == 0 ? -1.0f : 1.0f;
            const Rect dash = i < 2 ? Rect (2 * w - 1.0f, one).withCentre ({ c.x + d * 0.94f, c.y + s * out }) : Rect (one, 2 * w - 1.0f).withCentre ({ c.x + s * out, c.y + d * 0.94f });
            g.fillRect (px (dash).withWidth (std::max (one, px (dash.getWidth()))).withHeight (std::max (one, px (dash.getHeight()))));
        }
    g.setColour (look().lit);
    g.fillEllipse (Rect (4.0f, 4.0f).withCentre (c));
}

void TrianglePad::fromPanel (Point p, float& x, float& y) const
{
    x = juce::jlimit (0.0f, 1.0f, (p.x - left) / (right - left));
    const float half = 0.5f * x;
    y = juce::jlimit (0.5f - half, 0.5f + half, (p.y - bottom) / (top - bottom));
}

std::array<String, 3> mixPercent (float x, float y)
{
    const auto share = es3::mixWeights (x, y);
    std::array<String, 3> s;
    for (size_t i = 0; i < s.size(); ++i) s[i] = String (juce::roundToInt (100.0f * share[i])) + "%";
    return s;
}

String padNumber (float v) { const auto s = String (v, 2); return s == "-0.00" ? String ("0.00") : s; }

void TrianglePad::draw (Graphics& g)
{
    const Pixels px (g);
    const Point a (px.mid (left), px.mid (0.5f * (top + bottom))), b (px.mid (right), px.mid (top)), c (px.mid (right), px.mid (bottom));
    juce::Path t;
    t.addTriangle (a.x, a.y, b.x, b.y, c.x, c.y);
    g.setColour (look().wire);
    g.strokePath (t, juce::PathStrokeType (px.line (1.0f)));
    for (auto p : { a, b, c }) drawNode (g, p);
    drawHandle (g);
    if (! moving()) return;

    // ---- a parte de cada oscilador, junto do canto dele
    const auto share = mixPercent (value (paramX()), value (paramY()));
    drawNumber (g, share[0], { b.x - 6.0f, b.y + 5.0f }, Align::Right);
    drawNumber (g, share[1], { a.x + 5.0f, a.y }, Align::Left);
    drawNumber (g, share[2], { c.x - 6.0f, c.y - 5.0f }, Align::Right);
}

void SquarePad::draw (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const Rect r = Rect::leftTopRightBottom (px.mid (left), px.mid (top), px.mid (right), px.mid (bottom));
    g.setColour (look().wire.withMultipliedAlpha (0.75f));
    g.fillRect (px (Rect (r.getCentreX() - 0.5f * one, r.getY(), one, r.getHeight())));
    g.fillRect (px (Rect (r.getX(), r.getCentreY() - 0.5f * one, r.getWidth(), one)));
    g.setColour (look().wire);
    g.drawRect (r.expanded (0.5f * one), one);
    for (auto p : { r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight() }) drawNode (g, p);
    drawHandle (g);
    if (! moving()) return;

    // ---- o valor de cada eixo: ao lado do "y" e acima do "x" escritos na chapa
    drawNumber (g, padNumber (value (paramY())), { r.getX() + 3.0f, 165.0f }, Align::Left);
    drawNumber (g, padNumber (value (paramX())), { 661.0f, r.getBottom() - 7.0f }, Align::Centre);
}

// ==================================================================== RND
RandomBar::RandomBar (Services& s) : Control (s, { 314, 259, 217, 16 }), rng ((std::uint32_t) juce::Random::getSystemRandom().nextInt()) {}

int RandomBar::tipAt (Point p) const
{
    if (p.x >= place::rndArrow.getX() - 2) return tip::RandomGroup;
    return p.x < 345 ? tip::Random : tip::RandomAmount;
}

Rect RandomBar::tipArea (Point p) const
{
    const auto a = area();
    switch (tipAt (p))
    {
        case tip::RandomGroup: return place::rndArrow.getUnion (place::rndGroup);
        case tip::Random:      return a.withWidth (345.0f - a.getX());
        default:               return Rect::leftTopRightBottom (place::rndLeft - 8.0f, a.getY(), place::rndRight + 8.0f, a.getBottom());
    }
}

void RandomBar::draw (Graphics& g)
{
    const auto state = services.processor.uiState();
    radio (g, place::rnd, pressed);
    sliderThumb (g, { place::rndLeft + (place::rndRight - place::rndLeft) * state.rndAmount, place::rnd.y }, 5.0f);
    const auto& names = es3::randomGroupNames();
    text (g, String (names[(size_t) juce::jlimit (0, (int) names.size() - 1, state.rndGroup)]), place::rndGroup.getCentre(), 7.0f, col::lcdText(), Face::Lcd, Align::Centre, 0.0f, place::rndGroup.getWidth() - 3.0f);
}

void RandomBar::roll()
{
    const auto s = services.processor.uiState();
    services.processor.aboutToChange ("RND");
    auto patch = services.processor.getPatch();
    es3::randomise (patch, s.rndGroup, s.rndAmount * s.rndAmount, rng);
    for (int o = 0; o < es3::kNumOscs; ++o)                                      // um banco importado pode ter menos de 100 ondas
    {
        auto& wave = patch[P::osc (o, P::ODigi)];
        if (const auto count = (float) services.processor.digiwaveCount (o); wave > count) wave = 1.0f + std::fmod (wave - 1.0f, count);
    }
    services.processor.setPatch (patch);
}

void RandomBar::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    const auto box = place::rndArrow.getUnion (place::rndGroup);
    if (p.x >= box.getX() - 2)
    {
        juce::PopupMenu m;
        const auto& names = es3::randomGroupNames();
        const int current = services.processor.uiState().rndGroup;
        for (int i = 0; i < (int) names.size(); ++i) m.addItem (i + 1, String (names[(size_t) i]), true, i == current);
        services.showMenu (m, menuOptions (box), [this, safe = juce::Component::SafePointer<RandomBar> (this)] (int choice)
        {
            if (safe == nullptr || choice <= 0) return;
            auto s = services.processor.uiState();
            s.rndGroup = choice - 1;
            services.processor.setUiState (s);
            repaint();
        });
    }
    else if (p.x >= place::rndLeft - 8 && p.x <= place::rndRight + 8) { sliding = true; mouseDrag (e); }
    else if (p.x < 345) { pressed = true; roll(); repaint(); }
}

void RandomBar::mouseDrag (const juce::MouseEvent& e)
{
    if (! sliding) return;
    auto s = services.processor.uiState();
    s.rndAmount = juce::jlimit (0.0f, 1.0f, (at (e).x - place::rndLeft) / (place::rndRight - place::rndLeft));
    services.processor.setUiState (s);
    services.showValue (tipArea ({ place::rndLeft, 0.0f }), { { "RND Int", String (juce::roundToInt (s.rndAmount * 100.0f)) + "%" } });
    repaint();
}

void RandomBar::mouseUp (const juce::MouseEvent&)
{
    if (sliding) services.hideValue();
    pressed = sliding = false;
    repaint();
}

} // namespace ui
