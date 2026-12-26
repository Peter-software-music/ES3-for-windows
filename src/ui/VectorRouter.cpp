#include "VectorRouter.h"

#include "Modern.h"

namespace ui
{

namespace P = es3::P;

namespace
{
constexpr float kTitle = 9.0f;            // altura da tarja com o nome
constexpr float kArrow = 9.0f;            // largura da setinha de menu

Colour faded (Colour c, bool dim)  { return dim ? c.interpolatedWith (look().bandMid, 0.55f) : c; }
Face plain() { return modernSkin() ? Face::Small : Face::Vector; }
Face bold()  { return modernSkin() ? Face::Heavy : Face::VectorBold; }

// Os campos da skin Moderna tem os cantos arredondados
void fill (Graphics& g, Rect r, float corner) { if (modernSkin()) g.fillRoundedRectangle (r, corner); else g.fillRect (r); }

void tinyArrow (Graphics& g, Point c, Colour colour)
{
    juce::Path t;
    t.addTriangle (c.x - 2.5f, c.y - 1.3f, c.x + 2.5f, c.y - 1.3f, c.x, c.y + 1.7f);
    g.setColour (colour);
    g.fillPath (t);
}

// Tarja com o nome e, embaixo, o valor em uma caixa. As bordas caem sempre em pixels inteiros. Apertado, o campo troca a cor
// da tarja e da moldura pela da pagina em uso; o valor continua igual.
void titledBox (Graphics& g, Rect area, const String& title, const String& shown, bool menu, bool pressed, bool dim = false, float rightReserve = 0.0f)
{
    const Pixels px (g);
    const auto& skin = look();
    const float one = px.line (1.0f);
    const auto r = px (area);
    const float split = px (area.getY() + kTitle);
    g.setColour (pressed ? skin.plateOn : faded (skin.title, dim));
    fill (g, r, 2.6f);
    g.setColour (skin.box);
    fill (g, Rect::leftTopRightBottom (r.getX() + one, split, r.getRight() - one, r.getBottom() - one), 2.0f);

    auto t = Rect::leftTopRightBottom (r.getX(), r.getY(), r.getRight() - rightReserve, split);
    const auto titleInk = pressed ? skin.plateOnInk : faded (skin.titleInk, dim);
    if (menu)
    {
        const float x = px (r.getX() + kArrow);
        tinyArrow (g, { 0.5f * (r.getX() + x), t.getCentreY() }, titleInk);
        g.setColour (skin.box);
        if (! modernSkin()) g.fillRect (Rect::leftTopRightBottom (x, r.getY(), x + one, split));
        t.setLeft (x + one);
    }
    text (g, title, t.getCentre(), 6.0f, titleInk, Face::Small, Align::Centre, 0.0f, t.getWidth() - 2.0f);
    text (g, shown, { r.getCentreX(), 0.5f * (split + r.getBottom() - one) }, 7.0f, dim ? skin.boxDim : skin.boxText, plain(), Align::Centre, 0.0f, r.getWidth() - 5.0f);
}

juce::Path chamfered (Rect r, float c)
{
    juce::Path p;
    p.startNewSubPath (r.getX() + c, r.getY());
    p.lineTo (r.getRight() - c, r.getY());
    p.lineTo (r.getRight(), r.getY() + c);
    p.lineTo (r.getRight(), r.getBottom() - c);
    p.lineTo (r.getRight() - c, r.getBottom());
    p.lineTo (r.getX() + c, r.getBottom());
    p.lineTo (r.getX(), r.getBottom() - c);
    p.lineTo (r.getX(), r.getY() + c);
    p.closeSubPath();
    return p;
}

void outlineButton (Graphics& g, Rect area, const String& line1, const String& line2, bool lit)
{
    const Pixels px (g);
    const auto& skin = look();
    const float one = px.line (1.0f);
    const auto r = px (area);
    if (modernSkin()) modern::key (g, r, 3.4f, lit);
    else
    {
        g.setColour (skin.plateFrame);
        g.fillPath (chamfered (r, 3.0f));
        g.setColour (lit ? skin.plateOn : skin.plateOff);
        g.fillPath (chamfered (r.reduced (one), 3.0f - 0.41f * one));
    }
    const auto colour = lit ? skin.plateOnInk : skin.plateOffInk;
    const auto c = r.getCentre();
    if (line2.isEmpty()) { text (g, line1, c, 7.0f, colour, plain(), Align::Centre, 0.0f, r.getWidth() - 6.0f); return; }
    text (g, line1, c.translated (0, -4.5f), 6.0f, colour, Face::Small, Align::Centre, 0.0f, r.getWidth() - 5.0f);
    text (g, line2, c.translated (0, 4.5f), 6.0f, colour, Face::Small, Align::Centre, 0.0f, r.getWidth() - 5.0f);
}

const Rect kSolo { 6, 336, 40, 21 }, kEnvMode { 48, 336, 55, 21 }, kCurve { 105, 336, 55, 21 }, kLoopMode { 162, 336, 55, 21 },
           kLoopCount { 219, 336, 56, 21 }, kLoopSmooth { 277, 336, 56, 21 }, kLoopRate { 335, 336, 159, 21 },
           kTimeScale { 496, 336, 56, 21 }, kFix { 554, 336, 41, 21 };
const Rect kRateSlider { 356, 337, 118, 9 }, kAsSet { 402.5f, 347.5f, 25, 9 }, kRateValue { 455, 347, 38, 9 };
const Rect kPoints { 6, 294, 589, 37 };
constexpr float kLane = 7.0f, kWire = 312.5f;               // tarjas de sustentacao e loop; linha dos pontos
}

// ==================================================================== VectorPage
VectorPage::VectorPage (Services& s) : ParamControl (s, { 0, 277, 599, 84 }, -1)
{
    for (int p = P::VecMode; p <= P::VecTimeScale; ++p) watch (p);
    for (int i = 0; i < es3::kMaxVectorPoints; ++i) watch (P::point (i, P::PtTime));
}

float VectorPage::xOf (int point) const { return 12.5f + 575.0f * (float) point / (float) (count() - 1); }

int VectorPage::nearest (float x) const
{
    return juce::jlimit (0, count() - 1, juce::roundToInt ((x - 12.5f) / 575.0f * (float) (count() - 1)));
}

int VectorPage::segmentAt (float x) const
{
    return juce::jlimit (1, count() - 1, (int) std::floor ((x - 12.5f) / 575.0f * (float) (count() - 1)) + 1);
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

int VectorPage::tipAt (Point p) const
{
    if (kFix.contains (p)) return tip::FixTiming;
    if (p.y < 333.0f)
    {
        if (p.y >= 292.0f && p.y < 301.0f) return tip::EnvelopeSustain;
        if (p.y > 324.0f) return tip::EnvelopeLoop;
        if (paramAt (p) < 0) return tip::EnvelopePoints;
    }
    return paramAt (p);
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
        if (i > 0) return Rect (44, 13).withCentre ({ 0.5f * (xOf (i - 1) + xOf (i)), kWire });
    }
    return getBounds().toFloat();
}

float VectorPage::travel (int p) const { return p == P::VecLoopRate && ! rateByNumber ? kRateSlider.getWidth() : knobTravel (200.0f); }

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
        if (kFix.contains (p)) { press (tip::FixTiming); fixTiming(); return; }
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
    const ES3Processor::ChangeGroup together (services.processor, "Vector");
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
    const ES3Processor::ChangeGroup together (services.processor, "Vector");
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
    const ES3Processor::ChangeGroup together (services.processor, "Fix Timing");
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
    m.addSectionHeader (say ("Ponto ", "Point ") + String (n + 1));
    m.addItem (1, say ("Selecionar", "Select"), true, index (P::VecSelected) == n + 1);
    m.addItem (2, say ("Ponto de sustentação", "Sustain point"), true, sustain() == n);
    m.addItem (3, say ("Ponto de loop", "Loop point"), true, loop() == n);
    m.addItem (4, say ("Excluir ponto  (Alt + clique)", "Delete point  (Alt + click)"), count() > 3);
    m.addSeparator();
    m.addItem (5, say ("Adicionar ponto aqui  (Shift + clique)", "Add point here  (Shift + click)"), count() < es3::kMaxVectorPoints);
    m.addItem (6, say ("Digitar o tempo até o ponto ", "Type the time to point ") + String (segment + 1) + utf8 ("…"));
    if (auto h = services.hostMenu (P::point (segment, P::PtTime)); h.getNumItems() > 0) m.addSubMenu (say ("Automação do tempo (host)", "Automation of the time (host)"), h);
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

// Quadradinho com quatro hastes e o centro branco
void VectorPage::drawPoint (Graphics& g, Point c, bool selected) const
{
    const Pixels px (g);
    const auto& skin = look();
    const float one = px.line (1.0f), dot = px.line (2.0f), half = px.line (selected ? 4.0f : 3.5f);
    // o centro fica entre pixels ou no meio de um, conforme o tamanho do ponto branco
    const Point m (px (c.x - 0.5f * dot) + 0.5f * dot, px (c.y - 0.5f * dot) + 0.5f * dot);
    g.setColour (skin.box);
    g.fillRect (Rect (2.0f * half + 5.0f, 2.0f * half + 4.0f).withCentre (m));
    g.setColour (selected ? skin.lit : skin.strip);
    const auto square = Rect (2.0f * half, 2.0f * half).withCentre (m);
    g.drawRect (square, one);
    const float tick = px.line (2.0f);
    g.fillRect (Rect (dot, tick).withCentre ({ m.x, square.getY() - 0.5f * tick }));
    g.fillRect (Rect (dot, tick).withCentre ({ m.x, square.getBottom() + 0.5f * tick }));
    g.fillRect (Rect (tick, dot).withCentre ({ square.getX() - 0.5f * tick, m.y }));
    g.fillRect (Rect (tick, dot).withCentre ({ square.getRight() + 0.5f * tick, m.y }));
    g.setColour (darkSkin() ? Colour (0xff0d2530) : juce::Colours::white);
    g.fillRect (Rect (dot, dot).withCentre (m));
}

void VectorPage::draw (Graphics& g)
{
    const Pixels px (g);
    const auto& skin = look();
    const float one = px.line (1.0f);

    // ---- pontos
    const auto box = px (kPoints);
    const float laneTop = px (kPoints.getY() + kLane), laneBottom = px (kPoints.getBottom() - kLane);
    g.setColour (skin.strip);
    g.fillRect (box);
    g.setColour (skin.box);
    g.fillRect (Rect::leftTopRightBottom (box.getX() + one, laneTop, box.getRight() - one, laneBottom));

    const int n = count(), selected = juce::jmin (index (P::VecSelected), n) - 1;
    const double cycle = loopCycle();
    const float wire = px (kWire - 0.5f * one);
    g.setColour (skin.strip);
    g.fillRect (Rect::leftTopRightBottom (box.getX(), wire, box.getRight(), wire + one));
    for (int i = 1; i < n; ++i)
    {
        const float a = xOf (i - 1), b = xOf (i), c = 0.5f * (a + b);
        const float ms = value (P::point (i, P::PtTime));
        const bool percent = cycle > 0.0 && i > loop() && i <= sustain();
        const String number = percent ? String (100.0 * ms / cycle, 1) : (ms < 9.95f ? String (ms, 1) : String (juce::roundToInt (ms)));
        const float room = b - a - 14.0f;
        text (g, number, { c, kWire - 6.0f }, 7.0f, skin.boxText, plain(), Align::Centre, 0.0f, room);
        text (g, percent ? "%" : "ms", { c, kWire + 6.2f }, 7.0f, skin.boxText.withMultipliedAlpha (0.9f), plain(), Align::Centre, 0.0f, room);
    }
    for (int i = 0; i < n; ++i)
    {
        text (g, String (i + 1), { xOf (i) + (i == n - 1 ? -1.0f : 0.0f), 286.0f }, 7.0f, i == selected ? (darkSkin() ? Colour (0xff04161f) : juce::Colours::white) : skin.boxText.withMultipliedAlpha (0.88f),
              i == selected ? bold() : plain());
        drawPoint (g, { xOf (i), kWire }, i == selected);
    }

    // ---- bandeiras S (sustentacao) e L (loop)
    auto flag = [&] (float x, bool down, const char* letter)
    {
        const float left = px (x - 3.5f), right = left + px.line (7.0f), middle = 0.5f * (left + right), slope = 0.5f * (right - left);
        const float flat = down ? box.getY() : box.getBottom(), end = down ? laneTop + px.line (4.0f) : laneBottom - px.line (4.0f), shoulder = down ? end - slope : end + slope;
        juce::Path p;
        p.startNewSubPath (left, flat); p.lineTo (right, flat); p.lineTo (right, shoulder); p.lineTo (middle, end); p.lineTo (left, shoulder);
        p.closeSubPath();
        g.setColour (skin.box);
        g.strokePath (p, juce::PathStrokeType (2.0f * one));
        g.setColour (modernSkin() ? skin.value : darkSkin() ? Colour (0xff17303d) : Colour (0xffc9d9de));
        g.fillPath (p);
        text (g, letter, { middle, 0.5f * (flat + shoulder) + (down ? 0.6f : -0.4f) }, 5.0f, darkSkin() ? Colour (0xffdfe9ec) : Colour (0xff021a24), bold());
    };
    const int mode = index (P::VecLoopMode);
    if (mode != 0 && loop() < sustain())
    {
        const float a = xOf (loop()) + 5.5f, b = xOf (sustain()) - 1.0f, top = px (laneBottom + 2.0f), low = px (box.getBottom() - 2.0f), middle = 0.5f * (top + low);
        g.setColour (skin.titleInk);
        for (float x = px (a + (mode != 1 ? 7.0f : 0.0f)); x < b - (mode != 2 ? 8.0f : 2.0f); x += px.one (std::max (2.0f, std::round (2.0f * px.k)))) g.fillRect (Rect::leftTopRightBottom (x, top, x + one, low));
        auto arrow = [&] (float x, float dir) { juce::Path t; t.addTriangle (x, top - 0.6f, x, low + 0.6f, x + 4.4f * dir, middle); g.fillPath (t); };
        if (mode != 2) { arrow (b - 7.0f, 1.0f); const float end = px (b - 1.2f); g.fillRect (Rect::leftTopRightBottom (end, top, end + one, low)); }
        if (mode != 1) arrow (a + 6.0f, -1.0f);
    }
    flag (xOf (sustain()), true, "S");
    flag (xOf (loop()), false, "L");

    // ---- linha de botoes. Como no original, o que nao age com o loop desligado fica apagado
    const bool looping = mode != 0;
    outlineButton (g, kSolo, "Solo", "Point", on (P::VecSolo));
    titledBox (g, kEnvMode, "ENV Mode", textOf (P::VecEnvMode), true, pressed (P::VecEnvMode));
    titledBox (g, kCurve, "Curve", textOf (P::VecCurve), false, pressed (P::VecCurve));
    titledBox (g, kLoopMode, "Loop Mode", textOf (P::VecLoopMode), true, pressed (P::VecLoopMode));
    titledBox (g, kLoopCount, "Loop Count", textOf (P::VecLoopCount), false, pressed (P::VecLoopCount), ! looping);
    const float smooth = value (P::VecLoopSmooth);
    titledBox (g, kLoopSmooth, "Loop Smooth", cycle > 0.0 && mode != 3 ? String (100.0 * smooth / cycle, 1) + "%" : textOf (P::VecLoopSmooth), false, pressed (P::VecLoopSmooth), ! looping || mode == 3);
    drawLoopRate (g, looping);
    titledBox (g, kTimeScale, "Time Scaling", textOf (P::VecTimeScale), false, pressed (P::VecTimeScale));
    outlineButton (g, kFix, "Fix", "Timing", pressed (tip::FixTiming));
}

void VectorPage::drawLoopRate (Graphics& g, bool enabled) const
{
    const Pixels px (g);
    const auto& skin = look();
    const float one = px.line (1.0f);
    const bool lit = pressed (P::VecLoopRate);
    const auto plate = lit ? skin.plateOn : faded (skin.title, ! enabled), inkColour = lit ? skin.plateOnInk : faded (skin.titleInk, ! enabled);
    g.setColour (plate);
    fill (g, px (kLoopRate), 2.6f);
    text (g, "sync", { 345.5f, 341.5f }, 6.0f, inkColour, Face::Small);
    text (g, "free", { 484.0f, 341.5f }, 6.0f, inkColour, Face::Small);
    text (g, "Loop Rate", { 338.0f, 351.7f }, 6.0f, inkColour, Face::Small, Align::Left);

    const auto slider = px (kRateSlider);
    g.setColour (skin.box);
    g.fillRect (slider);
    g.setColour (skin.rung.withMultipliedAlpha (enabled ? 0.85f : 0.45f));
    const float step = px.one (std::max (2.0f, std::round (2.0f * px.k)));
    for (float x = slider.getX() + one; x < slider.getRight() - 0.5f * one; x += step) g.fillRect (Rect::leftTopRightBottom (x, slider.getY() + one, x + 0.5f * step, slider.getBottom() - one));

    const float rate = value (P::VecLoopRate);
    const bool asSet = std::fabs (rate) <= 0.02f;
    const float centre = px.mid (kRateSlider.getCentreX());
    g.setColour (inkColour);
    g.fillRect (Rect::leftTopRightBottom (centre - 0.5f * one, slider.getBottom(), centre + 0.5f * one, kAsSet.getY() + 1.0f));
    const auto pill = px (kAsSet);
    g.fillRoundedRectangle (pill, 3.0f);
    g.setColour (asSet && enabled ? skin.plateOn : plate);
    g.fillRoundedRectangle (pill.reduced (one), 2.4f);
    text (g, "as set", pill.getCentre(), 5.0f, asSet && enabled ? skin.plateOnInk : inkColour, Face::Small);
    const auto shown = px (kRateValue);
    g.setColour (skin.box);
    g.fillRect (shown);
    text (g, asSet ? String ("--") : textOf (P::VecLoopRate), shown.getCentre(), 7.0f, enabled ? skin.boxText : skin.boxDim, plain(), Align::Centre, 0.0f, shown.getWidth() - 3.0f);

    const float mx = px.mid (kRateSlider.getX() + kRateSlider.getWidth() * 0.5f * (1.0f + rate));
    juce::Path marker;
    marker.addTriangle (mx - 3.4f, slider.getY(), mx + 3.4f, slider.getY(), mx, slider.getY() + 4.6f);
    g.setColour (enabled ? skin.lit : faded (skin.lit, true));
    g.fillPath (marker);
    g.fillRect (Rect::leftTopRightBottom (mx - 0.5f * one, slider.getY() + 2.0f, mx + 0.5f * one, slider.getBottom()));
}

// ==================================================================== RouterPage
namespace
{
constexpr float kColumn = 59.0f, kSliderTop = 285.0f, kSliderBottom = 351.0f, kRowStep = 26.0f, kRowTop = 281.0f, kZero = 0.5f * (kSliderTop + kSliderBottom);
constexpr int kZeroRing = 100000;                           // para pressed(): a bolinha de cada ligacao
float columnX (int slot) { return 6.0f + kColumn * (float) slot; }
Rect routerBox (int slot, int row) { return { columnX (slot), kRowTop + kRowStep * (float) row, 44, 22 }; }        // 0 Target, 1 via, 2 Source
Rect routerToggle (int slot, int row) { return { columnX (slot) + 28.0f, kRowTop + kRowStep * (float) row, 16, kTitle }; }

// A barra de intensidade, como no ES2: "+", a bolinha do zero e "-"; a escada; e, a direita dela, o triangulo do valor.
Rect routerSlider (int slot) { return { columnX (slot) + 44.5f, kRowTop, 14.0f, 74.0f }; }
Point zeroRing (int slot) { return { columnX (slot) + 47.3f, kZero }; }
bool onZeroRing (int slot, Point p) { return std::fabs (p.x - zeroRing (slot).x) < 3.4f && std::fabs (p.y - kZero) < 4.6f; }
float intensityY (float v) { return kZero - 0.5f * (kSliderBottom - kSliderTop) * v; }
}

RouterPage::RouterPage (Services& s) : ParamControl (s, { 0, 277, 599, 84 }, -1)
{
    for (int p = P::Router0; p < P::Point0; ++p) watch (p);
}

float RouterPage::travel (int p) const { return spec (p).kind == es3::ParamKind::Float ? kSliderBottom - kSliderTop : ParamControl::travel (p); }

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
        const float ya = intensityY (value (a)) + 2.0f, yb = intensityY (value (b)) - 2.0f;          // o meio da metade de baixo e o da de cima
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

void RouterPage::showIntensity (int p)
{
    const int slot = (p - P::Router0) / P::kRouterFields;
    auto s = textOf (p);
    const auto target = (es3::Target) index (P::router (slot, P::RTarget));
    if (es3::isPitchTarget (target)) s += "  (" + String (juce::roundToInt (es3::pitchModCents (value (p)))) + " cents)";
    else if (es3::isScaledTarget (target)) s += "  (x " + String (es3::scaledTargetFactor (value (p)), 2) + ")";
    services.showValue (routerSlider (slot), { { String (spec (p).name), s } });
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
        if (onZeroRing (slot, pos))                                               // a bolinha zera a ligacao
        {
            press (kZeroRing + slot);
            const ES3Processor::ChangeGroup together (services.processor, String (spec (P::router (slot, P::RInt)).name));
            for (int f : { P::RInt, P::RViaInt }) setOnce (P::router (slot, f), 0.0f);
            refresh();
            showIntensity (P::router (slot, P::RInt));
            return;
        }
        const float ya = intensityY (value (P::router (slot, P::RInt))), yb = intensityY (value (P::router (slot, P::RViaInt)));
        if (index (P::router (slot, P::RVia)) != 0 && pos.y > std::min (ya, yb) + 5 && pos.y < std::max (ya, yb) - 5)       // entre as duas metades: move as duas
        {
            both = true; slotBoth = slot;
            a0 = value (P::router (slot, P::RInt)); b0 = value (P::router (slot, P::RViaInt));
            begin (P::router (slot, P::RInt)); begin (P::router (slot, P::RViaInt));
            return;
        }
        showIntensity (p);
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
        showIntensity (P::router (slotBoth, P::RViaInt));
        return;
    }
    ParamControl::mouseDrag (e);
    if (dragging >= 0) showIntensity (dragging);
}

