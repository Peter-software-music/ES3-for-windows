#include "Background.h"

#include "Layout.h"
#include "Modern.h"

namespace ui
{

using juce::ColourGradient;
using juce::Path;

// ==================================================================== imagem no tamanho exato da tela
void StillLayer::paint (Graphics& g)
{
    const Pixels px (g);
    const auto origin = getPosition().toFloat();
    g.addTransform (juce::AffineTransform::translation (-origin.x, -origin.y));       // daqui em diante, coordenadas do painel
    const auto moved = juce::AffineTransform::translation (0.0f, px ((float) shift));  // sempre um numero inteiro de pixels
    if (! still) { g.addTransform (moved); render (g); return; }

    const bool sameLook = image.isValid() && imageSkin == skinInUse();
    if (! sameLook || std::fabs (px.k - imageScale) > 0.0001f)
    {
        if (sameLook && ! settled && isShowing())              // a janela esta mudando de tamanho: capricha quando ela parar
        {
            startTimer (110);
            g.drawImageTransformed (image, juce::AffineTransform::translation ((float) corner.x, (float) corner.y).scaled (1.0f / imageScale));
            return;
        }
        settled = false;
        // A imagem comeca e termina em pixels inteiros da tela. E sempre desenhada pelo programa de desenho do proprio JUCE,
        // igual em todos os sistemas.
        corner = { (int) std::floor (origin.x * px.k + 0.01f), (int) std::floor (origin.y * px.k + 0.01f) };
        juce::Image fresh (isOpaque() ? juce::Image::RGB : juce::Image::ARGB,
                           juce::jmax (1, (int) std::ceil ((origin.x + (float) getWidth()) * px.k - 0.01f) - corner.x),
                           juce::jmax (1, (int) std::ceil ((origin.y + (float) getHeight()) * px.k - 0.01f) - corner.y), true, juce::SoftwareImageType());
        {
            Graphics ig (fresh);
            ig.addTransform (juce::AffineTransform::scale (px.k).translated ((float) -corner.x, (float) -corner.y));
            ig.addTransform (moved);
            render (ig);
        }
        image = juce::NativeImageType().convert (fresh);
        imageScale = px.k;
        imageSkin = skinInUse();
    }
    g.drawImageTransformed (image, juce::AffineTransform::translation ((float) corner.x, (float) corner.y).scaled (1.0f / px.k));
}

// ==================================================================== ajudas
namespace
{
struct Tone { float at; Colour colour; };

void vertical (Graphics& g, std::initializer_list<Tone> stops)
{
    const float y0 = stops.begin()->at, y1 = (stops.end() - 1)->at;
    ColourGradient grad;
    grad.isRadial = false;
    grad.point1 = { 0.0f, y0 };
    grad.point2 = { 0.0f, y1 };
    for (const auto& s : stops) grad.addColour ((s.at - y0) / (y1 - y0), s.colour);
    g.setGradientFill (grad);
}

void horizontal (Graphics& g, std::initializer_list<Tone> stops)
{
    const float x0 = stops.begin()->at, x1 = (stops.end() - 1)->at;
    ColourGradient grad;
    grad.isRadial = false;
    grad.point1 = { x0, 0.0f };
    grad.point2 = { x1, 0.0f };
    for (const auto& s : stops) grad.addColour ((s.at - x0) / (x1 - x0), s.colour);
    g.setGradientFill (grad);
}

Colour m (juce::uint32 c) { return metal (c); }

// luz ou sombra por cima da chapa; na skin escura, bem mais discreta
Colour glow (float alpha) { return darkSkin() ? Colour (0xff6f97aa).withAlpha (alpha * 0.35f) : juce::Colours::white.withAlpha (alpha); }

void label (Graphics& g, const char* s, float x, float y, Align a = Align::Centre, float room = 0.0f)
{ text (g, utf8 (s), { x, y }, 7.0f, col::label(), Face::Label, a, 0.0f, room); }

void small (Graphics& g, const char* s, float x, float y, Align a = Align::Centre, float room = 0.0f)
{ text (g, utf8 (s), { x, y }, 6.0f, col::label(), Face::Small, a, 0.0f, room); }
}

void brushed (Graphics& g, Rect area, float strength, int seed)
{
    const Pixels px (g);
    const int w = juce::roundToInt (area.getWidth() * px.k), h = juce::roundToInt (area.getHeight() * px.k);
    if (w < 1 || h < 1) return;
    juce::Image im (juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
    {
        juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly);
        juce::Random rng (seed);
        for (int y = 0; y < h; ++y)
        {
            const float row = rng.nextFloat() * 2.0f - 1.0f;
            float from = rng.nextFloat() * 2.0f - 1.0f, to = from;
            int left = 0, length = 1;
            for (int x = 0; x < w; ++x)
            {
                if (--left <= 0) { from = to; to = rng.nextFloat() * 2.0f - 1.0f; length = left = 1 + (int) ((30.0f + 190.0f * rng.nextFloat()) * px.k); }
                const float t = 1.0f - (float) left / (float) length, v = 0.55f * row + 0.55f * (from + t * (to - from));
                const auto alpha = (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (std::fabs (v) * strength * 255.0f));
                const auto c = v > 0 ? (juce::uint8) 255 : (juce::uint8) 0;
                juce::PixelARGB p (alpha, c, (juce::uint8) (c > 0 ? 255 : 22), (juce::uint8) (c > 0 ? 255 : 30));
                p.premultiply();
                *reinterpret_cast<juce::PixelARGB*> (d.getPixelPointer (x, y)) = p;
            }
        }
    }
    g.setOpacity (darkSkin() ? 0.45f : 1.0f);
    g.drawImageTransformed (im, juce::AffineTransform::translation (std::round (area.getX() * px.k), std::round (area.getY() * px.k)).scaled (1.0f / px.k));
    g.setOpacity (1.0f);
}

void pageMetal (Graphics& g, Rect area, int seed)
{
    if (modernSkin()) { modern::page (g, area); return; }
    g.setGradientFill (juce::ColourGradient (metal (0xffc3cfd3), 0, area.getY(), metal (0xff8ea5ad), 0, area.getBottom(), false));
    g.fillRect (area);
    brushed (g, area, darkSkin() ? 0.03f : 0.05f, seed);
}

void Background::render (Graphics& g)
{
    if (modernSkin()) { modern::panel (g); return; }
    const Pixels px (g);
    const auto& p = look();
    g.fillAll (m (0xff818e95));

    // ---- faixa central
    vertical (g, { { 262, p.bandTop }, { 278, p.bandTop }, { 290, p.bandMid }, { 300, p.bandMid }, { 361, p.bandLow } });
    g.fillRect (px (Rect (0, 262, 700, 100)));

    {
        Graphics::ScopedSaveState state (g);
        Path upper;
        upper.startNewSubPath (0, 40); upper.lineTo (700, 40); upper.lineTo (700, 268.3f);
        upper.quadraticTo (350, 292.6f, 0, 268.8f);
        upper.closeSubPath();
        g.reduceClipRegion (upper);
        upperMetal (g);
    }
    Path edge;
    edge.startNewSubPath (0, 268.8f); edge.quadraticTo (350, 292.6f, 700, 268.3f);
    g.setColour (Colour (0xff04141b).withAlpha (darkSkin() ? 0.85f : 0.65f));
    g.strokePath (edge, juce::PathStrokeType (px.line (1.0f)));

    oscillators (g);
    filters (g);
    output (g);
    lower (g);
}

// ==================================================================== metal da parte de cima
void Background::upperMetal (Graphics& g)
{
    vertical (g, { { 40, m (0xffd2dbde) }, { 58, m (0xffc9d4d7) }, { 90, m (0xffbccace) }, { 150, m (0xffb2c1c6) }, { 282, m (0xffaebec3) } });
    g.fillRect (Rect (0, 40, 700, 245));
    if (! darkSkin())
    {
        horizontal (g, { { 0, Colour (0x22ffffff) }, { 60, Colour (0x30a2b6bd) }, { 200, Colour (0x00ffffff) }, { 330, Colour (0x18ffffff) }, { 430, Colour (0x22839ea7) }, { 560, Colour (0x8885a0a8) }, { 700, Colour (0x9a86a2aa) } });
        g.fillRect (Rect (0, 40, 700, 245));
    }

    // ---- faixa inferior, entre as duas curvas claras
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
        vertical (g, { { 222, m (0xff95adb4) }, { 245, m (0xff7f9ca4) }, { 264, m (0xff76959e) }, { 282, m (0xff5f808a) } });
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
        horizontal (g, { { 20, m (0x0095acb3) }, { 90, m (0x4095acb3) }, { 300, m (0xa89ab1b8) }, { 330, m (0xb89ab1b8) } });
        g.fillPath (area);

        Path teal;
        teal.startNewSubPath (60, 62.5f);
        teal.cubicTo (120, 59.0f, 180, 57.6f, 262, 57.6f);
        teal.cubicTo (295, 58.5f, 318, 73.0f, 338, 90.0f);
        teal.lineTo (331, 93.5f);
        teal.cubicTo (315, 78.5f, 296, 65.5f, 262, 63.0f);
        teal.cubicTo (180, 61.2f, 120, 62.4f, 60, 63.2f);
        teal.closeSubPath();
        vertical (g, { { 57, m (0xff6c97a4) }, { 62, m (0xff4a7683) }, { 92, m (0xff55808d) } });
        g.fillPath (teal);

        Path white;
        white.startNewSubPath (20, 263.8f);
        white.cubicTo (90, 266.2f, 150, 266.4f, 262, 265.2f);
        white.cubicTo (300, 264.0f, 320, 248.0f, 336, 235.6f);
        white.lineTo (342, 238.0f);
        white.cubicTo (324, 253.0f, 302, 271.2f, 262, 271.4f);
        white.cubicTo (150, 270.8f, 90, 268.2f, 20, 264.4f);
        white.closeSubPath();
        g.setColour (m (0xff50727d).withAlpha (0.35f));
        g.fillPath (white, juce::AffineTransform::translation (0.0f, 1.3f));
        g.setColour (m (0xfff4f8f9));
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
        vertical (g, { { 60, m (0x4096aeb4) }, { 120, m (0x9091a8af) }, { 200, m (0xb08ba4ab) }, { 267, m (0xd0829da4) } });
        g.fillPath (area);
        horizontal (g, { { 470, glow (0.31f) }, { 520, glow (0.125f) }, { 600, glow (0.0f) }, { 700, m (0x186b8b95) } });
        g.fillPath (area);

        Path teal;
        teal.startNewSubPath (474, 103.0f);
        teal.cubicTo (505, 86.0f, 545, 71.0f, 610, 63.3f);
        teal.cubicTo (640, 60.9f, 670, 60.5f, 694, 60.5f);
        teal.lineTo (694, 60.9f);
        teal.cubicTo (670, 61.3f, 640, 62.4f, 610, 65.4f);
        teal.cubicTo (550, 75.0f, 508, 92.5f, 479, 109.5f);
        teal.closeSubPath();
        horizontal (g, { { 474, m (0xff4b7480) }, { 560, m (0xff4d7885) }, { 640, m (0xb05e8894) }, { 694, m (0x20779ba5) } });
        g.fillPath (teal);

        Path white;
        white.startNewSubPath (480, 219.6f);
        white.cubicTo (520, 243.0f, 560, 257.0f, 620, 263.4f);
        white.cubicTo (650, 265.4f, 680, 265.8f, 700, 265.4f);
        white.lineTo (700, 266.9f);
        white.cubicTo (680, 267.6f, 650, 267.6f, 620, 266.0f);
        white.cubicTo (560, 261.0f, 515, 247.4f, 473.5f, 222.5f);
        white.closeSubPath();
        g.setColour (m (0xff3a5f6a).withAlpha (0.35f));
        g.fillPath (white, juce::AffineTransform::translation (0.0f, 1.2f));
        horizontal (g, { { 474, m (0xfff6f9fa) }, { 580, m (0xffeef3f4) }, { 700, m (0xffb7cacf) } });
        g.fillPath (white);
    }

