#include "VectorRouter.h"

namespace ui
{

namespace P = es3::P;

namespace
{
constexpr float kTitle = 8.6f;            // altura da tarja com o nome

void smallText (Graphics& g, const String& s, Point c, float cap, Colour colour, float room, Face f = Face::Vector)
{
    const float w = textWidth (s, cap, f);
    Graphics::ScopedSaveState state (g);
    if (w > room) g.addTransform (juce::AffineTransform::scale (room / w, 1.0f, c.x, c.y));
    text (g, s, c, cap, colour, f);
}

void tinyArrow (Graphics& g, Point c)
{
    juce::Path t;
    t.addTriangle (c.x - 2.5f, c.y - 1.2f, c.x + 2.5f, c.y - 1.2f, c.x, c.y + 1.8f);
    g.setColour (col::vecDark);
    g.fillPath (t);
}

void titledBox (Graphics& g, Rect r, const String& title, const String& shown, bool menu, float rightReserve = 0.0f)
{
    g.setColour (col::vecTitle);
    g.fillRect (r);
    g.setColour (Colour (0xff011c28));
    g.fillRect (r.withTrimmedTop (kTitle).reduced (1.0f, 0.0f).withTrimmedBottom (1.0f));
    auto t = r.withHeight (kTitle).withTrimmedRight (rightReserve);
    if (menu)
    {
        tinyArrow (g, { t.getX() + 5.0f, t.getCentreY() });
        g.fillRect (Rect (t.getX() + 10.0f, t.getY() + 0.8f, 0.7f, kTitle - 1.6f));
        t.removeFromLeft (10.5f);
    }
    smallText (g, title, t.getCentre(), 5.0f, col::vecDark, t.getWidth() - 2.0f, Face::Label);
    const auto v = r.withTrimmedTop (kTitle);
    smallText (g, shown, { v.getCentreX(), v.getCentreY() - 0.3f }, 5.9f, col::vecText, v.getWidth() - 4.0f);
}

void outlineButton (Graphics& g, Rect r, const String& line1, const String& line2, bool lit)
{
    if (lit)
    {
        g.setGradientFill (juce::ColourGradient (Colour (0xffb6d2da), 0, r.getY(), Colour (0xff93bac5), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f);
    }
    else
    {
        g.setColour (Colour (0xff04212d));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (Colour (0xff1f5b6b));
        g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 0.9f);
    }
    const auto ink = lit ? Colour (0xff04202b) : Colour (0xff1d6577);
    const auto c = r.getCentre();
    if (line2.isEmpty()) smallText (g, line1, c, 6.1f, ink, r.getWidth() - 6);
    else
    {
        smallText (g, line1, c.translated (0, -4.4f), 5.3f, ink, r.getWidth() - 5, Face::Label);
        smallText (g, line2, c.translated (0, 4.2f), 5.3f, ink, r.getWidth() - 5, Face::Label);
    }
}

const Rect kSolo { 6, 336.5f, 39.5f, 21 }, kEnvMode { 48.2f, 336, 54.8f, 21.5f }, kCurve { 105.4f, 336, 54.8f, 21.5f }, kLoopMode { 163, 336, 54.8f, 21.5f },
           kLoopCount { 220.3f, 336, 54.8f, 21.5f }, kLoopSmooth { 277.8f, 336, 55, 21.5f }, kLoopRate { 335, 336, 159, 21.5f },
           kTimeScale { 497, 336, 55, 21.5f }, kFix { 555.7f, 336.5f, 39, 21 };
const Rect kRateSlider { 356, 336.5f, 118, 9.0f }, kAsSet { 403.4f, 347.4f, 22.6f, 8.6f }, kRateValue { 455, 346, 38.2f, 10.6f };
}

// ==================================================================== VectorPage
VectorPage::VectorPage (Services& s) : ParamControl (s, { 0, 277, 599, 84 }, -1)
{
    for (int p = P::VecMode; p <= P::VecTimeScale; ++p) watch (p);
    for (int i = 0; i < es3::kMaxVectorPoints; ++i) watch (P::point (i, P::PtTime));
}

int VectorPage::nearest (float x) const
{
    return juce::jlimit (0, count() - 1, juce::roundToInt ((x - 12.7f) / 574.75f * (float) (count() - 1)));
}

int VectorPage::segmentAt (float x) const
{
    return juce::jlimit (1, count() - 1, (int) std::floor ((x - 12.7f) / 574.75f * (float) (count() - 1)) + 1);
}

double VectorPage::loopCycle() const
{
    const int mode = index (P::VecLoopMode);
    if (mode == 0 || std::fabs (value (P::VecLoopRate)) <= 0.02f || loop() >= sustain()) return 0.0;
    double sum = mode == 3 ? 0.0 : (double) value (P::VecLoopSmooth);
    for (int i = loop() + 1; i <= sustain(); ++i) sum += value (P::point (i, P::PtTime));
    return sum;
}

int VectorPage::paramAt (Point p) const
{
    if (p.y < 333.0f)
    {
        if (p.y < 301.0f || p.y > 324.0f) return -1;
        const float distance = std::fabs (p.x - xOf (nearest (p.x)));
        return distance < 7.0f ? -1 : P::point (segmentAt (p.x), P::PtTime);
    }
    const std::pair<Rect, int> boxes[] = { { kEnvMode, P::VecEnvMode }, { kCurve, P::VecCurve }, { kLoopMode, P::VecLoopMode }, { kLoopCount, P::VecLoopCount },
                                           { kLoopSmooth, P::VecLoopSmooth }, { kLoopRate, P::VecLoopRate }, { kTimeScale, P::VecTimeScale }, { kSolo, P::VecSolo } };
    for (const auto& [r, param_] : boxes) if (r.contains (p)) return param_;
    return -1;
}

Rect VectorPage::menuArea (int p) const
{
    switch (p)
    {
        case P::VecEnvMode: return kEnvMode;      case P::VecCurve: return kCurve;          case P::VecLoopMode: return kLoopMode;
        case P::VecLoopCount: return kLoopCount;  case P::VecLoopSmooth: return kLoopSmooth; case P::VecLoopRate: return kRateValue;
        case P::VecTimeScale: return kTimeScale;  case P::VecSolo: return kSolo;
        default: break;
    }
    if (p >= P::Point0)
    {
        const int i = (p - P::Point0) / P::kPointFields;
        if (i > 0) return Rect (44, 13).withCentre ({ 0.5f * (xOf (i - 1) + xOf (i)), 312.0f });
    }
    return getBounds().toFloat();
}

float VectorPage::travel (int p) const { return p == P::VecLoopRate && ! rateByNumber ? kRateSlider.getWidth() : 200.0f; }

float VectorPage::adjust (int p, float v) const
{
    if (p != P::VecLoopRate) return v;
    if (std::fabs (v) < 0.025f) return 0.0f;                                     // encaixa em "as set"
    return v < 0.0f ? -es3::positionFromSyncIndex (es3::syncIndexFromPosition (-v)) : v;
}

void VectorPage::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    if (p.y < 333.0f)
    {
        if (e.mods.isPopupMenu()) { pointMenu (p); return; }
        const int n = nearest (p.x);
        const bool onPoint = std::fabs (p.x - xOf (n)) < 7.0f;
        if (e.mods.isShiftDown() && p.y > 292.0f) { addPoint (p.x); return; }
        if (e.mods.isAltDown() && onPoint) { deletePoint (n); return; }
        if (p.y >= 292.0f && p.y < 301.0f) { setOnce (P::VecSustain, (float) n + 1); refresh(); return; }       // tarja de cima: sustentacao
        if (p.y > 324.0f)                  { setOnce (P::VecLoop, (float) n + 1); refresh(); return; }          // tarja de baixo: loop
        if (onPoint || p.y < 292.0f)       { setOnce (P::VecSelected, (float) n + 1); refresh(); return; }
    }
    else if (! e.mods.isPopupMenu())
    {
        if (kFix.contains (p)) { fixTiming(); return; }
        if (kAsSet.contains (p)) { setOnce (P::VecLoopRate, 0.0f); refresh(); return; }
        if (kSolo.contains (p)) { setOnce (P::VecSolo, on (P::VecSolo) ? 0.0f : 1.0f); refresh(); return; }
        for (auto [r, choice] : { std::pair { kEnvMode, (int) P::VecEnvMode }, { kCurve, (int) P::VecCurve }, { kLoopMode, (int) P::VecLoopMode } })
            if (r.contains (p)) { choiceMenu (choice, r); return; }
        rateByNumber = kRateValue.contains (p);
        if (kRateSlider.contains (p))                                          // clique posiciona o marcador; arrastar continua dali
        {
            const float v = 2.0f * (p.x - kRateSlider.getX()) / kRateSlider.getWidth() - 1.0f;
            setOnce (P::VecLoopRate, adjust (P::VecLoopRate, juce::jlimit (-1.0f, 1.0f, v)));
            refresh();
        }
    }
    ParamControl::mouseDown (e);
}