void RouterPage::mouseUp (const juce::MouseEvent& e)
{
    if (both) { end (P::router (slotBoth, P::RInt)); end (P::router (slotBoth, P::RViaInt)); both = false; }
    else ParamControl::mouseUp (e);
    services.hideValue();
}

void RouterPage::draw (Graphics& g)
{
    const Pixels px (g);
    const auto& skin = look();
    const float one = px.line (1.0f);
    const Colour lampOn (0xffee9238), lampInk (0xff1d1004);
    for (int i = 0; i < es3::kNumRouters; ++i)
    {
        const bool bypassed = on (P::router (i, P::RBypass)), hasVia = index (P::router (i, P::RVia)) != 0, hasTarget = index (P::router (i, P::RTarget)) != 0;
        const bool active = hasTarget && index (P::router (i, P::RSource)) != 0 && ! bypassed;
        const int fields[] = { P::router (i, P::RTarget), P::router (i, P::RVia), P::router (i, P::RSource) };
        titledBox (g, routerBox (i, 0), "Target", textOf (fields[0]), true, pressed (fields[0]), bypassed, 15.0f);
        titledBox (g, routerBox (i, 1), "via", textOf (fields[1]), true, pressed (fields[1]), bypassed || ! hasTarget, 15.0f);
        titledBox (g, routerBox (i, 2), "Source", textOf (fields[2]), true, pressed (fields[2]), bypassed || ! hasTarget);
        for (auto [row, caption, param_] : { std::tuple { 0, "b/p", P::router (i, P::RBypass) }, { 1, "inv", P::router (i, P::RInv) } })
        {
            const auto r = px (routerToggle (i, row)).withTrimmedTop (one).withTrimmedRight (one).withTrimmedBottom (one);
            const bool lit = on (param_), dim = ! hasTarget;
            g.setColour (lit ? lampOn : faded (skin.title, true));
            g.fillRoundedRectangle (r, 1.6f);
            text (g, caption, r.getCentre(), 5.0f, lit ? lampInk : faded (skin.titleInk, dim), Face::Small, Align::Centre, 0.0f, r.getWidth() - 1.0f);
        }

        const float x = columnX (i), left = px (x + 50.0f), right = px (x + 54.0f), zero = px (kZero - 0.5f * one);
        const float step = px.one (std::max (2.0f, std::round (2.0f * px.k))), thick = std::max (one, px (0.5f * step));
        const float top = px (kRowTop), bottom = px (routerBox (i, 2).getBottom());
        const auto green = active ? skin.lit : faded (skin.lit, true);
        const float ya = px.mid (intensityY (value (P::router (i, P::RInt)))), yb = hasVia ? px.mid (intensityY (value (P::router (i, P::RViaInt)))) : ya;
        g.setColour (skin.rung);
        if (modernSkin())                                   // um trilho liso, aceso do zero ate o valor
        {
            const auto rail = Rect::leftTopRightBottom (px (left + 0.5f), top, px (right - 0.5f), bottom);
            fill (g, rail, 1.5f);
            g.setColour (skin.box);
            fill (g, rail.reduced (one), 1.5f - 0.5f * one);
            g.setColour (green.withMultipliedAlpha (0.75f));
            const float middle = zero + 0.5f * one, high = std::min ({ middle, ya, yb }), low = std::max ({ middle, ya, yb });
            if (low - high > one) g.fillRect (Rect::leftTopRightBottom (rail.getX() + one, px (high), rail.getRight() - one, px (low)));
            g.setColour (skin.titleInk.withMultipliedAlpha (0.7f));
            g.fillRect (Rect::leftTopRightBottom (rail.getX() - one, zero, rail.getRight() + one, zero + one));
        }
        else                                                // a escada, com uma falha no zero
        {
            for (float y = zero + step; y < bottom - 0.5f * one; y += step) g.fillRect (Rect::leftTopRightBottom (left, y, right, std::min (bottom, y + thick)));
            for (float y = zero - step; y > top - 0.5f * step; y -= step)   g.fillRect (Rect::leftTopRightBottom (left, std::max (top, y), right, y + thick));
        }

        // ---- "+", a bolinha do zero e "-"
        const auto ring = Point (px.mid (zeroRing (i).x), px.mid (kZero));
        const auto sign = modernSkin() ? skin.titleInk.withMultipliedAlpha (0.6f) : skin.strip;
        g.setColour (sign);
        g.fillRect (Rect (px (5.0f), one).withCentre ({ ring.x, px (kRowTop + 1.0f) + 0.5f * one }));
        g.fillRect (Rect (one, px (5.0f)).withCentre ({ ring.x, px (kRowTop + 1.0f) + 0.5f * one }));
        g.fillRect (Rect (px (5.0f), one).withCentre ({ ring.x, bottom - 0.5f * one }));
        g.setColour (pressed (kZeroRing + i) ? skin.plateOn : sign);
        g.drawEllipse (Rect (4.6f, 4.6f).withCentre (ring), modernSkin() ? 1.2f : 1.7f);

        // ---- o triangulo do valor. Com um via ele se divide: a metade de baixo fica na intensidade com o via no minimo, a de cima, na com ele no maximo
        const float tip = x + (modernSkin() ? 53.0f : 51.4f), base = px (x + 58.0f), half = modernSkin() ? 3.3f : 3.9f;
        auto triangle = [&] (float up, float down)
        {
            juce::Path t;
            t.startNewSubPath (tip, up > 0.0f ? yb : ya);
            t.lineTo (base, up > 0.0f ? yb - up : ya);
            t.lineTo (base, down > 0.0f ? ya + down : yb);
            t.closeSubPath();
            return t;
        };
        juce::Path handle, range;
        if (hasVia)
        {
            handle = triangle (0.0f, half);
            handle.addPath (triangle (half, 0.0f));
            range.addRectangle (Rect::leftTopRightBottom (px (x + 54.6f), std::min (ya, yb), base, std::max (ya, yb)));        // o caminho entre as duas
        }
        else handle = triangle (half, half);
        g.setColour (skin.bandMid);
        g.strokePath (range, juce::PathStrokeType (2.0f * one));
        g.strokePath (handle, juce::PathStrokeType (2.0f * one));
        g.setColour (green.interpolatedWith (skin.bandMid, 0.45f));
        g.fillPath (range);
        g.setColour (green);
        g.fillPath (handle);
    }
}

