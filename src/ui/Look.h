// Menus e pequenos componentes do JUCE com a cara do ES3.
#pragma once

#include "Theme.h"

namespace ui
{

class Look final : public juce::LookAndFeel_V4
{
public:
    Look() { update (false); }
    void update (bool modernMenus);                  // barra e skin em uso

    void drawPopupMenuBackgroundWithOptions (Graphics&, int width, int height, const juce::PopupMenu::Options&) override;
    void drawPopupMenuItemWithOptions (Graphics&, const juce::Rectangle<int>&, bool highlighted, const juce::PopupMenu::Item&, const juce::PopupMenu::Options&) override;
    void drawPopupMenuSectionHeaderWithOptions (Graphics&, const juce::Rectangle<int>&, const String&, const juce::PopupMenu::Options&) override;
    void drawPopupMenuUpDownArrowWithOptions (Graphics&, int width, int height, bool up, const juce::PopupMenu::Options&) override;
    void getIdealPopupMenuItemSizeWithOptions (const String&, bool separator, int standardHeight, int& width, int& height, const juce::PopupMenu::Options&) override;
    void getIdealPopupMenuSectionHeaderSizeWithOptions (const String&, int standardHeight, int& width, int& height, const juce::PopupMenu::Options&) override;
    juce::Font getPopupMenuFont() override           { return font (face(), 8.4f); }

    void drawCornerResizer (Graphics&, int, int, bool, bool) override;

private:
    Face face() const                                { return modern ? Face::VectorBold : Face::Vector; }
    static float cap (const juce::PopupMenu::Options&);        // com a janela grande, o menu cresce menos que ela
    static void brushed (Graphics&, int width, int height);
    bool modern = false;
    Colour paper, ink, faint, line, frame, barTop, barLow, barInk;
};

} // namespace ui
