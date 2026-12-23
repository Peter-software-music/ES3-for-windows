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

    // Tamanho do texto, igual no menu, nos submenus e em todos os menus do ES3. Com a janela grande, ele cresce menos que ela.
    void setMenuScale (float windowScale)            { cap = capFor (windowScale); }
    static float capFor (float windowScale)          { return 8.2f * juce::jlimit (0.55f, 1.35f, std::pow (juce::jmax (0.3f, windowScale), -0.55f)); }
    static int rowHeight (float cap)                 { return juce::roundToInt (2.1f * cap); }

    void drawPopupMenuBackgroundWithOptions (Graphics&, int width, int height, const juce::PopupMenu::Options&) override;
    void drawPopupMenuItemWithOptions (Graphics&, const juce::Rectangle<int>&, bool highlighted, const juce::PopupMenu::Item&, const juce::PopupMenu::Options&) override;
    void drawPopupMenuSectionHeaderWithOptions (Graphics&, const juce::Rectangle<int>&, const String&, const juce::PopupMenu::Options&) override;
    void drawPopupMenuUpDownArrowWithOptions (Graphics&, int width, int height, bool up, const juce::PopupMenu::Options&) override;
    void getIdealPopupMenuItemSizeWithOptions (const String&, bool separator, int standardHeight, int& width, int& height, const juce::PopupMenu::Options&) override;
    void getIdealPopupMenuSectionHeaderSizeWithOptions (const String&, int standardHeight, int& width, int& height, const juce::PopupMenu::Options&) override;
    juce::Font getPopupMenuFont() override           { return font (Face::Ui, cap); }

    void drawCornerResizer (Graphics&, int, int, bool, bool) override;

private:
    static void brushed (Graphics&, int width, int height);
    float cap = capFor (1.0f);
    bool modern = false;
    Colour paper, ink, faint, line, frame, barTop, barLow, barInk;
};

} // namespace ui
