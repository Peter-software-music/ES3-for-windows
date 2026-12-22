#include "Look.h"

namespace ui
{

using juce::ColourGradient;
using juce::PopupMenu;

void Look::update (bool modernMenus)
{
    modern = modernMenus;
    if (modern)                                      // menus pretos, faixa clara, como no Logic atual
    {
        paper = Colour (0xf4101011); ink = Colour (0xfff2f2f2); faint = Colour (0xff77777a); line = Colour (0xff3a3a3d); frame = Colour (0xff4a4a4e);
        barTop = Colour (0xffefefef); barLow = Colour (0xffbdbdbd); barInk = Colour (0xff050505);
    }
    else if (darkSkin())
    {
        paper = Colour (0xff101d26); ink = Colour (0xffd3e0e6); faint = Colour (0xff64808f); line = Colour (0xff2b4452); frame = Colour (0xff4c6c7d);
        barTop = Colour (0xff9be04a); barLow = Colour (0xff62ae20); barInk = Colour (0xff0b1604);
    }
    else
    {
        paper = Colour (0xffeef2f3); ink = Colour (0xff12242c); faint = Colour (0xff93a3aa); line = Colour (0xffbccace); frame = Colour (0xff4b6671);
        barTop = Colour (0xff4f8ea3); barLow = Colour (0xff2b6478); barInk = juce::Colours::white;
    }

    setDefaultSansSerifTypeface (font (Face::Vector, 8.0f).getTypefacePtr());
    setColour (juce::TextEditor::backgroundColourId, col::lcdBack);
    setColour (juce::TextEditor::textColourId, col::lcdText);
    setColour (juce::TextEditor::highlightColourId, Colour (0xff2c5a4a));
    setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextEditor::outlineColourId, metal (0xff36525e));
    setColour (juce::TextEditor::focusedOutlineColourId, look().value);
    setColour (juce::TextEditor::shadowColourId, juce::Colours::transparentBlack);
    setColour (juce::CaretComponent::caretColourId, look().value);
    setColour (PopupMenu::backgroundColourId, paper);
    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, barLow);
    setColour (PopupMenu::highlightedTextColourId, barInk);
    setColour (PopupMenu::headerTextColourId, faint);
}

// ==================================================================== menus
float Look::cap (const PopupMenu::Options& options)
{
    const auto* target = options.getTargetComponent();
    const float scale = target != nullptr ? juce::Component::getApproximateScaleFactorForComponent (target) : 1.0f;
    return 8.4f * juce::jlimit (0.55f, 1.35f, std::pow (juce::jmax (0.3f, scale), -0.55f));
}

void Look::drawPopupMenuBackgroundWithOptions (Graphics& g, int w, int h, const PopupMenu::Options&)
{
    const Pixels px (g);
    g.fillAll (paper);
    if (! modern && ! darkSkin()) brushed (g, w, h);
    g.setColour (frame);
    g.drawRect (Rect (0, 0, (float) w, (float) h), px.line (1.0f));
}

// O mesmo metal do painel, bem de leve.
void Look::brushed (Graphics& g, int w, int h)
{
    g.setGradientFill (ColourGradient (Colour (0xfff4f7f8), 0, 0, Colour (0xffd8e1e4), 0, (float) h, false));
    g.fillRect (0, 0, w, h);
}

void Look::getIdealPopupMenuItemSizeWithOptions (const String& s, bool separator, int standardHeight, int& w, int& h, const PopupMenu::Options& options)
{
    const float c = cap (options);
    if (separator) { w = 40; h = juce::roundToInt (0.95f * c); return; }
    w = juce::roundToInt (textWidth (s, c, face()) * 1.03f + 5.0f * c);
    h = standardHeight > 0 ? standardHeight : juce::roundToInt (c * (modern ? 1.95f : 2.1f));
}