    brushed (g, Rect (0, 40, 700, 245), 0.050f, 11);
    const Pixels px (g);
    g.setColour (glow (0.6f));
    g.fillRect (px (Rect (0, 40, 700, 1)));
}

// ==================================================================== osciladores
void Background::oscillators (Graphics& g)
{
    const Pixels px (g);
    const auto& p = look();

    // ---- faixas escuras atras de cada oscilador
    auto strip = [&] (float left, float y, float right, bool roundEnd)
    {
        const float h = 17.0f, top = px (y - h), bottom = px (y + h), mid = 0.5f * (top + bottom), r = 0.5f * (bottom - top);
        Path s;
        s.startNewSubPath (left, mid);
        s.cubicTo (left, mid - 0.62f * r, left + 15, top, left + 40, top);
        if (roundEnd) { s.lineTo (right - r, top); s.addArc (right - 2 * r, top, 2 * r, 2 * r, 0.0f, juce::MathConstants<float>::pi); }
        else          { s.lineTo (right, top); s.lineTo (right, bottom); }
        s.lineTo (left + 40, bottom);
        s.cubicTo (left + 15, bottom, left, mid + 0.62f * r, left, mid);
        s.closeSubPath();
        g.setColour (glow (0.28f));
        g.fillPath (s, juce::AffineTransform::translation (0.0f, px.line (1.0f)));
        vertical (g, { { top, m (0xff657c87) }, { mid - 4, m (0xff70848e) }, { bottom, m (0xff788c95) } });
        g.fillPath (s);
    };
    strip (77.5f, 98.5f, 295.5f, true);
    strip (46.5f, 163.5f, 245.0f, false);
    strip (77.5f, 229.5f, 295.5f, true);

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
        g.setColour (p.glassRim);
        g.fillPath (leaf, juce::AffineTransform::translation (0.0f, 1.7f));
        g.setColour (p.glassEdge);
        g.fillPath (leaf, juce::AffineTransform::translation (0.0f, -0.9f));
        ColourGradient grad (p.glassTop, 275, 125, p.glassLow.interpolatedWith (p.glassMid, 0.6f), 275, 204, false);
        grad.addColour (0.34, p.glassMid);
        g.setGradientFill (grad);
        g.fillPath (leaf);
    }

    for (int o = 0; o < 3; ++o)
    {
        // ---- mostrador
        {
            const auto c = px (place::dial[o]);
            const float r = place::dialRadius, one = px.line (1.0f);
            auto disc = [&] (Point at, float radius) { g.fillEllipse (Rect (2 * radius, 2 * radius).withCentre (at)); };
            g.setColour (p.glassRim);  disc (c.translated (0.45f * one, 0.60f * one), r + one);
            g.setColour (p.glassEdge); disc (c.translated (-0.45f * one, -0.55f * one), r + 0.85f * one);
            ColourGradient back (p.glassTop, c.x, c.y - r, p.glassLow, c.x, c.y + r, false);
            back.addColour (0.30, p.glassMid);
            back.addColour (0.62, p.glassMid);
            g.setGradientFill (back);
            disc (c, r);
        }
        // ---- afinacao
        const auto c = place::pitch[o];
        for (int k = -3; k <= 3; ++k) ringTick (g, c, 45.0f * (float) k, 24.0f, 27.2f);
        ringKnobBody (g, { c, 22.0f });
        const float cx = c.x, cy = c.y;
        small (g, "0", cx + 0.5f, cy - 31.5f);
        small (g, "-12", cx - 24.5f, cy - 21.5f);   small (g, "+12", cx + 24.5f, cy - 21.5f);
        small (g, "-24", cx - 35.0f, cy + 0.5f);    small (g, "+24", cx + 36.0f, cy + 0.5f);
        small (g, "-36", cx - 26.5f, cy + 21.5f);   small (g, "+36", cx + 27.0f, cy + 21.5f);
        lcd (g, place::pitchLcd (c));
    }

    // ---- Tune, Analog, CBD, Glide, Bend
    lcd (g, place::tune);
    label (g, "Tune", 31, 88.5f);
    for (auto k : { place::analog, place::glide })
    {
        for (float a : { -135.0f, 135.0f }) ringTick (g, k, a, 21.5f, 25.0f);
        ringKnobBody (g, { k });
    }
    small (g, "0", 11.5f, 137.5f);     small (g, "full", 53.5f, 137.5f);
    label (g, "Analog", 31, 144.5f);
    menuArrow (g, place::cbdArrow);
    lcd (g, place::cbd);
    label (g, "CBD", 29, 176.0f);
    small (g, "short", 11.5f, 226.0f); small (g, "long", 53.0f, 226.0f);
    label (g, "Glide", 31, 231.5f);
    Path arrows;
    arrows.addTriangle (14.4f, 241.0f, 21.6f, 241.0f, 18.0f, 237.0f);
    arrows.addTriangle (39.6f, 237.0f, 46.8f, 237.0f, 43.2f, 241.0f);
    g.setColour (ink (0xff45606a));
    g.fillPath (arrows);
    lcd (g, place::bendUp);
    lcd (g, place::bendDown);
    label (g, "Bend range", 31, 259.0f);

    // ---- modos de teclado
    const float row = place::topRow;
    label (g, "poly", place::poly.x + 7.4f, row, Align::Left);
    label (g, "mono", place::mono.x + 7.4f, row, Align::Left, 18.8f);
    label (g, "legato", place::legato.x + 7.4f, row, Align::Left);
    lcd (g, place::voices);
    label (g, "voices", 430.6f, row, Align::Left);
    label (g, "unison", place::unison.x + 7.4f, row, Align::Left);
    menuArrow (g, place::oscStartArrow);
    lcd (g, place::oscStart);
    label (g, "Osc Start", 535, row, Align::Left, 30.5f);
    label (g, "Flt Reset", place::fltReset.x + 7.6f, row, Align::Left);
}

