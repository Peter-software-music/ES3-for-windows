#include "Header.h"

#include "Commands.h"

namespace ui
{

namespace
{
const Colour kModernText (0xffd6d6d8), kModernDim (0xff6a6a6e), kModernBox (0xff2b2b2d), kModernField (0xff1f1f21), kModernBlue (0xff6ea3ff);

void triangle (Graphics& g, Point c, float size, float degrees, Colour colour)
{
    juce::Path p;
    p.addTriangle (-size, -0.55f * size, size, -0.55f * size, 0.0f, 0.75f * size);
    g.setColour (colour);
    g.fillPath (p, juce::AffineTransform::rotation (juce::degreesToRadians (degrees)).translated (c.x, c.y));
}

void upDown (Graphics& g, Point c, Colour colour)
{
    triangle (g, c.translated (0.0f, -2.7f), 2.3f, 180.0f, colour);
    triangle (g, c.translated (0.0f, 2.7f), 2.3f, 0.0f, colour);
}

void modernBox (Graphics& g, Rect area, Colour fill, float corner, bool lit = false)
{
    const Pixels px (g);
    const auto r = px (area);
    g.setColour (fill);
    g.fillRoundedRectangle (r, corner);
    g.setColour (juce::Colours::white.withAlpha (lit ? 0.16f : 0.07f));                 // fio de luz em cima
    g.fillRect (r.withHeight (px.line (1.0f)).reduced (corner, 0.0f));
}
}

Header::Header (Services& s, std::function<void()> onAdvanced) : services (s), toggleAdvanced (std::move (onAdvanced))
{
    setBounds (0, 0, kWidth, kHeader);
    setMouseClickGrabsKeyboardFocus (false);
    addAndMakeVisible (backdrop);
    backdrop.setBounds (getLocalBounds());
}

Rect Header::areaOf (Button b) const
{
    if (! now.modern)
        switch (b)
        {
            case Bypass:   return { 32, 4, 46, 14 };
            case Compare:  return { 82, 4, 52, 14 };
            case Previous: return { 32, 21, 14, 14 };
            case Next:     return { 47, 21, 14, 14 };
            case Menu:     return { 62, 21, 16, 14 };
            case Name:     return { 82, 21, 150, 14 };
            case Advanced: return { 242, 12, 66, 15 };
            case Side:     return { 318, 21, 80, 14 };
            default:       return {};
        }
    switch (b)
    {
        case Bypass:   return { 21, 6, 26, 26 };
        case Menu:     return { 306, 4, 20, 15 };
        case Name:     return { 60, 4, 268, 15 };
        case Previous: return { 67, 22, 32, 14 };
        case Next:     return { 100, 22, 32, 14 };
        case Compare:  return { 141, 22, 66, 14 };
        case Copy:     return { 217, 22, 51, 14 };
        case Paste:    return { 269, 22, 53, 14 };
        case Side:     return { 575, 4, 108, 15 };
        case View:     return { 575, 22, 62, 14 };
        case Advanced: return { 436, 13, 66, 15 };
        default:       return {};
    }
}

int Header::buttonAt (Point p) const
{
    for (int b = 0; b < kButtons; ++b) if (areaOf ((Button) b).contains (p)) return b;
    return -1;
}

int Header::tipAt (Point p) const
{
    switch (buttonAt (p))
    {
        case Bypass:                return tip::Bypass;
        case Previous: case Next:   return tip::PresetArrows;
        case Menu: case Name:       return tip::PresetName;
        case Compare:               return tip::Compare;
        case Copy:                  return tip::Copy;
        case Paste:                 return tip::Paste;
        case Side:                  return tip::SideChain;
        case View:                  return tip::View;
        case Advanced:              return tip::Advanced;
        default:                    return tip::None;
    }
}

void Header::refresh (bool advancedOpen)
{
    auto& processor = services.processor;
    State s;
    s.name = processor.presets().currentName();
    if (s.name.isEmpty()) s.name = say ("Sem nome", "Untitled");
    s.modern = services.prefs.topBar == Settings::TopBar::Modern;
    s.dark = darkSkin();
    s.english = es3::english();
    s.bypassed = processor.bypassParameter().get();
    s.side = services.commands().sideChainActive();
    s.advanced = advancedOpen;
    s.edited = processor.isEdited();
    s.comparing = processor.isComparing();
    s.canPaste = canPaste;
    s.size = services.commands().currentSize();
    if (s == now) return;
    if (s.modern != now.modern || s.dark != now.dark) backdrop.redraw();
    now = s;
    repaint();
}

// ==================================================================== mouse
juce::PopupMenu::Options Header::options (Rect r) const
{
    return juce::PopupMenu::Options().withTargetComponent (const_cast<Header*> (this)).withTargetScreenArea (localAreaToGlobal (r.getSmallestIntegerContainer()));
}

void Header::click (Button b)
{
    auto& processor = services.processor;
    auto& commands = services.commands();
    switch (b)
    {
        case Bypass:
        {
            auto& p = processor.bypassParameter();
            p.beginChangeGesture(); p.setValueNotifyingHost (p.get() ? 0.0f : 1.0f); p.endChangeGesture();
            break;
        }
        case Previous: processor.presets().step (-1); break;
        case Next:     processor.presets().step (1); break;
        case Menu:     commands.presetMenu (options (now.modern ? areaOf (Name) : areaOf (Menu))); break;
        case Name:     commands.presetMenu (options (areaOf (Name))); break;
        case Compare:  processor.compare(); break;
        case Copy:     commands.copySound(); canPaste = true; break;
        case Paste:    if (Commands::canPaste()) commands.pasteSound(); break;
        case Side:     commands.sideChain(); break;
        case View:     commands.sizeMenu (options (areaOf (View))); break;
        case Advanced: toggleAdvanced(); return;                         // o painel cuida de atualizar
        default: break;
    }
    refresh (now.advanced);
}

void Header::mouseDown (const juce::MouseEvent& e)
{
    if (const int b = buttonAt (e.position); b >= 0) click ((Button) b);
}

// A area de transferencia e de todos os programas: so e consultada quando o mouse chega aqui.
void Header::mouseEnter (const juce::MouseEvent& e) { canPaste = Commands::canPaste(); mouseMove (e); }

void Header::mouseMove (const juce::MouseEvent& e)
{
    const int b = buttonAt (e.position);
    if (b != hover) { hover = b; repaint(); }
}

void Header::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! areaOf (Name).contains (e.position) || ! services.prefs.wheel) return;
    wheel += w.deltaY * 4.0f;
    if (std::fabs (wheel) < 1.0f) return;
    services.processor.presets().step (wheel > 0 ? -1 : 1);
    wheel = 0.0f;
    refresh (now.advanced);
}