void VectorPage::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int p = paramAt (at (e));
    if (p == P::VecLoopRate && ! kRateValue.contains (at (e))) setOnce (p, 0.0f);
    else if (p >= 0 && p != P::VecSolo && p != P::VecEnvMode && p != P::VecLoopMode && p != P::VecCurve) typeValue (p, menuArea (p));
}

std::vector<std::array<float, P::kPointFields>> VectorPage::readPoints() const
{
    std::vector<std::array<float, P::kPointFields>> list ((size_t) count());
    for (int i = 0; i < count(); ++i)
        for (int f = 0; f < P::kPointFields; ++f) list[(size_t) i][(size_t) f] = value (P::point (i, f));
    return list;
}

void VectorPage::writePoints (const std::vector<std::array<float, P::kPointFields>>& list)
{
    for (int i = 0; i < (int) list.size(); ++i)
        for (int f = 0; f < P::kPointFields; ++f) setOnce (P::point (i, f), list[(size_t) i][(size_t) f]);
    setOnce (P::VecCount, (float) list.size());
}

// O trecho e dividido no lugar do clique; os pontos seguintes mantem o tempo absoluto (como no manual).
void VectorPage::addPoint (float x)
{
    auto list = readPoints();
    if ((int) list.size() >= es3::kMaxVectorPoints) return;
    const int next = segmentAt (x);
    const float t = juce::jlimit (0.05f, 0.95f, (x - xOf (next - 1)) / (xOf (next) - xOf (next - 1)));
    const auto &a = list[(size_t) next - 1], &b = list[(size_t) next];
    std::array<float, P::kPointFields> fresh {};
    for (int f = P::PtMixX; f < P::kPointFields; ++f) fresh[(size_t) f] = es3::lerp (a[(size_t) f], b[(size_t) f], t);
    fresh[P::PtTime] = b[P::PtTime] * t;
    list[(size_t) next][P::PtTime] *= 1.0f - t;
    list.insert (list.begin() + next, fresh);
    const int s = sustain(), l = loop();
    writePoints (list);
    if (s >= next) setOnce (P::VecSustain, (float) s + 2);
    if (l >= next) setOnce (P::VecLoop, (float) l + 2);
    setOnce (P::VecSelected, (float) next + 1);
    refresh();
}