// ==================================================================== circulo dos filtros: so a base e o aro, que nao giram
void Background::filters (Graphics& g)
{
    const Pixels px (g);
    const auto c = place::disc;
    g.setGradientFill (ColourGradient (m (0xffb0c1c6), c.x - 40, c.y - 80, m (0xff9bb0b6), c.x + 40, c.y + 85, false));
    g.fillEllipse (Rect (196, 196).withCentre (c));
    {
        Graphics::ScopedSaveState state (g);
        Path clip; clip.addEllipse (Rect (190, 190).withCentre (c));
        g.reduceClipRegion (clip);
        brushed (g, Rect (300, 67, 198, 196), 0.045f, 23);
    }

    // aro: claro a esquerda, onde bate a luz; escuro a direita e embaixo
    struct Stop { float angle; Colour colour; };
    const Stop stops[] = { { -180, m (0xff4d7784) }, { -150, m (0xff6f929c) }, { -133, m (0xffa4b8bd) }, { -118, m (0xffdfe8ea) },
                           { -95, m (0xfff5f8f9) }, { -50, m (0xfff0f5f6) }, { -20, m (0xffdde6e9) }, { 10, m (0xffcad7db) }, { 32, m (0xffb9c9ce) },
                           { 46, m (0xffa3b9bf) }, { 58, m (0xff83a0a9) }, { 72, m (0xff557f8b) }, { 100, m (0xff4a7380) },
                           { 140, m (0xff466f7c) }, { 180, m (0xff4b7683) } };
    for (float a = -180.0f; a < 180.0f; a += 0.5f)
    {
        size_t k = 0;
        while (k + 2 < std::size (stops) && stops[k + 1].angle <= a) ++k;
        const float t = (a - stops[k].angle) / (stops[k + 1].angle - stops[k].angle);
        arc (g, c, 94.0f, a, a + 1.2f, 6.8f, stops[k].colour.interpolatedWith (stops[k + 1].colour, t));
    }
    const float one = px.line (1.0f);
    arc (g, c, 97.9f, 60.0f, 215.0f, one, m (0xffc4d4d8));               // fio de luz externo
    arc (g, c, 90.4f, -150.0f, 150.0f, one, m (0x60405f69));
    arc (g, c, 97.4f, -150.0f, 60.0f, one, m (0x60405f69));

    // ---- RND
    const float row = place::rnd.y;
    label (g, "RND", place::rnd.x + 8, row, Align::Left);
    small (g, "1", 351.5f, row);
    const auto slot = px (Rect (356, 261, 68, 11));
    g.setColour (glow (0.80f));   g.fillRoundedRectangle (slot.translated (0.4f * one, one), 5.4f);
    g.setColour (m (0xff4c6f7a)); g.fillRoundedRectangle (slot, 5.4f);
    vertical (g, { { slot.getY(), m (0xff87a2aa) }, { slot.getBottom(), m (0xffbccdd1) } });
    g.fillRoundedRectangle (slot.reduced (one), 5.4f - one);
    g.setColour (Colour (0xff0d2028));
    g.fillRect (px (Rect (place::rndLeft, slot.getCentreY() - 1.0f, place::rndRight - place::rndLeft, 2.0f)));
    text (g, utf8 ("∞"), { 429.5f, row }, 5.0f, col::label(), Face::VectorBold);
    label (g, "RND Int", 434, row, Align::Left);
    menuArrow (g, place::rndArrow);
    lcd (g, place::rndGroup);
}