// ==================================================================== desenho
void Header::paintBackdrop (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const Rect bar (0, 0, (float) kWidth, (float) kHeader);
    if (now.modern)
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xff161617), 0, 0, Colour (0xff0c0c0d), 0, bar.getBottom(), false));
        g.fillRect (bar);
        g.setColour (juce::Colours::black);
        g.fillRect (bar.withTop (px (bar.getBottom() - 1.0f)));
        return;
    }
    g.setGradientFill (juce::ColourGradient (metal (0xff97a2a8), 0, 0, metal (0xff7f8b92), 0, bar.getBottom(), false));
    g.fillRect (bar);
    brushed (g, bar, darkSkin() ? 0.03f : 0.05f, 31);
    const float edge = px (bar.getBottom() - 2.0f);
    g.setColour (metal (0xffb4bec3));
    g.fillRect (Rect (0, edge - one, bar.getWidth(), one));
    g.setColour (Colour (0xff050c10));
    g.fillRect (bar.withTop (edge));
    discLogo (g, { 16.0f, 19.0f }, 11.0f);
}

void Header::paintOverChildren (Graphics& g) { if (now.modern) paintModern (g); else paintClassic (g); }

void Header::paintClassic (Graphics& g)
{
    const auto arrowInk = ink (0xff0f171b);
    bevelButton (g, areaOf (Bypass), "Bypass", now.bypassed);
    bevelButton (g, areaOf (Compare), "Compare", now.edited, now.edited || now.comparing);
    bevelButton (g, areaOf (Previous), {}); triangle (g, areaOf (Previous).getCentre(), 3.0f, 90.0f, arrowInk);
    bevelButton (g, areaOf (Next), {});     triangle (g, areaOf (Next).getCentre(), 3.0f, -90.0f, arrowInk);
    bevelButton (g, areaOf (Menu), {});     triangle (g, areaOf (Menu).getCentre(), 3.6f, 0.0f, arrowInk);
    bevelButton (g, areaOf (Name), now.name);
    bevelButton (g, areaOf (Advanced), say ("Avançado", "Advanced"), now.advanced);
    text (g, "Side Chain:", { areaOf (Side).getCentreX(), 11.0f }, 6.0f, ink (0xff10191d), Face::VectorBold);
    bevelButton (g, areaOf (Side), now.side ? "Input" : "None");
}

