#include "Header.h"

#include "Commands.h"

namespace ui
{

namespace
{
// A barra Moderna e neutra, como a janela do Logic atual; com a skin Moderna ela usa o grafite e o azul do painel.
Colour pick (juce::uint32 neutral, juce::uint32 graphite) { return Colour (modernSkin() ? graphite : neutral); }
const Colour kModernText (0xffd6d6d8), kModernDim (0xff6a6a6e);
Colour modernBase()  { return pick (0xff2b2b2d, 0xff272d34); }          // caixas
Colour modernOver()  { return pick (0xff3a3a3d, 0xff39424c); }          // com o mouse em cima
Colour modernLit()   { return pick (0xff243c6e, 0xff1c5f86); }          // ligadas
Colour modernGlint() { return pick (0xffc9dcff, 0xffffffff); }          // o texto das ligadas

void triangle (Graphics& g, Point c, float size, float degrees, Colour colour)
{
    juce::Path p;
    p.addTriangle (-size, -0.55f * size, size, -0.55f * size, 0.0f, 0.75f * size);
    g.setColour (colour);
    g.fillPath (p, juce::AffineTransform::rotation (juce::degreesToRadians (degrees)).translated (c.x, c.y));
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
            case Advanced: return { 138, 4, 62, 14 };
            case Previous: return { 32, 21, 14, 14 };
            case Next:     return { 47, 21, 14, 14 };
            case Menu:     return { 62, 21, 16, 14 };
            case Name:     return { 82, 21, 150, 14 };
            case Side:     return { 607, 12, 82, 14 };
            case Back:     return now.extra != Extra::None ? Rect (238, 21, 52, 14) : Rect();
            case Edit:     return now.extra == Extra::Shown || now.extra == Extra::Editing ? Rect (294, 21, 96, 14) : Rect();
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
        case Undo:     return { 332, 22, 51, 14 };
        case Redo:     return { 384, 22, 51, 14 };
        case Advanced: return { 332, 4, 103, 15 };
        case Side:     return { 575, 4, 108, 15 };
        case View:     return { 575, 22, 62, 14 };
        case Back:     return now.extra != Extra::None ? Rect (443, 4, 74, 15) : Rect();
        case Edit:     return now.extra == Extra::Shown || now.extra == Extra::Editing ? Rect (443, 22, 74, 14) : Rect();
        default:       return {};
    }
}

int Header::buttonAt (Point p) const
{
    for (int b = 0; b < kButtons; ++b) if (areaOf ((Button) b).contains (p)) return b;
    return -1;
}

Rect Header::arrowOf (Button b, int arrow) const
{
    const auto r = areaOf (b);
    if (arrow == 0 || r.isEmpty() || (b != Side && b != View)) return {};
    const auto pair = Rect::leftTopRightBottom (r.getRight() - 17.0f, r.getY(), r.getRight(), r.getBottom());
    return arrow > 0 ? pair.withHeight (0.5f * r.getHeight()) : pair.withTrimmedTop (0.5f * r.getHeight());
}

int Header::arrowAt (Point p) const
{
    for (auto b : { Side, View }) for (int arrow : { 1, -1 }) if (arrowOf (b, arrow).contains (p)) return arrow;
    return 0;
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
        case Undo:                  return tip::Undo;
        case Redo:                  return tip::Redo;
        case Side:                  return tip::SideChain;
        case View:                  return tip::View;
        case Advanced:              return tip::Advanced;
        default:                    return tip::None;
    }
}

void Header::refresh (bool advancedOpen, Extra extra)
{
    auto& processor = services.processor;
    State s;
    s.name = processor.presets().currentName();
    if (s.name.isEmpty()) s.name = say ("Sem nome", "Untitled");
    s.modern = services.prefs.topBar == Settings::TopBar::Modern;
    s.skin = skinInUse();
    s.english = es3::english();
    s.bypassed = processor.bypassParameter().get();
    s.side = services.commands().sideChainActive();
    s.advanced = advancedOpen;
    s.edited = processor.isEdited();
    s.comparing = processor.isComparing();
    s.canPaste = canPaste;
    s.canUndo = processor.canUndo();
    s.canRedo = processor.canRedo();
    s.size = services.commands().currentSize();
    s.extra = extra;
    if (s == now) return;
    if (s.modern != now.modern || s.skin != now.skin) backdrop.redraw();
    now = s;
    repaint();
}

// ==================================================================== mouse
juce::PopupMenu::Options Header::options (Rect r) const
{
    return juce::PopupMenu::Options().withTargetComponent (const_cast<Header*> (this)).withTargetScreenArea (localAreaToGlobal (r.getSmallestIntegerContainer()));
}