// ==================================================================== TargetBox
namespace
{
const Rect kX { 600, 279, 46, 40 }, kY { 600, 320, 46, 40 };
constexpr float kTargetHeight = 20.0f;

// O campo apertado vem por ultimo: as molduras dos dois dividem uma linha
void targetHalf (Graphics& g, Rect r, const String& title, const String& target, const String& amount, bool choosing, bool dragging)
{
    titledBox (g, r.withHeight (kTargetHeight + 1.0f), title, target, true, false);
    titledBox (g, r.withTrimmedTop (kTargetHeight), "Int", amount, false, dragging);
    if (choosing) titledBox (g, r.withHeight (kTargetHeight + 1.0f), title, target, true, true);
}
}

TargetBox::TargetBox (Services& s) : ParamControl (s, { 599, 277, 48, 84 }, -1)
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
    targetHalf (g, kX, "X Target", textOf (P::VecXTarget), padNumber (value (P::VecXInt)), pressed (P::VecXTarget), pressed (P::VecXInt));
    targetHalf (g, kY, "Y Target", textOf (P::VecYTarget), padNumber (value (P::VecYInt)), pressed (P::VecYTarget), pressed (P::VecYInt));
}

// ==================================================================== PageButtons
namespace
{
const Rect kRouterButton { 652, 278, 45, 20 }, kVectorButton { 652, 300, 45, 20 }, kModeBox { 652, 327, 45, 27 };
}