void VectorPage::deletePoint (int n)
{
    auto list = readPoints();
    if ((int) list.size() <= 3) return;
    const int s = sustain(), l = loop();
    if (n + 1 < (int) list.size()) list[(size_t) n + 1][P::PtTime] = juce::jmin (es3::kMaxTimeMs, list[(size_t) n + 1][P::PtTime] + list[(size_t) n][P::PtTime]);
    list.erase (list.begin() + n);
    list[0][P::PtTime] = 0.0f;
    writePoints (list);
    if (s >= n && s > 0) setOnce (P::VecSustain, (float) s);
    if (l >= n && l > 0) setOnce (P::VecLoop, (float) l);
    setOnce (P::VecSelected, (float) juce::jmin (juce::jmax (1, n), (int) list.size()));
    refresh();
}

// "Fix Timing": grava a escala de tempo nos proprios tempos e volta o Time Scaling para 100%.
void VectorPage::fixTiming()
{
    const float k = std::pow (10.0f, value (P::VecTimeScale));
    for (int i = 1; i < count(); ++i) setOnce (P::point (i, P::PtTime), value (P::point (i, P::PtTime)) * k);
    setOnce (P::VecLoopSmooth, value (P::VecLoopSmooth) * k);
    setOnce (P::VecTimeScale, 0.0f);
    refresh();
}