void Header::click (Button b, int arrow)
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
        case Undo:     processor.undo(); break;
        case Redo:     processor.redo(); break;
        case Side:     if (arrow != 0) commands.toggleSideChain(); else commands.sideChainMenu (options (areaOf (Side))); break;
        case View:     if (arrow != 0) services.requestScale (0.01f * (float) (commands.currentSize() + arrow)); else commands.sizeMenu (options (areaOf (View))); break;
        case Back: case Edit: if (onExtra) onExtra (b); return;
        case Advanced: toggleAdvanced(); return;                         // o painel cuida de atualizar
        default: break;
    }
    refresh (now.advanced, now.extra);
}

void Header::mouseDown (const juce::MouseEvent& e)
{
    const auto screen = e.eventComponent->localPointToGlobal (e.position);
    const auto time = juce::Time::getMillisecondCounter();
    int b = buttonAt (e.position), arrow = arrowAt (e.position);
    if (lastArrow.arrow != 0 && time - lastArrow.time < 1500 && screen.getDistanceFrom (lastArrow.where) < 3.0f) { b = lastArrow.button; arrow = lastArrow.arrow; }
    lastArrow = { (Button) juce::jmax (0, b), arrow, screen, time };
    if (b >= 0) click ((Button) b, arrow);
}

// A area de transferencia e de todos os programas: so e consultada quando o mouse chega aqui.
void Header::mouseEnter (const juce::MouseEvent& e) { canPaste = Commands::canPaste(); mouseMove (e); }

void Header::mouseMove (const juce::MouseEvent& e)
{
    const int b = buttonAt (e.position), arrow = arrowAt (e.position);
    if (b != hover || arrow != hoverArrow) { hover = b; hoverArrow = arrow; repaint(); }
}

void Header::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! areaOf (Name).contains (e.position) || ! services.prefs.wheel) return;
    wheel += w.deltaY * 4.0f;
    if (std::fabs (wheel) < 1.0f) return;
    services.processor.presets().step (wheel > 0 ? -1 : 1);
    wheel = 0.0f;
    refresh (now.advanced, now.extra);
}

// ==================================================================== desenho
void Header::paintBackdrop (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const Rect bar (0, 0, (float) kWidth, (float) kHeader);
    if (now.modern)
    {
        g.setGradientFill (juce::ColourGradient (pick (0xff161617, 0xff171b20), 0, 0, pick (0xff0c0c0d, 0xff0c0f12), 0, bar.getBottom(), false));
        g.fillRect (bar);
        g.setColour (juce::Colours::black);
        g.fillRect (bar.withTop (px (bar.getBottom() - 1.0f)));
        return;
    }
    g.setGradientFill (juce::ColourGradient (metal (0xff97a2a8), 0, 0, metal (0xff7f8b92), 0, bar.getBottom(), false));
    g.fillRect (bar);
    if (! modernSkin()) brushed (g, bar, darkSkin() ? 0.03f : 0.05f, 31);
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
    bevelButton (g, areaOf (Compare), say ("Comparar", "Compare"), now.edited, now.edited || now.comparing);
    bevelButton (g, areaOf (Previous), {}); triangle (g, areaOf (Previous).getCentre(), 3.0f, 90.0f, arrowInk);
    bevelButton (g, areaOf (Next), {});     triangle (g, areaOf (Next).getCentre(), 3.0f, -90.0f, arrowInk);
    bevelButton (g, areaOf (Menu), {});     triangle (g, areaOf (Menu).getCentre(), 3.6f, 0.0f, arrowInk);
    bevelButton (g, areaOf (Name), now.name);
    bevelButton (g, areaOf (Advanced), say ("Avançado", "Advanced"), now.advanced);
    if (! areaOf (Back).isEmpty()) bevelButton (g, areaOf (Back), say ("Voltar", "Back"));
    if (! areaOf (Edit).isEmpty()) bevelButton (g, areaOf (Edit), say ("Edição avançada", "Advanced edit"), now.extra == Extra::Editing);

    const auto side = areaOf (Side);
    text (g, "Side Chain:", { side.getX() - 5.0f, side.getCentreY() }, 6.0f, ink (0xff10191d), Face::UiBold, Align::Right);
    bevelButton (g, side, {});
    text (g, sideName(), { side.getX() + 7.0f, side.getCentreY() }, 6.0f, arrowInk, Face::UiBold, Align::Left, 0.0f, side.getWidth() - 26.0f);
    arrows (g, Side, arrowInk.withMultipliedAlpha (0.8f), arrowInk);
}

String Header::sideName() const { return now.side ? say ("Entrada", "Input") : say ("Nenhum", "None"); }

// O par de setas de Side Chain e View: cada uma e um botao.
void Header::arrows (Graphics& g, Button b, Colour colour, Colour over) const
{
    for (int arrow : { 1, -1 })
    {
        const auto r = arrowOf (b, arrow);
        triangle (g, { r.getCentreX(), areaOf (b).getCentreY() - 2.9f * (float) arrow }, 2.6f, arrow > 0 ? 180.0f : 0.0f, hover == (int) b && hoverArrow == arrow ? over : colour);
    }
}

