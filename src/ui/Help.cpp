#include "Help.h"

namespace ui
{

namespace
{
const Rect kList { 14, 54, 150, 446 }, kCard { 172, 54, 514, 446 }, kText { 188, 88, 476, 400 }, kBar { 670, 92, 8, 392 }, kClose { 612, 60, 64, 15 };
constexpr float kCap = 6.4f, kLine = 12.2f, kNames = 124.0f;
}

// ==================================================================== texto que rola
class HelpPage::Sheet final : public juce::Component
{
public:
    explicit Sheet (HelpPage& p) : page (p) { setBounds (kText.getUnion (kBar).toNearestInt()); }

    float show (const HelpTopic* t)
    {
        topic = t;
        offset = 0.0f;
        length = layout (nullptr);
        repaint();
        return length;
    }

    void scrollTo (float y)
    {
        const float to = juce::jlimit (0.0f, juce::jmax (0.0f, length - kText.getHeight()), y);
        if (to != offset) { offset = to; repaint(); }
    }
    void scrollBy (float dy) { scrollTo (offset + dy); }

    void paint (Graphics& g) override
    {
        {
            Graphics::ScopedSaveState state (g);
            g.reduceClipRegion (juce::Rectangle<int> (0, 0, (int) kText.getWidth(), getHeight()));
            const Pixels px (g);
            g.addTransform (juce::AffineTransform::translation (0.0f, -px (offset)));
            layout (&g);
        }
        if (length <= kText.getHeight()) return;
        const auto bar = thumb();
        g.setColour (metal (0xff7b969f).withAlpha (0.55f));
        g.fillRoundedRectangle (track(), 3.0f);
        g.setColour (dragging ? look().value : ink (0xff4a626c));
        g.fillRoundedRectangle (bar.reduced (1.0f), 3.0f);
    }

    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { scrollBy (-w.deltaY * (w.isReversed ? -1.0f : 1.0f) * 190.0f); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        page.grabKeyboardFocus();
        dragging = length > kText.getHeight() && e.position.x > track().getX() - 6.0f;
        if (! dragging) { grabbed = offset; return; }
        const auto bar = thumb();
        if (! bar.expanded (6.0f, 0.0f).contains (e.position)) scrollTo ((e.position.y - 0.5f * bar.getHeight()) / (getHeightF() - bar.getHeight()) * (length - kText.getHeight()));
        grabbed = offset;
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const float dy = (float) e.getDistanceFromDragStartY();
        scrollTo (dragging ? grabbed + dy / (getHeightF() - thumb().getHeight()) * (length - kText.getHeight()) : grabbed - dy);
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }

private:
    float getHeightF() const { return (float) getHeight(); }
    Rect track() const       { return { kBar.getX() - kText.getX(), 0.0f, kBar.getWidth(), getHeightF() }; }
    Rect thumb() const
    {
        const float h = juce::jmax (26.0f, getHeightF() * kText.getHeight() / juce::jmax (1.0f, length));
        return track().withHeight (h).translated (0.0f, (getHeightF() - h) * offset / juce::jmax (1.0f, length - kText.getHeight()));
    }

    // Mede (g vazio) ou desenha. Devolve a altura total.
    float layout (Graphics* g) const
    {
        if (topic == nullptr) return 0.0f;
        const auto strong = ink (0xff10262f), soft = ink (0xff24404b);
        const float width = kText.getWidth() - 8.0f;
        float y = 4.0f;
        bool line = false;                                     // risco entre uma explicacao e outra
        for (const auto& item : topic->items)
        {
            const bool entry = item.kind == HelpItem::Entry;
            const float room = entry ? width - kNames : width, x = entry ? kNames : 0.0f;
            const float height = item.kind == HelpItem::Heading ? 0.0f : paragraphHeight (item.body, room, kCap, kLine) - kLine;       // sem a linha de folga
            if (item.kind == HelpItem::Heading)
            {
                y += y > 5.0f ? 10.0f : 0.0f;
                if (visible (g, y, 20.0f)) text (*g, item.title, { 0.0f, y + 6.0f }, 8.0f, strong, Face::UiBold, Align::Left);
                y += 20.0f;
                line = false;
                continue;
            }
            if (entry && line && visible (g, y, 1.0f)) { g->setColour (metal (0xff8ea5ad).withAlpha (0.65f)); g->fillRect (Pixels (*g) (Rect (0.0f, y, width, Pixels (*g).one()))); }
            if (entry) y += 5.0f;
            if (visible (g, y, height))
            {
                if (entry) paragraph (*g, item.title, { 0.0f, y, kNames - 10.0f, 0.0f }, kCap, kLine, strong, Face::UiBold);
                paragraph (*g, item.body, { x, y, room, 0.0f }, kCap, kLine, soft);
            }
            y += juce::jmax (height, entry ? paragraphHeight (item.title, kNames - 10.0f, kCap, kLine, Face::UiBold) - kLine : 0.0f) + (entry ? 5.0f : 7.0f);
            line = entry;
        }
        return y + 8.0f;
    }