void VectorPage::pointMenu (Point p)
{
    const int n = nearest (p.x), segment = segmentAt (p.x);
    juce::PopupMenu m;
    m.addSectionHeader ("Ponto " + String (n + 1));
    m.addItem (1, "Selecionar", true, index (P::VecSelected) == n + 1);
    m.addItem (2, utf8 ("Ponto de sustentação"), true, sustain() == n);
    m.addItem (3, "Ponto de loop", true, loop() == n);
    m.addItem (4, "Excluir ponto  (Alt + clique)", count() > 3);
    m.addSeparator();
    m.addItem (5, "Adicionar ponto aqui  (Shift + clique)", count() < es3::kMaxVectorPoints);
    m.addItem (6, utf8 ("Digitar o tempo até o ponto ") + String (segment + 1) + utf8 ("…"));
    if (auto h = services.hostMenu (P::point (segment, P::PtTime)); h.getNumItems() > 0) m.addSubMenu (utf8 ("Automação do tempo (host)"), h);
    services.showMenu (m, menuOptions (Rect (2, 2).withCentre (p)), [this, n, segment, x = p.x, safe = juce::Component::SafePointer<VectorPage> (this)] (int choice)
    {
        if (safe == nullptr) return;
        if (choice == 1) setOnce (P::VecSelected, (float) n + 1);
        if (choice == 2) setOnce (P::VecSustain, (float) n + 1);
        if (choice == 3) setOnce (P::VecLoop, (float) n + 1);
        if (choice == 4) deletePoint (n);
        if (choice == 5) addPoint (x);
        if (choice == 6) typeValue (P::point (segment, P::PtTime), menuArea (P::point (segment, P::PtTime)));
        refresh();
    });
}