// ==================================================================== volume e efeitos
void Background::output (Graphics& g)
{
    const Pixels px (g);
    const auto& p = look();
    {
        Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (juce::Rectangle<int> (500, 60, 200, 206));
        Path ring = superEllipse ({ 681, 164.5f }, 132, 81.5f, 2.6f);
        ring.addPath (superEllipse ({ 683, 164.0f }, 99, 67.5f, 3.4f));
        ring.setUsingNonZeroWinding (false);
        g.setColour (glow (0.18f));
        g.fillPath (ring, juce::AffineTransform::translation (0.0f, px.line (1.0f)));
        vertical (g, { { 83, m (0xff657d87) }, { 164, m (0xff637b85) }, { 246, m (0xff67818c) } });
        g.fillPath (ring);

        const auto pad = superEllipse ({ 690, 163.6f }, 79.5f, 46.8f, 2.9f);
        g.setColour (p.glassRim);
        g.fillPath (pad, juce::AffineTransform::translation (0.3f, 1.7f));
        g.setColour (p.glassEdge);
        g.fillPath (pad, juce::AffineTransform::translation (-0.5f, -0.9f));
        ColourGradient grad (p.glassTop, 660, 118, p.glassLow.interpolatedWith (p.glassMid, 0.6f), 660, 210, false);
        grad.addColour (0.30, p.glassMid);
        g.setGradientFill (grad);
        g.fillPath (pad);
    }
    text (g, "y", { 623.5f, 165.0f }, 7.0f, p.axis, Face::Small);
    text (g, "x", { 661.0f, 203.0f }, 7.0f, p.axis, Face::Small);

    for (auto k : { place::volume, place::sine, place::distortion, place::tone, place::intensity, place::speed })
    {
        for (float a : { -135.0f, 135.0f }) ringTick (g, k, a, 21.5f, 25.0f);
        ringKnobBody (g, { k });
    }
    ringTick (g, place::volume, 90.0f, 21.5f, 25.0f);
    small (g, "-", 494.5f, 143.5f);
    text (g, utf8 ("∞"), { 500.5f, 143.5f }, 5.0f, col::label(), Face::Vector);
    small (g, "dB", 509.0f, 143.5f);
    small (g, "-0dB", 551.6f, 121.5f, Align::Left, 14.2f);
    small (g, "+6dB", 552.0f, 143.5f);
    label (g, "Volume", 527.4f, 149.2f);
    small (g, "0", 507.0f, 222.0f); small (g, "full", 550.0f, 222.0f);
    label (g, "Sine Level", 527.0f, 228.4f);

    small (g, "0", 570.5f, 115.0f); small (g, "full", 614.0f, 115.0f);
    label (g, "Distortion", 592.2f, 120.0f);
    small (g, "dark", 642.5f, 108.5f); small (g, "bright", 685.5f, 108.5f);
    label (g, "Tone", 663.5f, 112.0f);
    small (g, "0", 570.5f, 246.5f); small (g, "full", 614.0f, 246.5f);
    label (g, "Intensity", 591.0f, 251.8f);
    small (g, "low", 641.5f, 256.0f); small (g, "high", 686.5f, 256.0f);
    label (g, "Speed", 664.0f, 261.0f);

    label (g, "Soft", place::soft.x + 8, place::soft.y, Align::Left);
    label (g, "Hard", place::hard.x + 8, place::hard.y, Align::Left);
    label (g, "Chorus", place::chorus.x + 8, place::chorus.y, Align::Left);
    label (g, "Flanger", place::flanger.x + 8, place::flanger.y, Align::Left);
    label (g, "Phaser", place::phaser.x + 8, place::phaser.y, Align::Left);
}