void Header::paintModern (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    auto over = [this] (Button b) { return hover == (int) b; };
    auto fill = [&] (Button b) { return over (b) ? modernOver() : modernBase(); };

    // ---- simbolo de ligar: azul quando o ES3 esta tocando
    {
        const auto c = areaOf (Bypass).getCentre();
        const auto colour = now.bypassed ? Colour (0xff57575b) : pick (0xff6ea3ff, 0xff4cc2f8);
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
    modernBox (g, name, over (Name) || over (Menu) ? pick (0xff2a2a2c, 0xff232930) : pick (0xff1f1f21, 0xff1b2026), 7.0f);
    text (g, now.name, { name.getX() + 9.0f, name.getCentreY() }, 7.2f, kModernText, Face::Ui, Align::Left, 0.0f, name.getWidth() - 34.0f);
    triangle (g, areaOf (Menu).getCentre(), 3.2f, 0.0f, over (Name) || over (Menu) ? kModernText : Colour (0xff8a8a8e));

    // ---- setas, Compare, Copy e Paste
    auto pair = [&] (Button a, Button b)
    {
        modernBox (g, areaOf (a).getUnion (areaOf (b)), modernBase(), 2.6f);
        for (auto side : { a, b })
            if (over (side)) { g.setColour (modernOver()); g.fillRoundedRectangle (px (areaOf (side)), 2.6f); }
        g.setColour (Colour (0xff111112));
        g.fillRect (Rect (px (areaOf (b).getX() - 0.5f), px (areaOf (a).getY()), one, px (areaOf (a).getHeight())));
    };
    pair (Previous, Next);
    triangle (g, areaOf (Previous).getCentre(), 3.8f, 90.0f, kModernText);
    triangle (g, areaOf (Next).getCentre(), 3.8f, -90.0f, kModernText);

    const auto compare = areaOf (Compare);
    modernBox (g, compare, now.edited ? (over (Compare) ? modernLit().brighter (0.2f) : modernLit()) : fill (Compare), 2.6f, now.edited);
    if (now.comparing && ! now.edited)
    {
        g.setColour (pick (0xff4a74c4, 0xff4cc2f8));
        g.drawRoundedRectangle (px (compare).reduced (0.5f * one), 2.6f, one);
    }
    auto caption = [&] (Button b, const String& s, Colour colour) { text (g, s, areaOf (b).getCentre(), 6.4f, colour, Face::Ui, Align::Centre, 0.0f, areaOf (b).getWidth() - 6.0f); };
    caption (Compare, say ("Comparar", "Compare"), now.edited ? modernGlint() : now.comparing ? pick (0xff9dbcf5, 0xff9bdcfb) : kModernDim);

    pair (Copy, Paste);
    caption (Copy, say ("Copiar", "Copy"), kModernText);
    caption (Paste, say ("Colar", "Paste"), now.canPaste ? kModernText : kModernDim);
    pair (Undo, Redo);
    caption (Undo, say ("Desfazer", "Undo"), now.canUndo ? kModernText : kModernDim);
    caption (Redo, say ("Refazer", "Redo"), now.canRedo ? kModernText : kModernDim);
    modernBox (g, areaOf (Advanced), now.advanced ? modernLit() : fill (Advanced), 2.6f, now.advanced);
    caption (Advanced, say ("Avançado", "Advanced"), now.advanced ? modernGlint() : kModernText);

    if (! areaOf (Back).isEmpty())
    {
        modernBox (g, areaOf (Back), fill (Back), 2.6f);
        caption (Back, say ("Voltar", "Back"), kModernText);
    }
    if (! areaOf (Edit).isEmpty())
    {
        const bool editing = now.extra == Extra::Editing;
        modernBox (g, areaOf (Edit), editing ? modernLit() : fill (Edit), 2.6f, editing);
        caption (Edit, say ("Edição avançada", "Advanced edit"), editing ? modernGlint() : kModernText);
    }

    // ---- lado direito
    auto labelled = [&] (Button b, const String& label, const String& value)
    {
        const auto r = areaOf (b);
        text (g, label, { r.getX() - 6.0f, r.getCentreY() }, 6.4f, kModernText, Face::Ui, Align::Right);
        modernBox (g, r, fill (b), 2.6f);
        text (g, value, { r.getX() + 9.0f, r.getCentreY() }, 6.4f, kModernText, Face::Ui, Align::Left, 0.0f, r.getWidth() - 28.0f);
        arrows (g, b, Colour (0xff9a9a9e), juce::Colours::white);
    };
    labelled (Side, "Side Chain:", sideName());
    labelled (View, say ("Tamanho:", "View:"), String (now.size) + " %");
}

} // namespace ui