void VectorPage::drawPoint (Graphics& g, Point c, bool selected) const
{
    const auto colour = selected ? col::lime : Colour (0xff2f6e80);
    g.setColour (Colour (0xff012030));
    g.fillRect (Rect (13, 12).withCentre (c));
    g.setColour (colour);
    juce::Path ring;
    ring.addPolygon (c, 8, 4.0f, juce::MathConstants<float>::pi / 8.0f);
    g.strokePath (ring, juce::PathStrokeType (selected ? 1.4f : 1.1f));
    for (int k = 0; k < 4; ++k) g.drawLine ({ polar (c, 4.0f, 90.0f * (float) k), polar (c, 6.2f, 90.0f * (float) k) }, selected ? 1.5f : 1.1f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (Rect (2.8f, 2.4f).withCentre (c));
}

void VectorPage::draw (Graphics& g)
{
    // ---- pontos
    const Rect inside (6, 294, 588.5f, 36.7f);
    g.setColour (Colour (0xff011f2c)); g.fillRect (inside);
    g.setColour (col::vecStrip);
    g.fillRect (Rect (6, 294, 588.5f, 6.7f));
    g.fillRect (Rect (6, 324, 588.5f, 6.7f));
    g.setColour (col::vecTitle.withAlpha (0.8f));
    g.fillRect (Rect (6, 294, 0.8f, 36.7f)); g.fillRect (Rect (593.7f, 294, 0.8f, 36.7f));

    const int n = count(), selected = juce::jmin (index (P::VecSelected), n) - 1;
    const double cycle = loopCycle();
    for (int i = 1; i < n; ++i)
    {
        const float a = xOf (i - 1), b = xOf (i), c = 0.5f * (a + b);
        g.setColour (Colour (0xff2b6475));
        g.fillRect (Rect (a + 6.5f, 311.5f, b - a - 13.0f, 1.1f));
        const float ms = value (P::point (i, P::PtTime));
        const bool percent = cycle > 0.0 && i > loop() && i <= sustain();
        const String number = percent ? String (100.0 * ms / cycle, 1) : (ms < 9.95f ? String (ms, 1) : String (juce::roundToInt (ms)));
        const float room = b - a - 13.0f;
        smallText (g, number, { c, 306.2f }, 6.1f, col::vecText, room);
        smallText (g, percent ? "%" : "ms", { c, 317.8f }, 5.9f, col::vecText.withAlpha (0.92f), room);
    }
    for (int i = 0; i < n; ++i)
    {
        text (g, String (i + 1), { xOf (i) + (i == 0 ? 0.6f : (i == n - 1 ? -1.0f : 0.0f)), 286.0f }, 6.3f, i == selected ? juce::Colours::white : Colour (0xffc3d2d8),
              i == selected ? Face::VectorBold : Face::Vector);
        drawPoint (g, { xOf (i), 312.0f }, i == selected);
    }

    // ---- bandeiras S (sustentacao) e L (loop)
    auto flag = [&] (float x, bool down, const char* letter)
    {
        const float y0 = down ? 293.0f : 320.3f, y1 = down ? 304.6f : 331.4f, tip = 2.8f;
        juce::Path p;
        if (down) { p.startNewSubPath (x - 3.4f, y0); p.lineTo (x + 3.4f, y0); p.lineTo (x + 3.4f, y1 - tip); p.lineTo (x, y1); p.lineTo (x - 3.4f, y1 - tip); }
        else      { p.startNewSubPath (x - 3.4f, y1); p.lineTo (x + 3.4f, y1); p.lineTo (x + 3.4f, y0 + tip); p.lineTo (x, y0); p.lineTo (x - 3.4f, y0 + tip); }
        p.closeSubPath();
        g.setColour (Colour (0xffc9d9de));
        g.fillPath (p);
        g.setColour (Colour (0xff02202b));
        g.strokePath (p, juce::PathStrokeType (0.8f));
        text (g, letter, { x, down ? 297.4f : 327.2f }, 4.9f, Colour (0xff021a24), Face::VectorBold);
    };
    const int mode = index (P::VecLoopMode);
    if (mode != 0 && loop() < sustain())
    {
        const float a = xOf (loop()) + 5.5f, b = xOf (sustain()) - 1.0f;
        g.setColour (Colour (0xff02303d));
        for (float x = a + (mode != 1 ? 7.0f : 0.0f); x < b - (mode != 2 ? 8.0f : 2.0f); x += 2.0f) g.fillRect (Rect (x, 325.6f, 1.0f, 3.2f));
        auto arrow = [&] (float x, float dir) { juce::Path t; t.addTriangle (x, 324.9f, x, 329.7f, x + 4.4f * dir, 327.3f); g.fillPath (t); };
        if (mode != 2) { arrow (b - 7.0f, 1.0f); g.fillRect (Rect (b - 1.2f, 324.9f, 1.0f, 4.8f)); }
        if (mode != 1) { arrow (a + 6.0f, -1.0f); }
    }
    flag (xOf (sustain()), true, "S");
    flag (xOf (loop()), false, "L");

    // ---- linha de botoes
    outlineButton (g, kSolo, "Solo", "Point", on (P::VecSolo));
    titledBox (g, kEnvMode, "ENV Mode", textOf (P::VecEnvMode), true);
    titledBox (g, kCurve, "Curve", textOf (P::VecCurve), false);
    titledBox (g, kLoopMode, "Loop Mode", textOf (P::VecLoopMode), true);
    titledBox (g, kLoopCount, "Loop Count", textOf (P::VecLoopCount), false);
    const float smooth = value (P::VecLoopSmooth);
    titledBox (g, kLoopSmooth, "Loop Smooth", cycle > 0.0 && mode != 3 ? String (100.0 * smooth / cycle, 1) + "%" : textOf (P::VecLoopSmooth), false);
    titledBox (g, kTimeScale, "Time Scaling", textOf (P::VecTimeScale), false);
    outlineButton (g, kFix, "Fix", "Timing", false);

    // ---- Loop Rate
    g.setColour (col::vecTitle);
    g.fillRect (kLoopRate);
    text (g, "sync", { 345.3f, 341.2f }, 4.7f, col::vecDark, Face::Label);
    text (g, "free", { 484.0f, 341.2f }, 4.7f, col::vecDark, Face::Label);
    g.setColour (Colour (0xff032b38));
    g.fillRect (kRateSlider);
    g.setColour (Colour (0xff14586a));
    for (float x = kRateSlider.getX() + 0.7f; x < kRateSlider.getRight(); x += 2.0f) g.fillRect (Rect (x, kRateSlider.getY() + 0.6f, 0.9f, kRateSlider.getHeight() - 1.2f));
    text (g, "Loop Rate", { 356.0f, 351.6f }, 5.0f, col::vecDark, Face::Label);
    const float rate = value (P::VecLoopRate);
    const bool asSet = std::fabs (rate) <= 0.02f;
    g.setColour (col::vecDark);
    g.fillRect (Rect (kRateSlider.getCentreX() - 0.4f, 345.5f, 0.8f, 2.4f));
    if (asSet) { g.setColour (Colour (0xffa6c8d1)); g.fillRoundedRectangle (kAsSet, 2.2f); }
    g.setColour (col::vecDark);
    g.drawRoundedRectangle (kAsSet, 2.2f, 0.9f);
    text (g, "as set", kAsSet.getCentre(), 4.3f, col::vecDark, Face::Label);
    g.setColour (Colour (0xff011c28));
    g.fillRect (kRateValue);
    smallText (g, asSet ? String ("--") : textOf (P::VecLoopRate), kRateValue.getCentre().translated (0, -0.2f), 5.9f, col::vecText, kRateValue.getWidth() - 3);
    const float mx = kRateSlider.getX() + kRateSlider.getWidth() * 0.5f * (1.0f + rate);
    juce::Path marker;
    marker.addTriangle (mx - 3.1f, kRateSlider.getY(), mx + 3.1f, kRateSlider.getY(), mx, kRateSlider.getY() + 4.4f);
    g.setColour (col::lime);
    g.fillPath (marker);
    g.fillRect (Rect (mx - 0.6f, kRateSlider.getY() + 2.0f, 1.2f, kRateSlider.getHeight() - 2.0f));
}

// ==================================================================== RouterPage
namespace
{
constexpr float kColumn = 59.0f, kSliderTop = 284.6f, kSliderBottom = 351.6f;
float columnX (int slot) { return 6.0f + kColumn * (float) slot; }
Rect routerBox (int slot, int row) { return { columnX (slot), 280.6f + 26.2f * (float) row, 43.5f, 21.6f }; }        // 0 Target, 1 via, 2 Source
Rect routerToggle (int slot, int row) { return { columnX (slot) + 28.5f, 280.6f + 26.2f * (float) row, 15.0f, kTitle }; }
Rect routerSlider (int slot) { return { columnX (slot) + 45.0f, kSliderTop - 4.0f, 13.0f, kSliderBottom - kSliderTop + 8.0f }; }
float intensityY (float v) { return 0.5f * (kSliderTop + kSliderBottom) - 0.5f * (kSliderBottom - kSliderTop) * v; }
}

RouterPage::RouterPage (Services& s) : ParamControl (s, { 0, 277, 599, 84 }, -1)
{
    for (int p = P::Router0; p < P::Point0; ++p) watch (p);
}

int RouterPage::paramAt (Point p) const
{
    const int slot = (int) std::floor ((p.x - 6.0f) / kColumn);
    if (slot < 0 || slot >= es3::kNumRouters) return -1;
    if (routerToggle (slot, 0).contains (p)) return P::router (slot, P::RBypass);
    if (routerToggle (slot, 1).contains (p)) return P::router (slot, P::RInv);
    if (routerBox (slot, 0).contains (p)) return P::router (slot, P::RTarget);
    if (routerBox (slot, 1).contains (p)) return P::router (slot, P::RVia);
    if (routerBox (slot, 2).contains (p)) return P::router (slot, P::RSource);
    if (routerSlider (slot).contains (p))
    {
        const int a = P::router (slot, P::RInt), b = P::router (slot, P::RViaInt);
        if (index (P::router (slot, P::RVia)) == 0) return a;
        const float ya = intensityY (value (a)), yb = intensityY (value (b));
        if (std::fabs (ya - yb) < 5.0f) return p.x < routerSlider (slot).getCentreX() ? a : b;       // triangulo esquerdo ou direito
        return std::fabs (p.y - ya) < std::fabs (p.y - yb) ? a : b;
    }
    return -1;
}

Rect RouterPage::menuArea (int p) const
{
    const int slot = (p - P::Router0) / P::kRouterFields, field = (p - P::Router0) % P::kRouterFields;
    if (field == P::RTarget) return routerBox (slot, 0);
    if (field == P::RVia)    return routerBox (slot, 1);
    if (field == P::RSource) return routerBox (slot, 2);
    return Rect (44, 13).withCentre ({ columnX (slot) + 22, 316 });
}

void RouterPage::intensityTag (int p, Point anchor)
{
    const int slot = (p - P::Router0) / P::kRouterFields;
    auto s = String (spec (p).name) + ":  " + textOf (p);
    const auto target = (es3::Target) index (P::router (slot, P::RTarget));
    if (es3::isPitchTarget (target)) s += "   (" + String (juce::roundToInt (es3::pitchModCents (value (p)))) + " cents)";
    else if (es3::isScaledTarget (target)) s += "   (x " + String (es3::scaledTargetFactor (value (p)), 2) + ")";
    services.showTag (anchor, s);
}

void RouterPage::mouseDown (const juce::MouseEvent& e)
{
    const auto pos = at (e);
    const int p = paramAt (pos);
    both = false;
    if (p < 0) return;
    if (! e.mods.isPopupMenu())
    {
        const int field = (p - P::Router0) % P::kRouterFields, slot = (p - P::Router0) / P::kRouterFields;
        if (field == P::RTarget || field == P::RVia || field == P::RSource) { choiceMenu (p, menuArea (p)); return; }
        if (field == P::RBypass || field == P::RInv) { setOnce (p, on (p) ? 0.0f : 1.0f); refresh(); return; }
        const float ya = intensityY (value (P::router (slot, P::RInt))), yb = intensityY (value (P::router (slot, P::RViaInt)));
        if (index (P::router (slot, P::RVia)) != 0 && pos.y > std::min (ya, yb) + 5 && pos.y < std::max (ya, yb) - 5)       // entre os triangulos: move os dois
        {
            both = true; slotBoth = slot;
            a0 = value (P::router (slot, P::RInt)); b0 = value (P::router (slot, P::RViaInt));
            begin (P::router (slot, P::RInt)); begin (P::router (slot, P::RViaInt));
            return;
        }
        intensityTag (p, pos);
    }
    ParamControl::mouseDown (e);
}

void RouterPage::mouseDrag (const juce::MouseEvent& e)
{
    if (both)
    {
        const float d = juce::jlimit (-1.0f - std::min (a0, b0), 1.0f - std::max (a0, b0),
                                      -(float) e.getDistanceFromDragStartY() * 2.0f / (kSliderBottom - kSliderTop) * (e.mods.isShiftDown() ? 0.1f : 1.0f));
        set (P::router (slotBoth, P::RInt), a0 + d);
        set (P::router (slotBoth, P::RViaInt), b0 + d);
        refresh();
        intensityTag (P::router (slotBoth, P::RViaInt), at (e));
        return;
    }
    ParamControl::mouseDrag (e);
    if (dragging >= 0) intensityTag (dragging, at (e));
}

void RouterPage::mouseUp (const juce::MouseEvent& e)
{
    if (both) { end (P::router (slotBoth, P::RInt)); end (P::router (slotBoth, P::RViaInt)); both = false; services.hideTag(); }
    else ParamControl::mouseUp (e);
}

void RouterPage::draw (Graphics& g)
{
    for (int i = 0; i < es3::kNumRouters; ++i)
    {
        const bool bypassed = on (P::router (i, P::RBypass)), hasVia = index (P::router (i, P::RVia)) != 0;
        const bool active = index (P::router (i, P::RTarget)) != 0 && index (P::router (i, P::RSource)) != 0 && ! bypassed;
        titledBox (g, routerBox (i, 0), "Target", textOf (P::router (i, P::RTarget)), true, 15.0f);
        titledBox (g, routerBox (i, 1), "via", textOf (P::router (i, P::RVia)), true, 15.0f);
        titledBox (g, routerBox (i, 2), "Source", textOf (P::router (i, P::RSource)), true);
        for (auto [row, caption, param_] : { std::tuple { 0, "b/p", P::router (i, P::RBypass) }, { 1, "inv", P::router (i, P::RInv) } })
        {
            const auto r = routerToggle (i, row).reduced (0.8f);
            const bool lit = on (param_);
            g.setColour (lit ? col::orange : Colour (0xff0b4f60));
            g.fillRoundedRectangle (r, 1.6f);
            text (g, caption, r.getCentre(), 4.5f, lit ? Colour (0xff1d1004) : Colour (0xff03222d), Face::Label);
        }
        if (bypassed)
        {
            g.setColour (Colour (0x99011923));
            g.fillRect (routerBox (i, 0).withTrimmedTop (kTitle)); g.fillRect (routerBox (i, 1).withTrimmedTop (kTitle)); g.fillRect (routerBox (i, 2).withTrimmedTop (kTitle));
        }

        // ---- intensidade
        const auto s = routerSlider (i);
        const float x = s.getCentreX();
        g.setColour (Colour (0xff021821)); g.fillRoundedRectangle (s, 2.0f);
        g.setColour (Colour (0xff14505f)); g.drawRoundedRectangle (s.reduced (0.4f), 2.0f, 0.7f);
        g.setColour (Colour (0xff1c5c6c));
        for (int k = 0; k <= 8; ++k) g.fillRect (Rect (x - (k % 4 == 0 ? 4.0f : 2.4f), kSliderTop + 8.5f * (float) k - 0.3f, k % 4 == 0 ? 8.0f : 4.8f, 0.7f));
        const float ya = intensityY (value (P::router (i, P::RInt))), yb = hasVia ? intensityY (value (P::router (i, P::RViaInt))) : intensityY (0.0f);
        g.setColour (active ? col::orange : Colour (0xff50616a));
        g.fillRect (Rect (x - 1.3f, std::min (ya, yb), 2.6f, std::max (0.6f, std::fabs (ya - yb))));
        auto handle = [&] (float y, float side)
        {
            juce::Path t;
            t.addTriangle (x + side * 6.2f, y - 3.6f, x + side * 6.2f, y + 3.6f, x + side * 0.6f, y);
            g.setColour (Colour (0xff011019)); g.strokePath (t, juce::PathStrokeType (1.0f));
            g.setColour (side < 0 ? Colour (0xffcfdfe4) : col::lime);
            g.fillPath (t);
        };
        handle (ya, -1.0f);
        if (hasVia) handle (yb, 1.0f);
    }
}

// ==================================================================== TargetBox
namespace
{
const Rect kX { 600, 278.4f, 45.5f, 39.8f }, kY { 600, 319.0f, 45.5f, 39.8f };
constexpr float kTargetHeight = 20.2f;

void targetHalf (Graphics& g, Rect r, const String& title, const String& target, const String& amount)
{
    titledBox (g, r.withHeight (kTargetHeight + 0.8f), title, target, true);
    titledBox (g, r.withTrimmedTop (kTargetHeight), "Int", amount, false);
}
}

TargetBox::TargetBox (Services& s) : ParamControl (s, { 599, 277, 48, 83 }, -1)
{
    for (int p : { P::VecXTarget, P::VecXInt, P::VecYTarget, P::VecYInt }) watch (p);
}

int TargetBox::paramAt (Point p) const
{
    if (kX.contains (p)) return p.y < kX.getY() + kTargetHeight ? P::VecXTarget : P::VecXInt;
    if (kY.contains (p)) return p.y < kY.getY() + kTargetHeight ? P::VecYTarget : P::VecYInt;
    return -1;
}

Rect TargetBox::menuArea (int p) const
{
    const auto r = p == P::VecXTarget || p == P::VecXInt ? kX : kY;
    return p == P::VecXTarget || p == P::VecYTarget ? r.withHeight (kTargetHeight) : r.withTrimmedTop (kTargetHeight + kTitle);
}

void TargetBox::mouseDown (const juce::MouseEvent& e)
{
    const int p = paramAt (at (e));
    if ((p == P::VecXTarget || p == P::VecYTarget) && ! e.mods.isPopupMenu()) choiceMenu (p, menuArea (p));
    else ParamControl::mouseDown (e);
}

void TargetBox::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int p = paramAt (at (e));
    if (p == P::VecXInt || p == P::VecYInt) typeValue (p, menuArea (p));
}

