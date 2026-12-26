#include "Relief.h"

namespace ui
{

using juce::AffineTransform;
using juce::Path;

// ==================================================================== formas
namespace
{
template <typename Do> void flatten (const Path& p, float longest, Do&& each)
{
    for (juce::PathFlatteningIterator i (p, {}, 0.02f); i.next();)
    {
        const Point a (i.x1, i.y1), b (i.x2, i.y2);
        const int pieces = juce::jmax (1, (int) std::ceil (a.getDistanceFrom (b) / longest));
        for (int n = 0; n < pieces; ++n) each (a + (b - a) * ((float) n / (float) pieces), a + (b - a) * ((float) (n + 1) / (float) pieces));
    }
}

// Uma curva chega aqui em pedacos retos: a direcao da borda passa a mudar aos poucos de um para o outro. As quinas ficam.
void soften (std::vector<Outline::Line>& lines)
{
    auto join = [] (Outline::Line& l, Outline::Line& next)
    {
        if (l.b.getDistanceFrom (next.a) > 0.01f || l.outB.getDotProduct (next.outA) < 0.90f) return;
        auto m = l.outB + next.outA;
        l.outB = next.outA = m / m.getDistanceFromOrigin();
    };
    for (size_t i = 0, start = 0; i < lines.size(); ++i)
    {
        if (i + 1 < lines.size() && lines[i].b.getDistanceFrom (lines[i + 1].a) <= 0.01f) { join (lines[i], lines[i + 1]); continue; }
        if (i > start) join (lines[i], lines[start]);       // o contorno fecha
        start = i + 1;
    }
}
}

const std::vector<Outline::Line>& Outline::edge() const
{
    if (! lines.empty()) return lines;
    std::vector<Line> tails;                                // onde a quina acaba em uma parte lisa, ela segue reto e se apaga
    for (size_t i = 0; i < parts.size(); ++i)
    {
        if (flat[i]) continue;
        auto hidden = [&] (Point p) { for (size_t j = 0; j < parts.size(); ++j) if (j != i && parts[j].contains (p, 0.05f)) return true; return false; };
        flatten (parts[i], 4.0f, [&] (Point a, Point b)
        {
            const float length = a.getDistanceFrom (b);
            if (length < 1.0e-4f) return;
            const Point along = (b - a) / length;
            Point side (along.y, -along.x);
            if (parts[i].contains ((a + b) * 0.5f + side * 0.08f, 0.05f)) side = -side;
            bool ha = parts.size() > 1 && hidden (a), hb = parts.size() > 1 && hidden (b);
            if (ha && hb) return;
            if (ha != hb)                                   // a borda entra na outra parte no meio do caminho: acha o ponto exato
            {
                Point in = ha ? a : b, out = ha ? b : a;
                for (int n = 0; n < 9; ++n) { const auto m = (in + out) * 0.5f; (hidden (m) ? in : out) = m; }
                (ha ? a : b) = out;
            }
            lines.push_back ({ a, b, side, side });
            if (ha == hb) return;
            const Point end = ha ? a : b, on = ha ? -along : along;
            for (size_t j = 0; j < parts.size(); ++j) if (flat[j] && parts[j].contains (end + on * 0.5f, 0.05f)) { tails.push_back ({ end, end + on * 36.0f, side, side, true }); break; }
        });
    }
    soften (lines);
    lines.insert (lines.end(), tails.begin(), tails.end());
    return lines;
}

Path Outline::border() const
{
    Path p;
    Point last { -1.0e6f, 0.0f };
    for (const auto& l : edge())
    {
        if (l.fading) continue;
        if (last.getDistanceFrom (l.a) > 0.01f) p.startNewSubPath (l.a);
        p.lineTo (l.b);
        last = l.b;
    }
    return p;
}

Rect Outline::bounds() const
{
    Rect r;
    for (const auto& p : parts) r = r.isEmpty() ? p.getBounds() : r.getUnion (p.getBounds());
    return r;
}

// ==================================================================== superficies
Grain::Grain (float scale, std::initializer_list<Octave> octaves, bool lit, int seed) : n (juce::jmax (16, juce::roundToInt (256.0f * scale))), tile ((size_t) (n * n), 0.0f)
{
    juce::Random dice (seed);
    struct Step { int a, b; float u; };
    auto steps = [this] (int cells)
    {
        std::vector<Step> s;
        for (int i = 0; i < n; ++i)
        {
            const float at = ((float) i + 0.5f) * (float) cells / (float) n, f = at - std::floor (at);
            s.push_back ({ (int) at % cells, ((int) at + 1) % cells, f * f * (3.0f - 2.0f * f) });
        }
        return s;
    };
    for (const auto& o : octaves)
    {
        std::vector<float> grid ((size_t) (o.across * o.down));
        for (auto& v : grid) v = 2.0f * dice.nextFloat() - 1.0f;
        const auto xs = steps (o.across), ys = steps (o.down);
        for (int y = 0; y < n; ++y)
        {
            const auto& t = ys[(size_t) y];
            const float* up = grid.data() + t.a * o.across;
            const float* low = grid.data() + t.b * o.across;
            float* row = tile.data() + y * n;
            for (int x = 0; x < n; ++x)
            {
                const auto& s = xs[(size_t) x];
                const float a = up[s.a] + s.u * (up[s.b] - up[s.a]), b = low[s.a] + s.u * (low[s.b] - low[s.a]);
                row[x] += o.weight * (a + t.u * (b - a));
            }
        }
    }
    if (lit)
    {
        const auto height = tile;
        const int d = juce::jmax (1, juce::roundToInt (0.45f * scale));
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x)
                tile[(size_t) (y * n + x)] = height[(size_t) ((y + d) % n * n + (x + d) % n)] - height[(size_t) ((y - d + n) % n * n + (x - d + n) % n)];
    }
    double sum = 0.0;
    for (float v : tile) sum += (double) v * v;
    const float level = 0.42f / std::max (1.0e-6f, (float) std::sqrt (sum / (double) tile.size()));
    for (auto& v : tile) v = juce::jlimit (-1.0f, 1.0f, v * level);
}

