// Fundo do painel: tudo o que nao muda com os parametros.
#include "Panel.h"
#include "VectorRouter.h"

namespace ui
{

using juce::ColourGradient;
using juce::Path;

namespace
{
const Point kDisc { 399.0f, 165.0f };

void vertical (Graphics& g, float y0, float y1, std::initializer_list<std::pair<float, juce::uint32>> stops)
{
    ColourGradient grad;
    grad.isRadial = false;
    grad.point1 = { 0.0f, y0 };
    grad.point2 = { 0.0f, y1 };
    for (auto [y, c] : stops) grad.addColour ((y - y0) / (y1 - y0), Colour (c));
    g.setGradientFill (grad);
}

void horizontal (Graphics& g, float x0, float x1, std::initializer_list<std::pair<float, juce::uint32>> stops)
{
    ColourGradient grad;
    grad.isRadial = false;
    grad.point1 = { x0, 0.0f };
    grad.point2 = { x1, 0.0f };
    for (auto [x, c] : stops) grad.addColour ((x - x0) / (x1 - x0), Colour (c));
    g.setGradientFill (grad);
}

// Riscos horizontais do metal escovado.
void brushed (Graphics& g, Rect area, float strength, int seed)
{
    juce::Random rng (seed);
    for (float y = area.getY(); y < area.getBottom(); y += 1.0f)
    {
        const float level = rng.nextFloat() * 2.0f - 1.0f;
        g.setColour ((level > 0 ? juce::Colours::white : Colour (0xff16323c)).withAlpha (std::fabs (level) * strength));
        g.fillRect (Rect (area.getX(), y, area.getWidth(), 1.0f));
        for (int k = 0; k < 3; ++k)
        {
            const float l = rng.nextFloat() * 2.0f - 1.0f, x = area.getX() + rng.nextFloat() * area.getWidth(), w = 40.0f + 160.0f * rng.nextFloat();
            g.setColour ((l > 0 ? juce::Colours::white : Colour (0xff16323c)).withAlpha (std::fabs (l) * strength * 0.8f));
            g.fillRect (Rect (x, y + rng.nextFloat() * 0.5f, w, 0.5f));
        }
    }
}

void label (Graphics& g, const char* s, float x, float y, float cap = 5.3f, Align a = Align::Centre, Colour c = col::label)
{
    text (g, utf8 (s), { x, y }, cap, c, Face::Label, a);
}

Path upperPanel()
{
    Path p;
    p.startNewSubPath (0, 40); p.lineTo (700, 40); p.lineTo (700, 268.3f);
    p.quadraticTo (350, 292.6f, 0, 268.8f);
    p.closeSubPath();
    return p;
}
}

void Background::paint (Graphics& g)
{
    g.fillAll (Colour (0xff818e95));

    // ---- faixa escura central
    vertical (g, 262, 361, { { 262, 0xff02100f }, { 278, 0xff010f12 }, { 290, 0xff011b26 }, { 300, 0xff002131 }, { 361, 0xff001c29 } });
    g.fillRect (Rect (0, 262, 700, 99));

    {
        Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (upperPanel());
        paintUpperMetal (g);
    }
    g.setColour (Colour (0xaa0b2730));
    Path edge;
    edge.startNewSubPath (0, 268.8f); edge.quadraticTo (350, 292.6f, 700, 268.3f);
    g.strokePath (edge, juce::PathStrokeType (1.2f));

    paintOscillators (g);
    paintFilters (g);
    paintOutput (g);
    paintLower (g);
}

// ==================================================================== metal da parte de cima
void Background::paintUpperMetal (Graphics& g)
{
    vertical (g, 40, 282, { { 40, 0xffcfd8db }, { 58, 0xffc6d1d4 }, { 90, 0xffb8c6ca }, { 150, 0xffafbec2 }, { 282, 0xffadbdc1 } });
    g.fillRect (Rect (0, 40, 700, 245));
    horizontal (g, 0, 700, { { 0, 0x22ffffff }, { 60, 0x30a2b6bd }, { 200, 0x00ffffff }, { 330, 0x18ffffff }, { 430, 0x22839ea7 }, { 560, 0x8885a0a8 }, { 700, 0x9a86a2aa } });
    g.fillRect (Rect (0, 40, 700, 245));

    // ---- faixa inferior, entre as duas curvas brancas
    {
        Path band;
        band.startNewSubPath (0, 263.5f);
        band.cubicTo (90, 267.0f, 150, 268.5f, 262, 268.2f);
        band.cubicTo (302, 267.5f, 322, 250.0f, 339, 236.5f);
        band.lineTo (477, 221.0f);
        band.cubicTo (517, 245.0f, 560, 259.0f, 620, 264.8f);
        band.cubicTo (650, 266.8f, 680, 267.0f, 700, 266.4f);
        band.lineTo (700, 290); band.lineTo (0, 290);
        band.closeSubPath();
        vertical (g, 222, 282, { { 222, 0xff95adb4 }, { 245, 0xff7f9ca4 }, { 264, 0xff76959e }, { 282, 0xff5f808a } });
        g.fillPath (band);
    }

    // ---- regiao dos osciladores
    {
        Path area;
        area.startNewSubPath (20, 63.4f);
        area.cubicTo (120, 61.0f, 180, 60.4f, 262, 61.0f);
        area.cubicTo (296, 62.5f, 318, 76.0f, 336, 92.0f);
        area.lineTo (339, 236.0f);
        area.cubicTo (322, 250.0f, 302, 267.0f, 262, 267.6f);
        area.cubicTo (150, 267.6f, 90, 266.8f, 20, 264.4f);
        area.closeSubPath();
        horizontal (g, 20, 330, { { 20, 0x0095acb3 }, { 90, 0x4095acb3 }, { 300, 0xb898afb6 }, { 330, 0xc098afb6 } });
        g.fillPath (area);

        Path teal;
        teal.startNewSubPath (60, 62.5f);
        teal.cubicTo (120, 59.0f, 180, 57.6f, 262, 57.6f);
        teal.cubicTo (295, 58.5f, 318, 73.0f, 338, 90.0f);
        teal.lineTo (331, 93.5f);
        teal.cubicTo (315, 78.5f, 296, 65.5f, 262, 63.0f);
        teal.cubicTo (180, 61.2f, 120, 62.4f, 60, 63.2f);
        teal.closeSubPath();
        vertical (g, 57, 92, { { 57, 0xff6c97a4 }, { 62, 0xff4a7683 }, { 92, 0xff55808d } });
        g.fillPath (teal);

        Path white;
        white.startNewSubPath (20, 263.8f);
        white.cubicTo (90, 266.2f, 150, 266.4f, 262, 265.2f);
        white.cubicTo (300, 264.0f, 320, 248.0f, 336, 235.6f);
        white.lineTo (342, 238.0f);
        white.cubicTo (324, 253.0f, 302, 271.2f, 262, 271.4f);
        white.cubicTo (150, 270.8f, 90, 268.2f, 20, 264.4f);
        white.closeSubPath();
        g.setColour (Colour (0xff50727d).withAlpha (0.35f));
        g.fillPath (white, juce::AffineTransform::translation (0.0f, 1.3f));
        g.setColour (Colour (0xfff4f8f9));
        g.fillPath (white);
    }

    // ---- regiao da saida e dos efeitos
    {
        Path area;
        area.startNewSubPath (476, 106.0f);
        area.cubicTo (507, 89.0f, 547, 73.0f, 610, 64.5f);
        area.cubicTo (640, 61.6f, 670, 61.0f, 700, 60.8f);
        area.lineTo (700, 266.0f);
        area.cubicTo (680, 266.6f, 650, 266.4f, 620, 264.6f);
        area.cubicTo (560, 259.0f, 517, 245.0f, 477, 221.0f);
        area.closeSubPath();
        vertical (g, 60, 267, { { 60, 0x4096aeb4 }, { 120, 0x9091a8af }, { 200, 0xb08ba4ab }, { 267, 0xd0829da4 } });
        g.fillPath (area);
        horizontal (g, 470, 700, { { 470, 0x50ffffff }, { 520, 0x20ffffff }, { 600, 0x00ffffff }, { 700, 0x186b8b95 } });
        g.fillPath (area);

        Path teal;
        teal.startNewSubPath (474, 103.0f);
        teal.cubicTo (505, 86.0f, 545, 71.0f, 610, 63.3f);
        teal.cubicTo (640, 60.9f, 670, 60.5f, 694, 60.5f);
        teal.lineTo (694, 60.9f);
        teal.cubicTo (670, 61.3f, 640, 62.4f, 610, 65.4f);
        teal.cubicTo (550, 75.0f, 508, 92.5f, 479, 109.5f);
        teal.closeSubPath();
        horizontal (g, 474, 694, { { 474, 0xff4b7480 }, { 560, 0xff4d7885 }, { 640, 0xb05e8894 }, { 694, 0x20779ba5 } });
        g.fillPath (teal);

        Path white;
        white.startNewSubPath (480, 219.6f);
        white.cubicTo (520, 243.0f, 560, 257.0f, 620, 263.4f);
        white.cubicTo (650, 265.4f, 680, 265.8f, 700, 265.4f);
        white.lineTo (700, 266.9f);
        white.cubicTo (680, 267.6f, 650, 267.6f, 620, 266.0f);
        white.cubicTo (560, 261.0f, 515, 247.4f, 473.5f, 222.5f);
        white.closeSubPath();
        g.setColour (Colour (0xff3a5f6a).withAlpha (0.35f));
        g.fillPath (white, juce::AffineTransform::translation (0.0f, 1.2f));
        horizontal (g, 474, 700, { { 474, 0xfff6f9fa }, { 580, 0xffeef3f4 }, { 700, 0xffb7cacf } });
        g.fillPath (white);
    }

    brushed (g, Rect (0, 41, 700, 242), 0.034f, 11);
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.fillRect (Rect (0, 40, 700, 1));
}

// ==================================================================== osciladores
void Background::paintOscillators (Graphics& g)
{
    // ---- faixas escuras em forma de folha
    auto strip = [&] (float left, float y, float right, bool roundEnd)
    {
        constexpr float h = 17.2f;
        Path p;
        p.startNewSubPath (left, y);
        p.cubicTo (left + 6, y - 9, left + 16, y - 14, left + 32, y - h);
        if (roundEnd)
        {
            p.lineTo (right - h, y - h);
            p.addArc (right - 2 * h, y - h, 2 * h, 2 * h, 0.0f, juce::MathConstants<float>::pi);
        }
        else { p.lineTo (right, y - h); p.lineTo (right, y + h); }
        p.lineTo (left + 32, y + h);
        p.cubicTo (left + 16, y + 14, left + 6, y + 9, left, y);
        p.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillPath (p, juce::AffineTransform::translation (0.4f, 0.9f));
        vertical (g, y - h, y + h, { { y - h, 0xff657c87 }, { y - 4, 0xff70848e }, { y + h, 0xff748891 } });
        g.fillPath (p);
    };
    strip (77.5f, 98.6f, 295.5f, true);
    strip (46.5f, 163.6f, 245.0f, false);
    strip (77.5f, 229.4f, 295.5f, true);

    // ---- fundo do triangulo
    {
        Path leaf;
        leaf.startNewSubPath (228, 164);
        leaf.cubicTo (236, 142, 252, 125.5f, 276, 124.5f);
        leaf.cubicTo (292, 124.0f, 304, 126.0f, 312, 128.0f);
        leaf.lineTo (306, 165); leaf.lineTo (312, 201);
        leaf.cubicTo (302, 203.6f, 290, 205.0f, 278, 204.0f);
        leaf.cubicTo (252, 201.5f, 236, 186, 228, 164);
        leaf.closeSubPath();
        g.setColour (Colour (0xffeef4f5));
        g.fillPath (leaf, juce::AffineTransform::translation (0.0f, 1.7f));
        g.setColour (Colour (0xff4f707b));
        g.fillPath (leaf, juce::AffineTransform::translation (0.0f, -0.9f));
        ColourGradient grad (Colour (0xff010f12), 275, 125, Colour (0xff021f2b), 275, 204, false);
        grad.addColour (0.38, Colour (0xff011d28));
        g.setGradientFill (grad);
        g.fillPath (leaf);
    }

    const Point knobs[] { { 119, 98 }, { 88, 163 }, { 119, 229 } }, dials[] { { 228.5f, 99 }, { 170, 163.5f }, { 228.5f, 229 } };
    for (int o = 0; o < 3; ++o)
    {
        WaveDial::drawBody (g, dials[o]);
        const auto c = knobs[o];
        ringKnobBody (g, { c, 22.0f });
        g.setColour (Colour (0xff3b545e));
        for (int k = -3; k <= 3; ++k) g.drawLine ({ polar (c, 23.0f, 45.0f * (float) k), polar (c, 26.2f, 45.0f * (float) k) }, 0.8f);
        const float cx = c.x, cy = c.y;
        label (g, "0", cx, cy - 29.4f, 4.8f);
        label (g, "-12", cx - 21.8f, cy - 21.2f, 4.8f);  label (g, "+12", cx + 20.5f, cy - 21.2f, 4.8f);
        label (g, "-24", cx - 32.0f, cy + 0.4f, 4.8f);   label (g, "+24", cx + 33.0f, cy + 0.4f, 4.8f);
        label (g, "-36", cx - 23.6f, cy + 21.6f, 4.8f);  label (g, "+36", cx + 22.4f, cy + 21.6f, 4.8f);
        lcd (g, { cx - 22.8f, cy + 25.2f, 45.4f, 9.6f });
    }

    // ---- Tune, Analog, CBD, Glide, Bend
    lcd (g, { 19.4f, 72.4f, 22.8f, 9.8f });
    label (g, "Tune", 30.6f, 88.0f);
    ringKnobBody (g, { { 31, 115 } });
    label (g, "0", 12.6f, 136.4f, 4.8f); label (g, "full", 54.0f, 136.2f, 4.8f);
    label (g, "Analog", 31.2f, 143.6f);
    menuArrow (g, { 5.2f, 158.9f, 9.2f, 9.8f });
    lcd (g, { 15.6f, 158.9f, 29.6f, 9.8f });
    label (g, "CBD", 29.6f, 175.6f);
    ringKnobBody (g, { { 31, 203 } });
    label (g, "short", 9.8f, 226.2f, 4.8f); label (g, "long", 53.2f, 226.2f, 4.8f);
    label (g, "Glide", 31.2f, 230.2f);
    for (const auto& k : { Point (31, 115), Point (31, 203) })
    {
        g.setColour (Colour (0xff3b545e));
        for (float a : { -135.0f, 135.0f }) g.drawLine ({ polar (k, 20.0f, a), polar (k, 24.0f, a) }, 0.8f);
    }
    Path arrows;
    arrows.addTriangle (14.4f, 242.0f, 21.6f, 242.0f, 18.0f, 237.6f);
    arrows.addTriangle (39.6f, 237.6f, 46.8f, 237.6f, 43.2f, 242.0f);
    g.setColour (Colour (0xff45606a));
    g.fillPath (arrows);
    lcd (g, { 7.2f, 243.4f, 22.0f, 9.0f });
    lcd (g, { 32.2f, 243.4f, 22.6f, 9.0f });
    label (g, "Bend range", 30.6f, 258.6f);

    // ---- modos de teclado
    label (g, "poly", 318.4f, 57.6f, 5.3f, Align::Left);
    label (g, "mono", 352.4f, 57.6f, 5.3f, Align::Left);
    label (g, "legato", 386.2f, 57.6f, 5.3f, Align::Left);
    lcd (g, { 411.8f, 53.2f, 15.2f, 9.2f });
    label (g, "voices", 430.2f, 57.6f, 5.3f, Align::Left);
    label (g, "unison", 468.4f, 57.6f, 5.3f, Align::Left);
    menuArrow (g, { 496.6f, 53.0f, 9.4f, 9.8f });
    lcd (g, { 506.6f, 53.0f, 25.4f, 9.8f });
    label (g, "Osc Start", 534.6f, 57.6f, 5.3f, Align::Left);
    label (g, "Flt Reset", 583.4f, 57.6f, 5.3f, Align::Left);
}

// ==================================================================== filtros
void Background::paintFilters (Graphics& g)
{
    const auto c = kDisc;
    g.setGradientFill (ColourGradient (Colour (0xffa9bcc1), c.x - 40, c.y - 80, Colour (0xff97acb2), c.x + 40, c.y + 85, false));
    g.fillEllipse (Rect (196, 196).withCentre (c));
    {
        Graphics::ScopedSaveState state (g);
        Path clip; clip.addEllipse (Rect (190, 190).withCentre (c));
        g.reduceClipRegion (clip);
        brushed (g, Rect (300, 68, 198, 194), 0.032f, 23);
    }

    // aro: claro a esquerda, onde bate a luz; escuro a direita e embaixo
    struct Stop { float angle; Colour colour; };
    const Stop stops[] = { { -180, Colour (0xff53798a).interpolatedWith (Colour (0xff4a7682), 0.7f) }, { -150, Colour (0xff6f929c) }, { -133, Colour (0xffa4b8bd) }, { -118, Colour (0xffdfe8ea) },
                           { -95, Colour (0xfff5f8f9) }, { -55, Colour (0xffeef3f5) }, { -40, Colour (0xffc3d2d6) }, { -27, Colour (0xff9db4ba) }, { 0, Colour (0xff8eabb2) },
                           { 27, Colour (0xff93afb6) }, { 45, Colour (0xffa9bdc2) }, { 58, Colour (0xff87a3ab) }, { 72, Colour (0xff557f8b) }, { 100, Colour (0xff4a7380) },
                           { 140, Colour (0xff466f7c) }, { 180, Colour (0xff4b7683) } };
    for (float a = -180.0f; a < 180.0f; a += 0.5f)
    {
        size_t k = 0;
        while (k + 2 < std::size (stops) && stops[k + 1].angle <= a) ++k;
        const float t = (a - stops[k].angle) / (stops[k + 1].angle - stops[k].angle);
        arc (g, c, 94.0f, a, a + 1.2f, 6.8f, stops[k].colour.interpolatedWith (stops[k + 1].colour, t));
    }
    arc (g, c, 97.9f, 60.0f, 215.0f, 1.0f, Colour (0xffb4c8cd));          // fio de luz externo
    arc (g, c, 90.4f, -150.0f, 150.0f, 0.7f, Colour (0x55405f69));
    arc (g, c, 97.4f, -60.0f, 60.0f, 0.8f, Colour (0x66405f69));

    // trilho do Blend
    arc (g, c, 89.5f, -23.5f, 23.5f, 2.6f, Colour (0xffc4d2d6));
    arc (g, c, 89.8f, -23.5f, 23.5f, 1.7f, Colour (0xff1f3a44));

    // setores escuros que ligam os botoes de cada filtro
    for (float side : { -1.0f, 1.0f })
    {
        auto x = [&] (float dx) { return c.x + side * dx; };
        const float inner = side < 0 ? 28.0f : 21.5f;
        Path p;
        p.startNewSubPath (x (inner), 134.6f);
        p.lineTo (x (56.5f), 127.0f);
        p.lineTo (x (64.0f), 139.5f);
        p.cubicTo (x (52.0f), 152.0f, x (52.0f), 178.0f, x (64.0f), 190.5f);
        p.lineTo (x (56.0f), 202.5f);
        p.lineTo (x (inner), 192.5f);
        p.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.fillPath (p, juce::AffineTransform::translation (0.5f, 0.8f));
        g.setColour (Colour (0xff657e88));
        g.fillPath (p);
    }
    text (g, "1", { 364.0f, 183.6f }, 9.5f, Colour (0xff92a8af), Face::VectorBold, Align::Centre, -38.0f);
    text (g, "2", { 438.5f, 184.0f }, 9.5f, Colour (0xff92a8af), Face::VectorBold, Align::Centre, -38.0f);

    const Point knobs[] { { 361, 109.5f }, { 335, 165 }, { 361, 214 }, { 436.5f, 110 }, { 463.5f, 162 }, { 436, 214 } };
    for (auto k : knobs)
    {
        g.setColour (Colour (0xff8ea5ac));
        g.fillEllipse (Rect (46.4f, 46.4f).withCentre (k.translated (-0.3f, -0.3f)));
        g.setColour (Colour (0xffc2d1d5));
        g.fillEllipse (Rect (45.4f, 45.4f).withCentre (k.translated (0.4f, 0.5f)));
        g.setGradientFill (ColourGradient (Colour (0xffb0c1c6), k.x, k.y - 22, Colour (0xff9fb3b9), k.x, k.y + 22, false));
        g.fillEllipse (Rect (44.6f, 44.6f).withCentre (k));
        const auto lo = polar (k, 18.8f, -146.0f), hi = polar (k, 18.8f, 146.0f);
        g.setColour (Colour (0xff48616b));
        g.drawEllipse (Rect (3.2f, 3.2f).withCentre (lo), 0.8f);
        g.fillEllipse (Rect (3.8f, 3.8f).withCentre (hi));
    }

    auto slanted = [&] (const char* s, float x, float y, float degrees, float cap = 5.4f, Align a = Align::Centre)
    { text (g, s, { x, y }, cap, col::label, Face::Label, a, degrees); };
    slanted ("Blend", 399.2f, 88.6f, -45);
    slanted ("Cut", 331.2f, 116.0f, -42);  slanted ("Res", 320.8f, 137.6f, -42);  slanted ("Drive", 333.2f, 206.6f, -46);
    slanted ("Cut", 466.6f, 118.0f, -46);  slanted ("Res", 477.2f, 134.8f, -46);  slanted ("FM", 466.8f, 208.8f, -46);
    const char* modes[] = { "Lo", "Hi", "Peak", "BR", "BP" };
    const float modeY[] = { 137.0f, 149.4f, 162.6f, 175.4f, 187.6f };
    for (int i = 0; i < 5; ++i) slanted (modes[i], 382.4f, modeY[i], -45, 5.4f, Align::Left);
    const char* slopes[] = { "12dB", "18dB", "24dB", "fat" };
    const float slopeY[] = { 145.6f, 159.6f, 173.4f, 186.6f };
    for (int i = 0; i < 4; ++i) slanted (slopes[i], 414.0f, slopeY[i], -45, 5.0f, Align::Right);

    // ---- marca
    text (g, "es3", { 480.5f, 80.0f }, 13.6f, Colour (0xff4b626c), Face::VectorBold);

    // ---- RND
    label (g, "RND", 327.6f, 266.7f, 5.4f, Align::Left);
    label (g, "1", 352.6f, 266.7f, 5.0f);
    g.setColour (juce::Colours::white.withAlpha (0.75f));
    g.fillRoundedRectangle (Rect (357, 261.8f, 67.4f, 10.4f), 5.0f);
    g.setColour (Colour (0xff4c6f7a));
    g.fillRoundedRectangle (Rect (356.6f, 261.0f, 67.0f, 10.0f), 5.0f);
    vertical (g, 261, 271, { { 261, 0xff87a2aa }, { 271, 0xffb4c6cb } });
    g.fillRoundedRectangle (Rect (357.4f, 261.8f, 65.8f, 9.4f), 4.6f);
    g.setColour (Colour (0xff17323b));
    g.fillRect (Rect (362, 265.7f, 56, 1.7f));
    text (g, utf8 ("∞"), { 429.4f, 266.6f }, 4.6f, col::label, Face::Vector);
    label (g, "RND Int", 433.4f, 266.7f, 5.4f, Align::Left);
    menuArrow (g, { 465.0f, 261.6f, 9.0f, 9.8f });
    lcd (g, { 475.0f, 261.6f, 54.0f, 9.8f });
}

// ==================================================================== volume e efeitos
void Background::paintOutput (Graphics& g)
{
    {
        Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (juce::Rectangle<int> (500, 60, 200, 206));
        Path ring = superEllipse ({ 681, 164.5f }, 132, 81.5f, 2.6f);
        ring.addPath (superEllipse ({ 683, 164.0f }, 99, 67.5f, 3.4f));
        ring.setUsingNonZeroWinding (false);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.fillPath (ring, juce::AffineTransform::translation (0.6f, 1.0f));
        vertical (g, 83, 246, { { 83, 0xff5d757f }, { 164, 0xff5b737d }, { 246, 0xff5f7984 } });
        g.fillPath (ring);

        const auto pad = superEllipse ({ 690, 163.6f }, 79.5f, 46.8f, 2.9f);
        g.setColour (Colour (0xffeef4f5));
        g.fillPath (pad, juce::AffineTransform::translation (0.3f, 1.7f));
        g.setColour (Colour (0xff46646e));
        g.fillPath (pad, juce::AffineTransform::translation (-0.5f, -0.9f));
        ColourGradient grad (Colour (0xff010e10), 660, 118, Colour (0xff011e29), 660, 210, false);
        grad.addColour (0.33, Colour (0xff011c26));
        g.setGradientFill (grad);
        g.fillPath (pad);
    }
    text (g, "y", { 623.8f, 165.0f }, 5.8f, col::lcdText, Face::Lcd);
    text (g, "x", { 661.2f, 201.8f }, 5.0f, col::lcdText, Face::Lcd);

    const Point knobs[] { { 526.5f, 121.4f }, { 526.5f, 201.3f }, { 590, 92.8f }, { 663, 86.4f }, { 590, 224.5f }, { 663, 234 } };
    for (auto k : knobs)
    {
        ringKnobBody (g, { k });
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        for (float a : { -135.0f, 135.0f }) g.drawLine ({ polar (k, 20.4f, a), polar (k, 24.2f, a) }, 0.9f);
    }
    g.drawLine (547.0f, 121.4f, 550.0f, 121.4f, 0.9f);
    label (g, utf8 ("-∞ dB").toRawUTF8(), 503.5f, 143.8f, 4.8f);
    label (g, "-0dB", 551.2f, 122.2f, 4.8f, Align::Left);
    label (g, "+6dB", 550.0f, 143.8f, 4.8f);
    label (g, "Volume", 526.8f, 148.6f);
    label (g, "0", 508.0f, 221.6f, 4.8f); label (g, "full", 550.2f, 221.6f, 4.8f);
    label (g, "Sine Level", 527.6f, 227.2f);

    label (g, "0", 571.4f, 114.2f, 4.8f); label (g, "full", 613.0f, 114.0f, 4.8f);
    label (g, "Distortion", 591.4f, 119.2f);
    label (g, "dark", 644.2f, 107.6f, 4.8f); label (g, "bright", 685.2f, 107.4f, 4.8f);
    label (g, "Tone", 664.0f, 111.4f);
    label (g, "0", 571.2f, 245.4f, 4.8f); label (g, "full", 613.0f, 245.4f, 4.8f);
    label (g, "Intensity", 591.4f, 251.2f);
    label (g, "low", 641.6f, 255.4f, 4.8f); label (g, "high", 687.6f, 255.4f, 4.8f);
    label (g, "Speed", 664.6f, 260.6f);

    label (g, "Soft", 583.0f, 131.2f, 5.3f, Align::Left);
    label (g, "Hard", 578.2f, 145.6f, 5.3f, Align::Left);
    label (g, "Chorus", 575.0f, 168.2f, 5.3f, Align::Left);
    label (g, "Flanger", 578.2f, 182.8f, 5.3f, Align::Left);
    label (g, "Phaser", 583.0f, 197.6f, 5.3f, Align::Left);
}

// ==================================================================== LFOs, envelopes e controladores MIDI
namespace
{
void slot (Graphics& g, float x)
{
    const Rect r (x - 4.0f, 384.5f, 8.0f, 71.5f);
    horizontal (g, x - 4.0f, x + 4.0f, { { x - 4.0f, 0xff688a95 }, { x - 1.4f, 0xff92afb4 }, { x - 1.2f, 0xff17323a }, { x + 0.5f, 0xff2f4a50 }, { x + 0.8f, 0xffdfeaed }, { x + 2.6f, 0xffd3e0e3 }, { x + 4.0f, 0x00c2d0d5 } });
    g.fillRect (r);
}

// contorno em forma de estadio que abraca um grupo de trilhos
void cradle (Graphics& g, float x0, float x1)
{
    constexpr float top = 385.0f, bottom = 455.6f, curve = 34.0f;
    auto shape = [&] (float y, float dir)
    {
        Path p;
        p.startNewSubPath (x0, y + dir * 24.0f);
        p.cubicTo (x0 + 6, y + dir * 9.0f, x0 + 20, y, x0 + curve, y);
        p.lineTo (x1 - curve, y);
        p.cubicTo (x1 - 20, y, x1 - 6, y + dir * 9.0f, x1, y + dir * 24.0f);
        return p;
    };
    ColourGradient up (Colour (0xff5b8995), 0, top, Colour (0x005b8995), 0, top + 25.0f, false);
    g.setGradientFill (up);
    g.strokePath (shape (top, 1.0f), juce::PathStrokeType (2.2f));
    ColourGradient down (Colour (0xfff5f9fa), 0, bottom, Colour (0x00f5f9fa), 0, bottom - 25.0f, false);
    g.setGradientFill (down);
    g.strokePath (shape (bottom, -1.0f), juce::PathStrokeType (2.4f));
}

void sliderLabels (Graphics& g, float x, const char* name, const char* high, const char* low)
{
    if (name[0] != 0) label (g, name, x, 369.0f, 5.4f, Align::Centre, Colour (0xff3a525c));
    label (g, high, x, 378.6f, 4.7f);
    label (g, low, x, 461.4f, 4.7f);
}

void bigNumber (Graphics& g, const char* small, const char* number, const char* below, float x)
{
    const Colour c (0xff5f7a84);
    label (g, small, x, 407.6f, 6.0f, Align::Centre, c);
    text (g, number, { x, 421.0f }, 12.4f, c, Face::VectorBold);
    if (below[0] != 0) label (g, below, x, 434.6f, 5.2f, Align::Centre, c);
}
}

void Background::paintLower (Graphics& g)
{
    vertical (g, 361, 483, { { 361, 0xffd3dee2 }, { 370, 0xffc6d1d5 }, { 400, 0xffb4c2c8 }, { 425, 0xff99adb4 }, { 450, 0xff829ea5 }, { 483, 0xff6a8893 } });
    g.fillRect (Rect (0, 361, 700, 122));
    vertical (g, 483, 514, { { 483, 0xff86a3a9 }, { 495, 0xff7a9aa2 }, { 514, 0xff6b8994 } });
    g.fillRect (Rect (0, 483, 700, 31));
    brushed (g, Rect (0, 362, 700, 152), 0.05f, 37);
    g.setColour (Colour (0xff0b2029)); g.fillRect (Rect (0, 360.4f, 700, 1.0f));
    g.setColour (juce::Colours::white.withAlpha (0.7f)); g.fillRect (Rect (0, 361.4f, 700, 0.8f));
    g.setColour (Colour (0xff3d636d)); g.fillRect (Rect (0, 481.6f, 700, 1.1f));
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRect (Rect (0, 482.7f, 700, 0.8f));

    // ---- LFOs
    cradle (g, 14, 106);
    cradle (g, 167, 240);
    for (float x : { 46.0f, 70.0f, 200.0f }) slot (g, x);
    sliderLabels (g, 46, "EG", "delay", "decay");
    sliderLabels (g, 70, "Rate", "high", "low");
    sliderLabels (g, 200, "Rate", "free", "sync");
    label (g, "Wave", 135.0f, 369.0f, 5.4f, Align::Centre, Colour (0xff3a525c));
    bigNumber (g, "LFO", "1", "poly", 21.0f);
    bigNumber (g, "LFO", "2", "mono", 218.0f);
    label (g, "0", 34.6f, 420.4f, 4.7f);
    label (g, "dc", 188.4f, 420.4f, 4.7f);
    g.setColour (Colour (0xff4d6872));
    g.fillRect (Rect (37.4f, 419.9f, 3.0f, 0.8f)); g.fillRect (Rect (193.0f, 419.9f, 2.6f, 0.8f));
    lcd (g, { 11.6f, 465.4f, 40.8f, 9.6f });
    lcd (g, { 63.4f, 465.4f, 40.8f, 9.6f });
    lcd (g, { 179.4f, 465.4f, 40.8f, 9.6f });
    const Icon waves[] = { Icon::Triangle, Icon::SawDown, Icon::SawUp, Icon::SquareUni, Icon::SquareBi, Icon::RandomStep, Icon::RandomSmooth };
    for (int i = 0; i < 7; ++i)
    {
        const float y = 379.0f + 13.75f * (float) i;
        icon (g, waves[i], { 135.2f, y }, i < 3 ? 10.5f : 12.0f, i < 3 ? 5.4f : 6.6f, Colour (0xff2e4954), 1.1f);
        if (i == 3 || i == 4)
        {
            g.setColour (Colour (0x992e4954));
            const float base = i == 3 ? y + 3.3f : y;
            for (float dx : { -8.9f, 8.0f }) g.fillRect (Rect (135.2f + dx, base - 0.4f, 1.0f, 0.8f));
        }
    }

    // ---- envelopes
    cradle (g, 248, 696);
    const float env2[] = { 363, 388, 412, 436.4f, 460.8f, 485 }, env3[] = { 532, 556.4f, 580.6f, 605, 629.2f, 654 };
    for (float x : { 292.0f, 316.6f }) slot (g, x);
    for (float x : env2) slot (g, x);
    for (float x : env3) slot (g, x);
    sliderLabels (g, 292, "A", "long", "short");
    sliderLabels (g, 316.6f, "", "long", "short");
    for (const auto* e : { env2, env3 })
    {
        sliderLabels (g, e[0], "A", "long", "short");
        sliderLabels (g, e[1], "D", "long", "short");
        sliderLabels (g, e[2], "S", "full", "0");
        sliderLabels (g, e[3], "", "rise", "fall");
        label (g, "Time", e[3], 369.0f, 5.2f, Align::Centre, Colour (0xff3a525c));
        g.setColour (Colour (0xff4d6872));
        g.fillRect (Rect (e[2] + 7.2f, 368.6f, 5.4f, 0.8f));
        sliderLabels (g, e[4], "R", "long", "short");
        sliderLabels (g, e[5], "Vel", "full", "0");
        text (g, utf8 ("∞"), { e[3] - 12.2f, 420.4f }, 4.4f, col::label, Face::Vector);
        g.setColour (Colour (0xff4d6872));
        g.fillRect (Rect (e[3] - 7.4f, 419.9f, 2.6f, 0.8f));
    }
    bigNumber (g, "ENV", "1", "", 274.0f);
    bigNumber (g, "ENV", "2", "", 343.8f);
    bigNumber (g, "ENV", "3", "vel", 513.0f);
    for (float x : { 292.0f, 363.0f, 532.0f })
    {
        label (g, "Time", x - 5.0f, 396.8f, 4.7f, Align::Right);
        label (g, "via Vel", x - 5.0f, 444.4f, 4.7f, Align::Right);
    }
    menuArrow (g, { 250.6f, 430.0f, 9.2f, 9.6f });
    lcd (g, { 260.6f, 430.0f, 26.0f, 9.6f });

    // ---- controladores MIDI
    text (g, "MIDI Controller Assignments", { 91.6f, 504.2f }, 7.0f, Colour (0xff10262f), Face::Label);
    const float left[] = { 152.6f, 229.0f, 305.6f, 381.8f, 458.2f, 534.4f };
    for (int i = 0; i < 6; ++i)
    {
        label (g, (std::string ("Ctrl ") + (char) ('A' + i)).c_str(), left[i] + 33.0f, 493.6f, 5.6f, Align::Centre, Colour (0xff10262f));
        menuArrow (g, { left[i], 499.6f, 9.2f, 9.8f });
        lcd (g, { left[i] + 10.0f, 499.6f, 54.6f, 9.8f });
    }
}

} // namespace ui