// ==================================================================== LFOs, envelopes e controladores MIDI
namespace
{
constexpr float kTopLine = 386, kBottomLine = 458, kLine = 3, kNotch = 3;

// Trilho: parede escura, risco preto de dois pixels no meio, parede clara. Medido pixel a pixel no original.
void slot (Graphics& g, float centre)
{
    const Pixels px (g);
    const float x = px (centre), top = px (kTopLine + kLine), bottom = px (kBottomLine);
    auto stripe = [&] (float from, float to, juce::uint32 up, juce::uint32 down)
    {
        const auto r = Rect::leftTopRightBottom (px (x + from), top, px (x + to), bottom);
        if (r.getWidth() <= 0.0f) return;
        g.setGradientFill (ColourGradient (m (up), 0, top, m (down), 0, bottom, false));
        g.fillRect (r);
    };
    stripe (-5, -4, 0x40ffffff, 0x20ffffff);
    stripe (-4, -2, 0xff83a5b1, 0xff557a88);
    stripe (-2, -1, 0xffbdd2d9, 0xff8fabb5);
    stripe (1, 2, 0xffcfdee3, 0xffb3cad2);
    stripe (2, 3, 0xffb4c7cd, 0xff9db7bf);
    stripe (3, 4, 0xfff0f5f6, 0xffdce7ea);

    // bicos que ligam o trilho as duas linhas do contorno
    auto beak = [&] (float base, float tip, Colour c)
    {
        Path b;
        b.startNewSubPath (px (x - 4), base); b.lineTo (px (x + 4), base); b.lineTo (px (x + 1), tip); b.lineTo (px (x - 1), tip);
        b.closeSubPath();
        g.setColour (c);
        g.fillPath (b);
    };
    beak (top, px (kTopLine + kLine + kNotch), m (0xff7598a4));
    beak (bottom, px (kBottomLine - kNotch), m (0xffe3eaed));
    g.setColour (darkSkin() ? Colour (0xff02060a) : Colour (0xff38474c));
    g.fillRect (Rect::leftTopRightBottom (px (x - 1), px (kTopLine + kLine + kNotch), px (x + 1), px (kBottomLine - kNotch)));
}

// Contorno em forma de estadio que abraca um grupo de trilhos: a linha some nas pontas.
void cradle (Graphics& g, float x0, float x1)
{
    const Pixels px (g);
    const float curve = 40.0f, middle = 0.5f * (kTopLine + kBottomLine + kLine);
    auto side = [&] (float outer, float thickness, float dir)                // meia volta: a linha de fora e a de dentro se encontram na ponta
    {
        const float inner = outer + dir * thickness, reach = dir * 25.0f;
        Path q;
        q.startNewSubPath (x0 + 2, outer + reach + dir * 6.0f);
        q.cubicTo (x0 + 6, outer + dir * 11.0f, x0 + 19, outer, x0 + curve, outer);
        q.lineTo (x1 - curve, outer);
        q.cubicTo (x1 - 19, outer, x1 - 6, outer + dir * 11.0f, x1 - 2, outer + reach + dir * 6.0f);
        q.cubicTo (x1 - 7.5f, inner + dir * 11.0f, x1 - 20, inner, x1 - curve, inner);
        q.lineTo (x0 + curve, inner);
        q.cubicTo (x0 + 20, inner, x0 + 7.5f, inner + dir * 11.0f, x0 + 2, outer + reach + dir * 6.0f);
        q.closeSubPath();
        return q;
    };
    auto inside = [&]
    {
        Path q;
        const float t = kTopLine + 1, b = kBottomLine + 2;
        q.startNewSubPath (x0 + curve, t); q.lineTo (x1 - curve, t);
        q.cubicTo (x1 - 14, t, x1, middle - 17, x1, middle);
        q.cubicTo (x1, middle + 17, x1 - 14, b, x1 - curve, b);
        q.lineTo (x0 + curve, b);
        q.cubicTo (x0 + 14, b, x0, middle + 17, x0, middle);
        q.cubicTo (x0, middle - 17, x0 + 14, t, x0 + curve, t);
        q.closeSubPath();
        return q;
    }();
    vertical (g, { { kTopLine, glow (0.20f) }, { middle, glow (0.02f) }, { middle + 1, Colour (0xff0f3440).withAlpha (0.02f) }, { kBottomLine, Colour (0xff0f3440).withAlpha (darkSkin() ? 0.28f : 0.15f) } });
    g.fillPath (inside);
    vertical (g, { { kTopLine, m (0xff6b8f9b) }, { kTopLine + 4, m (0xff7a9da8) }, { kTopLine + 31, m (0x607fa1ac) } });
    g.fillPath (side (px (kTopLine), px (kTopLine + kLine) - px (kTopLine), 1.0f));
    vertical (g, { { kBottomLine - 28, glow (0.30f) }, { kBottomLine, m (0xffe3eaed) }, { kBottomLine + 3, m (0xffe9eff1) } });
    g.fillPath (side (px (kBottomLine + kLine), px (kBottomLine + kLine) - px (kBottomLine), -1.0f));
}

void heading (Graphics& g, const char* s, float x)       { text (g, s, { x, place::headingRow }, 7.0f, ink (0xff43565e), Face::Label); }
void ends (Graphics& g, float x, const char* high, const char* low)
{
    small (g, high, x, place::highRow);
    small (g, low, x, place::lowRow);
}

void bigNumber (Graphics& g, const char* above, const char* number, const char* below, float x)
{
    const auto c = darkSkin() ? Colour (0xff5d7b8a) : Colour (0xff6a828d);
    text (g, above, { x, 407.5f }, 7.0f, c, Face::Heavy);
    text (g, number, { x, 420.5f }, 13.0f, c, Face::VectorBold);
    if (below[0] != 0) text (g, below, { x, 434.5f }, 7.0f, c, Face::Heavy);
}

// "0" e "∞" em uma caixinha, ligados ao trilho por um risco
void centreMark (Graphics& g, float slotX, const char* s, bool infinity)
{
    const Pixels px (g);
    const float one = px.line (1.0f), y = place::sliderCentre;
    const auto box = px (Rect (slotX - 17.0f, y - 4.5f, 10.0f, 9.0f));
    g.setColour (glow (0.65f));   g.drawRoundedRectangle (box.reduced (0.5f * one).translated (0.5f * one, 0.5f * one), 2.6f, one);
    g.setColour (m (0xff7fa0ab)); g.drawRoundedRectangle (box.reduced (0.5f * one), 2.6f, one);
    text (g, utf8 (s), box.getCentre(), infinity ? 5.0f : 6.0f, col::label(), infinity ? Face::VectorBold : Face::Small);
    g.setColour (glow (0.85f));
    g.fillRect (Rect::leftTopRightBottom (box.getRight(), px (y), px (slotX - 4.0f), px (y) + one));
}
}