void Header::paintModern (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    auto over = [this] (Button b) { return hover == (int) b; };
    auto fill = [&] (Button b) { return over (b) ? Colour (0xff3a3a3d) : kModernBox; };

    // ---- simbolo de ligar: azul quando o ES3 esta tocando
    {
        const auto c = areaOf (Bypass).getCentre();
        const auto colour = now.bypassed ? Colour (0xff57575b) : kModernBlue;
        juce::Path ring;
        ring.addCentredArc (c.x, c.y + 0.6f, 9.0f, 9.0f, 0.0f, juce::degreesToRadians (32.0f), juce::degreesToRadians (328.0f), true);
        if (! now.bypassed)
        {
            g.setColour (colour.withAlpha (0.18f));
            g.strokePath (ring, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (over (Bypass) ? colour.brighter (0.3f) : colour);
        g.strokePath (ring, juce::PathStrokeType (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.drawLine (c.x, c.y - 9.6f, c.x, c.y - 0.6f, 1.9f);
    }

    // ---- campo do preset
    const auto name = areaOf (Name);
    modernBox (g, name, over (Name) || over (Menu) ? Colour (0xff2a2a2c) : kModernField, 7.0f);
    text (g, now.name, { name.getX() + 9.0f, name.getCentreY() }, 7.2f, kModernText, Face::Vector, Align::Left, 0.0f, name.getWidth() - 34.0f);
    triangle (g, areaOf (Menu).getCentre(), 3.2f, 0.0f, over (Name) || over (Menu) ? kModernText : Colour (0xff8a8a8e));

    // ---- setas, Compare, Copy e Paste
    auto pair = [&] (Button a, Button b)
    {
        modernBox (g, areaOf (a).getUnion (areaOf (b)), kModernBox, 2.6f);
        for (auto side : { a, b })
            if (over (side)) { g.setColour (Colour (0xff3a3a3d)); g.fillRoundedRectangle (px (areaOf (side)), 2.6f); }
        g.setColour (Colour (0xff111112));
        g.fillRect (Rect (px (areaOf (b).getX() - 0.5f), px (areaOf (a).getY()), one, px (areaOf (a).getHeight())));
    };
    pair (Previous, Next);
    triangle (g, areaOf (Previous).getCentre(), 3.8f, 90.0f, kModernText);
    triangle (g, areaOf (Next).getCentre(), 3.8f, -90.0f, kModernText);

    const auto compare = areaOf (Compare);
    modernBox (g, compare, now.edited ? Colour (over (Compare) ? 0xff2f4c86 : 0xff243c6e) : fill (Compare), 2.6f, now.edited);
    if (now.comparing && ! now.edited)
    {
        g.setColour (Colour (0xff4a74c4));
        g.drawRoundedRectangle (px (compare).reduced (0.5f * one), 2.6f, one);
    }
    text (g, "Compare", compare.getCentre(), 6.4f, now.edited ? Colour (0xffc9dcff) : now.comparing ? Colour (0xff9dbcf5) : kModernDim, Face::Vector);

    pair (Copy, Paste);
    text (g, "Copy", areaOf (Copy).getCentre(), 6.4f, kModernText, Face::Vector);
    text (g, "Paste", areaOf (Paste).getCentre(), 6.4f, now.canPaste ? kModernText : kModernDim, Face::Vector);

    // ---- lado direito
    modernBox (g, areaOf (Advanced), now.advanced ? Colour (0xff243c6e) : fill (Advanced), 2.6f, now.advanced);
    text (g, say ("Avançado", "Advanced"), areaOf (Advanced).getCentre(), 6.4f, now.advanced ? Colour (0xffc9dcff) : kModernText, Face::Vector, Align::Centre, 0.0f, 58.0f);

    auto labelled = [&] (Button b, const char* label, const String& value)
    {
        const auto r = areaOf (b);
        text (g, label, { r.getX() - 6.0f, r.getCentreY() }, 6.6f, kModernText, Face::Vector, Align::Right);
        modernBox (g, r, fill (b), 2.6f);
        text (g, value, { r.getX() + 9.0f, r.getCentreY() }, 6.6f, kModernText, Face::Vector, Align::Left, 0.0f, r.getWidth() - 24.0f);
        upDown (g, { r.getRight() - 8.5f, r.getCentreY() }, Colour (0xff9a9a9e));
    };
    labelled (Side, "Side Chain:", now.side ? "Input" : "None");
    labelled (View, "View:", String (now.size) + " %");
}

} // namespace ui