PageButtons::PageButtons (Services& s, std::function<void (bool)> onChange)
    : ParamControl (s, { 650, 275, 49, 84 }, P::VecMode), changed (std::move (onChange)) {}

int PageButtons::tipAt (Point p) const
{
    if (kRouterButton.contains (p)) return tip::RouterPage;
    if (kVectorButton.contains (p)) return tip::VectorPage;
    return kModeBox.contains (p) ? (int) P::VecMode : (int) tip::None;
}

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
    const Pixels px (g);
    const auto& skin = look();
    const float one = px.line (1.0f);
    const bool router = services.processor.uiState().routerPage;
    outlineButton (g, kRouterButton, "Router", {}, router);
    outlineButton (g, kVectorButton, "Vector", {}, ! router);

    const auto r = px (kModeBox);
    const float split = px (kModeBox.getY() + 16.0f), side = px (r.getX() + kArrow), under = px (kModeBox.getY() + kTitle);
    const auto titleInk = pressed (P::VecMode) ? skin.plateOnInk : skin.titleInk;
    g.setColour (pressed (P::VecMode) ? skin.plateOn : skin.title);
    fill (g, r, 2.6f);
    g.setColour (skin.box);
    fill (g, Rect::leftTopRightBottom (r.getX() + one, split, r.getRight() - one, r.getBottom() - one), 2.0f);
    if (! modernSkin())
    {
        g.fillRect (Rect::leftTopRightBottom (side, r.getY(), side + one, under));
        g.fillRect (Rect::leftTopRightBottom (r.getX(), under, side + one, under + one));
    }
    tinyArrow (g, { 0.5f * (r.getX() + side), 0.5f * (r.getY() + under) }, titleInk);
    const float middle = 0.5f * (side + r.getRight());
    text (g, "Vector", { middle, kModeBox.getY() + 4.5f }, 6.0f, titleInk, Face::Small);
    text (g, "Mode", { middle, kModeBox.getY() + 12.0f }, 6.0f, titleInk, Face::Small);
    text (g, textOf (P::VecMode), { r.getCentreX(), 0.5f * (split + r.getBottom() - one) }, 7.0f, skin.boxText, plain(), Align::Centre, 0.0f, r.getWidth() - 4.0f);
}

} // namespace ui