    bool visible (const Graphics* g, float y, float h) const { return g != nullptr && y + h > offset - 14.0f && y < offset + kText.getHeight() + 14.0f; }

    HelpPage& page;
    const HelpTopic* topic = nullptr;
    float offset = 0.0f, length = 0.0f, grabbed = 0.0f;
    bool dragging = false;
};

// ==================================================================== pagina
HelpPage::HelpPage (std::function<void()> whenClosed) : closed (std::move (whenClosed)), sheet (std::make_unique<Sheet> (*this))
{
    setVisible (false);
    setWantsKeyboardFocus (true);
    addAndMakeVisible (backdrop);
    addAndMakeVisible (*sheet);
}

HelpPage::~HelpPage() = default;

void HelpPage::resized() { backdrop.setBounds (getLocalBounds()); }

void HelpPage::open (bool terms)
{
    list = helpTopics();
    setVisible (true);
    backdrop.redraw();
    choose (terms ? (int) list.size() - 1 : 0);
    if (isShowing()) grabKeyboardFocus();
}

void HelpPage::redraw()
{
    backdrop.redraw();
    if (! isVisible()) return;
    list = helpTopics();
    choose (current);
}

void HelpPage::choose (int topic)
{
    current = juce::jlimit (0, juce::jmax (0, (int) list.size() - 1), topic);
    length = sheet->show (list.empty() ? nullptr : &list[(size_t) current]);
    repaint();
}

Rect HelpPage::topicArea (int i) const { return { kList.getX() + 10.0f, kList.getY() + 32.0f + 21.0f * (float) i, kList.getWidth() - 20.0f, 17.0f }; }

int HelpPage::buttonAt (Point p) const
{
    if (kClose.contains (p)) return -2;
    for (int i = 0; i < (int) list.size(); ++i) if (topicArea (i).contains (p)) return i;
    return -1;
}

void HelpPage::mouseDown (const juce::MouseEvent& e)
{
    const int b = buttonAt (e.position);
    if (b >= 0) choose (b);
    if (b == -2) closed();
}

void HelpPage::mouseMove (const juce::MouseEvent& e) { if (const int b = buttonAt (e.position); b != hover) { hover = b; repaint(); } }

bool HelpPage::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)   { closed(); return true; }
    if (k == juce::KeyPress::downKey)     { sheet->scrollBy (24.0f); return true; }
    if (k == juce::KeyPress::upKey)       { sheet->scrollBy (-24.0f); return true; }
    if (k == juce::KeyPress::pageDownKey) { sheet->scrollBy (360.0f); return true; }
    if (k == juce::KeyPress::pageUpKey)   { sheet->scrollBy (-360.0f); return true; }
    if (k == juce::KeyPress::rightKey)    { choose (current + 1); return true; }
    if (k == juce::KeyPress::leftKey)     { choose (current - 1); return true; }
    return false;
}

void HelpPage::paintBackdrop (Graphics& g)
{
    const Rect page (0, kHeader, kWidth, kHeight - kHeader);
    g.setGradientFill (juce::ColourGradient (metal (0xffc3cfd3), 0, page.getY(), metal (0xff8ea5ad), 0, page.getBottom(), false));
    g.fillRect (Rect (0, 0, kWidth, kHeight));
    brushed (g, page, darkSkin() ? 0.03f : 0.05f, 47);
    card (g, kList, say ("Ajuda", "Help"));
    card (g, kCard, {});
}

void HelpPage::paintOverChildren (Graphics& g)
{
    for (int i = 0; i < (int) list.size(); ++i) bevelButton (g, topicArea (i), list[(size_t) i].title, i == current || i == hover);
    if (! list.empty()) text (g, list[(size_t) current].title, { kCard.getX() + 14.0f, kCard.getY() + 14.0f }, 9.0f, ink (0xff10262f), Face::Heavy, Align::Left);
    bevelButton (g, kClose, say ("Fechar", "Close"), hover == -2);
}

} // namespace ui