void TargetBox::draw (Graphics& g)
{
    targetHalf (g, kX, "X Target", textOf (P::VecXTarget), String (value (P::VecXInt), 2));
    targetHalf (g, kY, "Y Target", textOf (P::VecYTarget), String (value (P::VecYInt), 2));
}

// ==================================================================== PageButtons
namespace
{
const Rect kRouterButton { 652, 277, 45, 21 }, kVectorButton { 652, 300, 45, 20.5f }, kModeBox { 652, 327, 45, 26.5f };
}

PageButtons::PageButtons (Services& s, std::function<void (bool)> onChange)
    : ParamControl (s, { 650, 275, 49, 84 }, P::VecMode), changed (std::move (onChange)) {}

void PageButtons::mouseDown (const juce::MouseEvent& e)
{
    const auto p = at (e);
    if (kModeBox.contains (p))
    {
        if (e.mods.isPopupMenu()) paramMenu (P::VecMode, kModeBox);
        else choiceMenu (P::VecMode, kModeBox);
        return;
    }
    if (kRouterButton.contains (p)) changed (true);
    if (kVectorButton.contains (p)) changed (false);
    repaint();
}

void PageButtons::draw (Graphics& g)
{
    const bool router = services.processor.uiState().routerPage;
    outlineButton (g, kRouterButton, "Router", {}, router);
    outlineButton (g, kVectorButton, "Vector", {}, ! router);
    g.setColour (col::vecTitle);
    g.fillRect (kModeBox);
    tinyArrow (g, { kModeBox.getX() + 5.0f, kModeBox.getY() + 5.5f });
    text (g, "Vector", { kModeBox.getX() + 27.0f, kModeBox.getY() + 4.9f }, 5.0f, col::vecDark, Face::Label);
    text (g, "Mode", { kModeBox.getX() + 28.5f, kModeBox.getY() + 12.2f }, 5.0f, col::vecDark, Face::Label);
    const auto v = kModeBox.withTrimmedTop (16.4f).reduced (1.0f, 0.0f).withTrimmedBottom (1.0f);
    g.setColour (Colour (0xff011c28));
    g.fillRect (v);
    smallText (g, textOf (P::VecMode), v.getCentre(), 5.9f, col::vecText, v.getWidth() - 3);
}

} // namespace ui