// ==================================================================== desenho
namespace
{
struct Near { float d2 = 1.0e12f, x = 0.0f, y = 0.0f; };   // a borda mais proxima: a distancia, em pixels, e uma direcao

struct Field
{
    int x0 = 0, y0 = 0, w = 0, h = 0;                       // em pixels da tela
    std::vector<Near> near;

    Field (Rect area, float k)
    {
        x0 = (int) std::floor (area.getX() * k); y0 = (int) std::floor (area.getY() * k);
        w = (int) std::ceil (area.getRight() * k) - x0; h = (int) std::ceil (area.getBottom() * k) - y0;
    }
    bool isEmpty() const { return w <= 0 || h <= 0; }

    // towards: a direcao guardada e a do ponto para a borda; senao, a do lado de fora da forma
    void measure (const std::vector<Outline::Line>& lines, float k, float band, bool towards = false)
    {
        near.assign ((size_t) (w * h), {});
        for (const auto& l : lines)
        {
            const float ax = l.a.x * k - (float) x0, ay = l.a.y * k - (float) y0, dx = (l.b.x - l.a.x) * k, dy = (l.b.y - l.a.y) * k;
            const float length2 = dx * dx + dy * dy, each = length2 > 0.0f ? 1.0f / length2 : 0.0f;
            const int left = juce::jmax (0, (int) (std::min (ax, ax + dx) - band)), right = juce::jmin (w - 1, (int) (std::max (ax, ax + dx) + band));
            const int top = juce::jmax (0, (int) (std::min (ay, ay + dy) - band)), bottom = juce::jmin (h - 1, (int) (std::max (ay, ay + dy) + band));
            for (int y = top; y <= bottom; ++y)
            {
                Near* row = near.data() + y * w;
                const float py = (float) y + 0.5f - ay;
                for (int x = left; x <= right; ++x)
                {
                    const float px = (float) x + 0.5f - ax, u = (px * dx + py * dy) * each, c = juce::jlimit (0.0f, 1.0f, u);
                    const float ex = c * dx - px, ey = c * dy - py, d2 = ex * ex + ey * ey;
                    if (d2 >= row[x].d2) continue;
                    if (l.fading)                           // so do lado de dentro, cada vez mais longe da borda
                    {
                        const float in = ex * l.outA.x + ey * l.outA.y, on = (1.0f - c) * juce::jlimit (0.0f, 1.0f, in / (0.6f * band * std::min (1.0f, 3.0f * c) + 0.5f));
                        if (c == u) row[x] = { d2, on * l.outA.x, on * l.outA.y };
                        continue;
                    }
                    if (c == u || d2 < 0.12f)
                    {
                        const float nx = l.outA.x + c * (l.outB.x - l.outA.x), ny = l.outA.y + c * (l.outB.y - l.outA.y), way = towards && ex * nx + ey * ny < 0.0f ? -1.0f : 1.0f;
                        row[x] = { d2, way * nx, way * ny };
                    }
                    else { const float d = std::sqrt (d2); row[x] = { d2, ex / d, ey / d }; }
                }
            }
        }
    }
};

float smooth (float a, float b, float x)
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}