void stripMetal (Graphics& g)
{
    if (modernSkin()) { modern::strip (g); return; }
    vertical (g, { { 483, m (0xff88a5ab) }, { 495, m (0xff7c9ca4) }, { 514, m (0xff6d8b96) } });
    g.fillRect (Pixels (g) (Rect (0, 483, 700, 31)));
    brushed (g, Rect (0, 361, 700, 153), 0.060f, 37);
}

void Background::lower (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    vertical (g, { { 361, m (0xffd5dee1) }, { 372, m (0xffcad4d8) }, { 400, m (0xffb7c5ca) }, { 425, m (0xff9db0b7) }, { 450, m (0xff86a1a9) }, { 483, m (0xff6e8c97) } });
    g.fillRect (px (Rect (0, 361, 700, 122)));
    brushed (g, Rect (0, 361, 700, 122), 0.060f, 37);                                       // abaixo de 483 fica a faixa dos macros
    g.setColour (Colour (0xff0b2029));                      g.fillRect (px (Rect (0, 360, 700, 1)));
    g.setColour (glow (0.7f));                              g.fillRect (Rect (0, px (361.0f), 700, one));
    g.setColour (m (0xff3d636d));                           g.fillRect (Rect (0, px (482.0f), 700, one));
    g.setColour (glow (0.4f));                              g.fillRect (Rect (0, px (482.0f) + one, 700, one));

    // ---- LFOs
    cradle (g, 5, 106);
    cradle (g, 164, 240);
    for (float x : place::lfo) slot (g, x);
    heading (g, "EG", place::lfo[0]);   ends (g, place::lfo[0], "delay", "decay");
    heading (g, "Rate", place::lfo[1]); ends (g, place::lfo[1], "high", "low");
    heading (g, "Rate", place::lfo[2]); ends (g, place::lfo[2], "free", "sync");
    heading (g, "Wave", place::waveCentre);
    bigNumber (g, "LFO", "1", "poly", 19.0f);
    bigNumber (g, "LFO", "2", "mono", 219.0f);
    centreMark (g, place::lfo[0], "0", false);
    small (g, "dc", place::lfo[2] - 12.0f, place::sliderCentre);
    g.setColour (ink (0xff4d6872));
    g.fillRect (Rect::leftTopRightBottom (px (place::lfo[2] - 7.0f), px (place::sliderCentre), px (place::lfo[2] - 4.0f), px (place::sliderCentre) + one));
    for (const auto& r : { place::lfo1Eg, place::lfo1Rate, place::lfo2Rate }) lcd (g, r);

    const Icon waves[] = { Icon::Triangle, Icon::SawDown, Icon::SawUp, Icon::SquareUni, Icon::SquareBi, Icon::RandomStep, Icon::RandomSmooth };
    const auto drawn = ink (0xff33474f);
    for (int i = 0; i < 7; ++i)
    {
        const float y = place::waveRow (i);
        icon (g, waves[i], { place::waveCentre, y }, i == 3 || i == 4 ? 14.0f : 10.5f, i < 3 ? 5.4f : 6.6f, drawn, 1.0f);
        if (i == 3 || i == 4)                                                  // linha do zero, pontilhada
        {
            const float line = px (i == 3 ? y + 3.0f : y);
            for (float x = px (place::waveCentre - 9.0f); x < place::waveCentre + 9.0f; x += 2.0f * one) g.fillRect (Rect (x, line, one, one));
        }
    }

    // ---- envelopes
    cradle (g, 247, 697);
    for (float x : place::env1) slot (g, x);
    for (const auto* e : { place::env2, place::env3 }) for (int i = 0; i < 6; ++i) slot (g, e[i]);
    heading (g, "A", place::env1[0]);
    ends (g, place::env1[0], "long", "short");
    ends (g, place::env1[1], "long", "short");
    for (const auto* e : { place::env2, place::env3 })
    {
        const char* names[] = { "A", "D", "S", "Time", "R", "Vel" };
        const char* high[] = { "long", "long", "full", "rise", "long", "full" };
        const char* low[] = { "short", "short", "0", "fall", "short", "0" };
        for (int i = 0; i < 6; ++i) { heading (g, names[i], e[i] + (i == 3 ? 1.0f : 0.0f)); ends (g, e[i], high[i], low[i]); }
        g.setColour (ink (0xff43565e));
        g.fillRect (Rect::leftTopRightBottom (px (e[2] + 6.0f), px (place::headingRow), px (e[2] + 12.0f), px (place::headingRow) + one));
        centreMark (g, e[3], "∞", true);
    }
    bigNumber (g, "ENV", "1", "", 273.0f);
    bigNumber (g, "ENV", "2", "", 343.0f);
    bigNumber (g, "ENV", "3", "vol", 513.0f);
    for (float x : { place::env1[0], place::env2[0], place::env3[0] })
    {
        small (g, "Time", x - 6.0f, 398.5f, Align::Right);
        small (g, "via Vel", x - 6.0f, 448.5f, Align::Right);
    }
    menuArrow (g, place::env1Arrow);
    lcd (g, place::env1Mode);
}

} // namespace ui
