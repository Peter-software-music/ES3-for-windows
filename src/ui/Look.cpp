#include "Look.h"

namespace ui
{

using juce::ColourGradient;
using juce::PopupMenu;

void Look::update (bool modernMenus)
{
    modern = modernMenus && ! modernSkin();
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
    else if (modernSkin())
    {
        paper = Colour (0xff1a1e24); ink = Colour (0xffdfe7ee); faint = Colour (0xff6b7884); line = Colour (0xff343c46); frame = Colour (0xff4b5764);
        barTop = Colour (0xff2679a8); barLow = Colour (0xff18506f); barInk = juce::Colours::white;
    }
    else
    {
        paper = Colour (0xffeef2f3); ink = Colour (0xff12242c); faint = Colour (0xff93a3aa); line = Colour (0xffbccace); frame = Colour (0xff4b6671);
        barTop = Colour (0xff4f8ea3); barLow = Colour (0xff2b6478); barInk = juce::Colours::white;
    }

    setDefaultSansSerifTypeface (font (Face::Ui, 8.0f).getTypefacePtr());
    setColour (juce::TextEditor::backgroundColourId, col::lcdBack());
    setColour (juce::TextEditor::textColourId, col::lcdText());
    setColour (juce::TextEditor::highlightColourId, modernSkin() ? Colour (0xff1c5f86) : Colour (0xff2c5a4a));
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
void Look::drawPopupMenuBackgroundWithOptions (Graphics& g, int w, int h, const PopupMenu::Options&)
{
    const Pixels px (g);
    g.fillAll (paper);
    if (! modern && ! nightSkin()) brushed (g, w, h);
    g.setColour (frame);
    g.drawRect (Rect (0, 0, (float) w, (float) h), px.line (1.0f));
}

// O mesmo metal do painel, bem de leve.
void Look::brushed (Graphics& g, int w, int h)
{
    g.setGradientFill (ColourGradient (Colour (0xfff4f7f8), 0, 0, Colour (0xffd8e1e4), 0, (float) h, false));
    g.fillRect (0, 0, w, h);
}

void Look::getIdealPopupMenuItemSizeWithOptions (const String& s, bool separator, int standardHeight, int& w, int& h, const PopupMenu::Options&)
{
    if (separator) { w = 40; h = juce::roundToInt (0.95f * cap); return; }
    w = juce::roundToInt (textWidth (s, cap, Face::Ui) * 1.03f + 5.0f * cap);
    h = standardHeight > 0 ? standardHeight : rowHeight (cap);
}

void Look::drawPopupMenuItemWithOptions (Graphics& g, const juce::Rectangle<int>& area, bool highlighted, const PopupMenu::Item& item, const PopupMenu::Options&)
{
    const Pixels px (g);
    const auto r = area.toFloat();
    const float c = cap, one = px.line (1.0f), y = r.getCentreY();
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
    text (g, item.text, { r.getX() + 2.0f * c, y }, c, colour, Face::Ui, Align::Left, 0.0f, r.getWidth() - (item.subMenu != nullptr ? 3.8f : 2.6f) * c);
    if (item.shortcutKeyDescription.isNotEmpty())
        text (g, item.shortcutKeyDescription, { r.getRight() - 1.2f * c, y }, 0.85f * c, colour.withMultipliedAlpha (0.7f), Face::Ui, Align::Right);
}

void Look::getIdealPopupMenuSectionHeaderSizeWithOptions (const String& s, int standardHeight, int& w, int& h, const PopupMenu::Options& options)
{
    getIdealPopupMenuItemSizeWithOptions (s, false, standardHeight, w, h, options);
}

void Look::drawPopupMenuSectionHeaderWithOptions (Graphics& g, const juce::Rectangle<int>& area, const String& s, const PopupMenu::Options&)
{
    const auto r = area.toFloat();
    text (g, s, { r.getX() + 0.9f * cap, r.getCentreY() }, 0.92f * cap, modern ? Colour (0xff9a9aa0) : ink.withMultipliedAlpha (0.62f), Face::UiBold, Align::Left, 0.0f, r.getWidth() - 1.6f * cap);
}

// O JUCE desenha esta seta por cima do menu inteiro: so a tarja dela pode ser pintada, ou o texto dos itens some.
void Look::drawPopupMenuUpDownArrowWithOptions (Graphics& g, int w, int h, bool up, const PopupMenu::Options&)
{
    const float one = Pixels (g).line (1.0f);
    g.setColour (paper.withAlpha (1.0f));
    g.fillRect (Rect (one, up ? one : 0.0f, (float) w - 2.0f * one, (float) h - one));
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
        g.setColour (juce::Colours::white.withAlpha ((nightSkin() ? 0.35f : 0.6f) * strength));
        g.drawLine ((float) w - size * k + 1.2f, (float) h - one, (float) w - one, (float) h - size * k + 1.2f, one);
    }
}

} // namespace ui