void Look::drawPopupMenuItemWithOptions (Graphics& g, const juce::Rectangle<int>& area, bool highlighted, const PopupMenu::Item& item, const PopupMenu::Options& options)
{
    const Pixels px (g);
    const auto r = area.toFloat();
    const float c = cap (options), one = px.line (1.0f), y = r.getCentreY();
    if (item.isSeparator)
    {
        g.setColour (line);
        g.fillRect (px (Rect (r.getX() + one, y, r.getWidth() - 2 * one, one)));
        return;
    }
    auto colour = item.isEnabled ? (item.colour.isTransparent() ? ink : item.colour) : faint;
    if (highlighted && item.isEnabled)
    {
        g.setGradientFill (ColourGradient (barTop, 0, r.getY(), barLow, 0, r.getBottom(), false));
        g.fillRect (px (r.reduced (one, 0.0f)));
        colour = barInk;
    }
    g.setColour (colour);
    if (item.isTicked)
    {
        juce::Path t;
        const float x = r.getX() + 0.9f * c;
        t.startNewSubPath (x - 0.35f * c, y); t.lineTo (x, y + 0.38f * c); t.lineTo (x + 0.5f * c, y - 0.45f * c);
        g.strokePath (t, juce::PathStrokeType (juce::jmax (1.3f, 0.2f * c)));
    }
    if (item.subMenu != nullptr)
    {
        juce::Path t;
        const float x = r.getRight() - 1.4f * c, k = 0.42f * c;
        t.addTriangle (x, y - k, x, y + k, x + 1.35f * k, y);
        g.fillPath (t);
    }
    text (g, item.text, { r.getX() + 2.0f * c, y }, c, colour, face(), Align::Left, 0.0f, r.getWidth() - (item.subMenu != nullptr ? 3.8f : 2.6f) * c);
    if (item.shortcutKeyDescription.isNotEmpty())
        text (g, item.shortcutKeyDescription, { r.getRight() - 1.2f * c, y }, 0.85f * c, colour.withMultipliedAlpha (0.7f), face(), Align::Right);
}

void Look::getIdealPopupMenuSectionHeaderSizeWithOptions (const String& s, int standardHeight, int& w, int& h, const PopupMenu::Options& options)
{
    getIdealPopupMenuItemSizeWithOptions (s, false, standardHeight, w, h, options);
}

void Look::drawPopupMenuSectionHeaderWithOptions (Graphics& g, const juce::Rectangle<int>& area, const String& s, const PopupMenu::Options& options)
{
    const auto r = area.toFloat();
    const float c = cap (options);
    text (g, s, { r.getX() + 0.9f * c, r.getCentreY() }, 0.92f * c, modern ? Colour (0xff9a9aa0) : ink.withMultipliedAlpha (0.62f), Face::VectorBold, Align::Left, 0.0f, r.getWidth() - 1.6f * c);
}

void Look::drawPopupMenuUpDownArrowWithOptions (Graphics& g, int w, int h, bool up, const PopupMenu::Options&)
{
    g.fillAll (paper);
    const float x = 0.5f * (float) w, y = 0.5f * (float) h, k = up ? -3.0f : 3.0f;
    juce::Path t;
    t.addTriangle (x - 5.0f, y - k, x + 5.0f, y - k, x, y + k);
    g.setColour (ink);
    g.fillPath (t);
}

void Look::drawCornerResizer (Graphics& g, int w, int h, bool over, bool dragging)
{
    const Pixels px (g);
    const float size = (float) std::min (w, h), one = px.line (1.0f), strength = over || dragging ? 1.0f : 0.5f;
    for (float k : { 0.35f, 0.6f, 0.85f })
    {
        g.setColour (metal (0xff24414b).withAlpha (0.9f * strength));
        g.drawLine ((float) w - size * k, (float) h - one, (float) w - one, (float) h - size * k, one);
        g.setColour (juce::Colours::white.withAlpha ((darkSkin() ? 0.35f : 0.6f) * strength));
        g.drawLine ((float) w - size * k + 1.2f, (float) h - one, (float) w - one, (float) h - size * k + 1.2f, one);
    }
}

} // namespace ui