struct Mix                                                  // cor premultiplicada, de 0 a 1
{
    float r = 0, g = 0, b = 0, a = 0;
    void over (float cr, float cg, float cb, float alpha) { const float keep = 1.0f - alpha; r = r * keep + cr * alpha; g = g * keep + cg * alpha; b = b * keep + cb * alpha; a = a * keep + alpha; }
    juce::PixelARGB pixel() const
    {
        auto byte = [] (float v) { return (juce::uint8) juce::jlimit (0, 255, (int) (v * 255.0f + 0.5f)); };
        return { byte (a), byte (r), byte (g), byte (b) };
    }
};

void place (Graphics& g, const juce::Image& im, int x0, int y0, float k)
{
    g.setOpacity (1.0f);
    g.drawImageTransformed (im, AffineTransform::translation ((float) x0, (float) y0).scaled (1.0f / k));
}
}

void plate (Graphics& g, const Outline& o, const Surface& s, Rim rim, Cast cast)
{
    const float k = Pixels (g).k, spread = cast.alpha > 0.0f ? cast.blur + std::max (std::fabs (cast.shift.x), std::fabs (cast.shift.y)) : 0.0f;
    Field f (o.bounds().expanded (rim.sunk ? 1.0f : spread + 1.0f).getIntersection (g.getClipBounds().toFloat()), k);
    if (f.isEmpty()) return;
    if (rim.width > 0.0f || spread > 0.0f) f.measure (o.edge(), k, k * std::max (rim.width, spread) + 2.0f);

    juce::Image mask (juce::Image::SingleChannel, f.w, f.h, true, juce::SoftwareImageType());
    {
        Graphics mg (mask);
        mg.addTransform (AffineTransform::scale (k).translated ((float) -f.x0, (float) -f.y0));
        mg.setColour (juce::Colours::white);
        for (const auto& p : o.shapes()) mg.fillPath (p);
    }

    // os tons, ja calculados de uma ponta a outra
    constexpr int kSteps = 512;
    std::vector<std::array<float, 3>> tones ((size_t) kSteps);
    for (int i = 0; i < kSteps; ++i)
    {
        const float t = (float) i / (float) (kSteps - 1);
        size_t n = 0;
        while (n + 2 < s.tones.size() && s.tones[n + 1].first <= t) ++n;
        const auto& [from, a] = s.tones[n];
        const auto& [to, b] = s.tones[std::min (n + 1, s.tones.size() - 1)];
        const float u = to > from ? juce::jlimit (0.0f, 1.0f, (t - from) / (to - from)) : 0.0f;
        tones[(size_t) i] = { (a.getFloatRed() + u * (b.getFloatRed() - a.getFloatRed())), (a.getFloatGreen() + u * (b.getFloatGreen() - a.getFloatGreen())), (a.getFloatBlue() + u * (b.getFloatBlue() - a.getFloatBlue())) };
    }
    const Point along = s.to - s.from;
    const float length2 = std::max (1.0e-6f, along.x * along.x + along.y * along.y), stepX = along.x / (length2 * k) * (float) (kSteps - 1), stepY = along.y / (length2 * k) * (float) (kSteps - 1);
    const float start = -(s.from.x * along.x + s.from.y * along.y) / length2 * (float) (kSteps - 1);

    const float width = rim.width * k;
    const int sx = juce::roundToInt (cast.shift.x * k), sy = juce::roundToInt (cast.shift.y * k);
    juce::Image out (juce::Image::ARGB, f.w, f.h, true, juce::SoftwareImageType());
    {
        juce::Image::BitmapData in (mask, juce::Image::BitmapData::readOnly), to (out, juce::Image::BitmapData::writeOnly);
        auto shade = [&] (int x, int y)                     // a sombra naquele ponto: a forma deslocada, com a borda suavizada
        {
            x -= sx; y -= sy;
            if (x < 0 || y < 0 || x >= f.w || y >= f.h) return rim.sunk ? cast.alpha : 0.0f;
            const float d = std::sqrt (std::min (1.0e8f, f.near[(size_t) (y * f.w + x)].d2)) / k;
            const float inside = smooth (-cast.blur, cast.blur, *in.getPixelPointer (x, y) >= 128 ? d : -d);
            return cast.alpha * (rim.sunk ? 1.0f - inside : inside);
        };
        for (int y = 0; y < f.h; ++y)
        {
            const juce::uint8* cover = in.getLinePointer (y);
            auto* row = reinterpret_cast<juce::PixelARGB*> (to.getLinePointer (y));
            for (int x = 0; x < f.w; ++x)
            {
                const float c = (float) cover[x] / 255.0f;
                Mix m;
                if (spread > 0.0f && ! rim.sunk && c < 1.0f) m.over (0, 0, 0, shade (x, y));
                if (c > 0.0f)
                {
                    const int gx = f.x0 + x, gy = f.y0 + y;
                    const auto& tone = tones[(size_t) juce::jlimit (0, kSteps - 1, (int) (start + ((float) gx + 0.5f) * stepX + ((float) gy + 0.5f) * stepY))];
                    float light = s.grain != nullptr ? s.strength * s.grain->at (gx, gy) : 0.0f, soft = 0.0f;
                    if (width > 0.0f)
                    {
                        const auto& e = f.near[(size_t) (y * f.w + x)];
                        const float d = std::sqrt (e.d2);
                        if (d < width + 0.5f)
                        {
                            const float tilt = rim.round ? juce::jlimit (0.0f, 1.0f, 1.0f - d / width) : 1.0f;             // reta: a quina toda com a mesma inclinacao
                            const float t = (rim.sunk ? 0.7071f : -0.7071f) * (e.x + e.y) * tilt;                          // de frente para a luz, 1; de costas, -1
                            const float on = juce::jlimit (0.0f, 1.0f, width - d + 0.5f);
                            light = light * (1.0f - 0.7f * on * std::min (1.0f, e.x * e.x + e.y * e.y)) + juce::jlimit (-1.0f, 1.0f, t > 0.0f ? 1.2f * t * rim.light : 1.05f * t * rim.dark) * on;
                        }
                    }
                    if (rim.sunk && spread > 0.0f) soft = shade (x, y);
                    float r = tone[0], gr = tone[1], b = tone[2];
                    if (light > 0.0f) { r += light * (1.0f - r); gr += light * (1.0f - gr); b += light * (1.0f - b); }
                    else              { r *= 1.0f + light; gr = gr * (1.0f + light) - 0.3f * rim.cool * light; b = b * (1.0f + 0.92f * light) - rim.cool * light; }
                    m.over (r * (1.0f - soft), gr * (1.0f - soft), b * (1.0f - soft), c);
                }
                row[x] = m.pixel();
            }
        }
    }
    place (g, out, f.x0, f.y0, k);
}

void engrave (Graphics& g, const Path& p, float width, float light, float dark)
{
    const float k = Pixels (g).k;
    Field f (p.getBounds().expanded (width + 1.0f).getIntersection (g.getClipBounds().toFloat()), k);
    if (f.isEmpty()) return;
    std::vector<Outline::Line> lines;
    const Pixels px (g);
    flatten (p, 24.0f, [&] (Point a, Point b)
    {
        if (std::fabs (a.x - b.x) < 1.0e-3f) a.x = b.x = px (a.x);              // os riscos retos seguem a grade de pixels
        if (std::fabs (a.y - b.y) < 1.0e-3f) a.y = b.y = px (a.y);
        const float length = a.getDistanceFrom (b);
        if (length < 1.0e-4f) return;
        const Point side ((b.y - a.y) / length, (a.x - b.x) / length);
        lines.push_back ({ a, b, side, side });
    });
    soften (lines);
    const float w = px.line (width) * k;
    f.measure (lines, k, w + 2.0f, true);
    juce::Image out (juce::Image::ARGB, f.w, f.h, true, juce::SoftwareImageType());
    {
        juce::Image::BitmapData to (out, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < f.h; ++y)                       // de um lado do risco a parede fica na sombra; do outro, pega luz
        {
            auto* row = reinterpret_cast<juce::PixelARGB*> (to.getLinePointer (y));
            for (int x = 0; x < f.w; ++x)
            {
                const auto& e = f.near[(size_t) (y * f.w + x)];
                if (e.d2 > 1.0e8f) continue;
                const float facing = 0.7071f * (e.x + e.y), slope = std::min (1.0f, 0.12f + 1.05f * std::fabs (facing)), d = facing > 0.0f ? std::sqrt (e.d2) : -std::sqrt (e.d2);
                auto part = [w] (float v) { return juce::jlimit (0.0f, 1.0f, v + 0.5f) * juce::jlimit (0.0f, 1.0f, w - v + 0.5f); };
                Mix m;
                m.over (0.0f, 0.0f, 0.02f, part (d) * slope * dark);
                m.over (1.0f, 1.0f, 1.0f, part (-d) * slope * light);
                row[x] = m.pixel();
            }
        }
    }
    place (g, out, f.x0, f.y0, k);
}

} // namespace ui
