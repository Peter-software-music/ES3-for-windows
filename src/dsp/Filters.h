// Secao de filtros de uma voz: Drive, Filtro 1 (multimodo de 12 dB), Filtro 2 (passa-baixas de 12/18/24 dB)
// e o cruzamento serie/paralelo controlado por "Blend".
#pragma once

#include "Oscillators.h"
#include "Simd.h"

namespace es3
{

// Overdrive: um saturador suave seguido de ganho. Com drive = 0 resta apenas a curvatura observada nas gravacoes de
// referencia (3o harmonico em torno de -38 dB). Ao subir, o som satura e fica mais alto; uma parcela que passa sem
// saturar cresce junto e conserva o desenho da onda, que nem no maximo vira uma quadrada.
struct Overdrive
{
    static constexpr float kOctaves = 2.2f, kClean = 0.3f;                              // ate +13 dB; 30% sem saturar
    static ES3_INLINE F4 saturate (F4 x)    { return F4 (2.0f) * fastTanh (F4 (0.5f) * x); }
    static float gain (float drive)         { return fastExp2 (drive * kOctaves); }
    static float saturated (float drive)    { return 1.0f - kClean * drive; }
    static float clean (float drive)        { return kClean * drive * gain (drive); }

    // Carater classico: satura mais e aumenta menos o volume. O joelho mais duro da harmonicos impares que diminuem devagar
    // (3o, 5o, 7o...), como nas gravacoes do ES2, em vez de quase so o terceiro. O teto e a inclinacao sao os mesmos.
    static constexpr float kClassicOctaves = 3.4f, kKnee = 2.25f;
    static ES3_INLINE F4 knee (F4 x)
    {
        const F4 u = lower (upper (x * F4 (1.0f / kKnee), -1.0f), 1.0f), u2 = u * u, u4 = u2 * u2;
        return F4 (kKnee) * u * (F4 (1.0f) - u4 * u4 * F4 (1.0f / 9.0f));
    }
    static float classicGain (float drive)      { return fastExp2 (drive * (1.35f - 0.35f * drive) * kClassicOctaves); }
    static float classicSaturated (float drive) { const float u = (1.0f - drive) * (1.0f - drive); return 0.48f + 0.52f * u * u; }
    static float classicClean (float drive)     { return 0.45f * drive; }
    static float classicHard (float drive)      { return std::min (1.0f, 3.0f * drive); }
};

// O filtro do carater classico perto do limite da taxa. "error" move o corte com o proprio sinal: e o que faz surgir
// frequencias estranhas com a ressonancia alta e o corte todo aberto. "air" deixa passar um pouco mais de agudos.
struct FilterCharacter
{
    F4 error, air;
    ES3_INLINE F4 bend (F4 g, F4 s) const { return g * (F4 (1.0f) + error * lower (upper (s, -1.0f), 1.0f)); }
};

// Filtro 1: variavel de estado com realimentacao de atraso zero (TPT).
struct Filter1
{
    // resonance 0..1 -> amortecimento. Em 0 o Q e ~0,65 (medido nas gravacoes); em 1 ha auto-oscilacao.
    static float damping (float resonance)
    {
        const float q = 1.0f - resonance;
        return 1.54f * q * q * (0.35f + 0.65f * q) + 0.10f * q - 0.03f * resonance - 0.10f * q * q * q;
    }

    F4 s1, s2;

    template <bool classic>
    ES3_INLINE F4 process (F4 x, F4 g, F4 k, Filter1Mode mode, const FilterCharacter& c)
    {
        if constexpr (classic) g = c.bend (g, s1);
        const F4 kEff = k + F4 (0.09f) * s1 * s1;             // limita a auto-oscilacao, como um circuito
        const F4 a1 = F4 (1.0f) / (F4 (1.0f) + g * (g + kEff));
        const F4 v3 = x - s2;
        const F4 bp = a1 * (s1 + g * v3);
        const F4 lp = s2 + g * bp;
        s1 = bp + bp - s1;
        s2 = lp + lp - s2;
        switch (mode)
        {
            case Filter1Mode::Lo: if constexpr (classic) return lp + c.air * (s2 - lp); else return lp;
            case Filter1Mode::Hi: return x - kEff * bp - lp;
            case Filter1Mode::BR: return x - kEff * bp;
            case Filter1Mode::BP: return bp * (F4 (0.54f) + F4 (0.65f) * upper (kEff, 0.0f));      // ganho 1 na ressonancia minima
            case Filter1Mode::Peak: default: return x + F4 (3.0f) * upper (kEff, 0.0f) * bp;        // +12 dB na frequencia central
        }
    }
};

// Filtro 2: escada de quatro polos com realimentacao de atraso zero e saturacao na entrada.
struct Filter2
{
    // A escada oscila sozinha a partir de 4. No ES2 isso ja acontece com ressonancia 0,77 (ha um preset, "Random Sines",
    // cujo unico som e essa oscilacao); com o maximo em 5,3 o limiar fica em 0,74.
    static constexpr float kMinFeedback = 0.3f, kMaxFeedback = 5.3f;
    static float feedback (float resonance) { return kMinFeedback + resonance * (kMaxFeedback - kMinFeedback); }

    F4 s[4];

    // slope: 0 = 12 dB, 1 = 18 dB, 2 = 24 dB
    template <bool classic>
    ES3_INLINE F4 process (F4 x, F4 g, F4 k, F4 inputGain, int slope, const FilterCharacter& c)
    {
        if constexpr (classic) g = c.bend (g, s[0]);
        // uma divisao so para as duas necessarias: 1 / (1 + g) e 1 / (1 + k G^4), com G = g / (1 + g)
        const F4 h = F4 (1.0f) + g, h2 = h * h, h4 = h2 * h2, g2 = g * g, g4 = g2 * g2;
        const F4 loop = h4 + k * g4, r = F4 (1.0f) / (h * loop), G = g * (r * loop);
        const F4 in = x * inputGain;
        const F4 y4 = (g4 * in + ((s[0] * g + s[1] * h) * g2 + (s[2] * g + s[3] * h) * h2)) * (r * h);
        F4 u = Overdrive::saturate (in - k * y4);
        F4 y[4];
        for (int i = 0; i < 4; ++i)
        {
            const F4 v = (u - s[i]) * G;
            y[i] = v + s[i];
            s[i] = y[i] + v;
            u = y[i];
        }
        const int tap = slope + 1;
        if constexpr (classic) return y[tap] + c.air * (s[tap] - y[tap]);
        else return y[tap];
    }
};

// A ressonancia em forma de equalizador: um realce plano dos agudos (shelf de 24 dB por oitava, em duas secoes) ou um pico de
// largura fixa (uma secao so), com ganho 1 nos graves. Enquanto ela age, o filtro fica sem ressonancia propria. O pico fica logo
// depois do seu filtro. O shelf de dois filtros em serie fica no fim: antes do overdrive, ele seria achatado pela saturacao.
// "Strange" sao as frequencias estranhas da ressonancia no fim do curso: um tom que corre por toda a faixa realcada, levado pela
// propria onda, em vez de um apito parado em um ponto so.
struct ResonanceEq
{
    enum Value { G, WidthA, WidthB, Top, MidA, MidB, Strange, Hold, kNumValues };
    using Values = std::array<float, (size_t) kNumValues>;
    using State = std::array<float, 6>;                     // duas secoes (4), o nivel da entrada e a fase do tom
    static bool idle (const Values& v) { return v[Top] == 1.0f && v[MidA] == 0.0f && v[MidB] == 0.0f && v[Strange] == 0.0f; }
    static void silence (Values& v)    { v[Top] = 1.0f; v[MidA] = v[MidB] = v[Strange] = 0.0f; }

    static constexpr float kLowest = 8500.0f, kHighest = 20000.0f;          // por onde o tom corre

    F4 now[kNumValues], step[kNumValues], s[6];

    ES3_INLINE F4 section (F4 x, F4& s1, F4& s2, F4 width, F4 mid) const
    {
        const F4 d = F4 (1.0f) / (F4 (1.0f) + now[G] * (now[G] + width));
        const F4 bp = d * (s1 + now[G] * (x - s2)), lp = s2 + now[G] * bp;
        s1 = bp + bp - s1;
        s2 = lp + lp - s2;
        return now[Top] * x + mid * bp + (F4 (1.0f) - now[Top]) * lp;
    }
    ES3_INLINE F4 process (F4 x, F4 lowest, F4 range)
    {
        for (int i = 0; i < kNumValues; ++i) now[i] += step[i];
        const F4 y = section (section (x, s[0], s[1], now[WidthA], now[MidA]), s[2], s[3], now[WidthB], now[MidB]);
        const F4 level = upper (upper (x, F4() - x), s[4] * now[Hold]);                                          // o pico recente da onda
        const F4 way = x / (level + F4 (1.0e-9f));                                                              // -1..1, em qualquer volume
        const F4 turned = s[5] + lowest + range * (F4 (0.5f) + F4 (0.5f) * way);
        s[4] = level;
        s[5] = whereAbove (turned, 0.5f, turned - F4 (1.0f), turned);
        return y + now[Strange] * level * s[5] * (F4 (8.0f) - F4 (16.0f) * upper (s[5], F4() - s[5]));          // seno por parabolas
    }
};

struct FilterTargets
{
    bool on = true, series = true, fat = true, classic = false;
    ResonanceBand band[2] { ResonanceBand::Auto, ResonanceBand::Auto };
    Filter1Mode mode1 = Filter1Mode::Lo;
    int slope2 = 2;
    float blend = 0.0f, drive = 0.0f;
    float cut1 = 1.0f, res1 = 0.0f, cut2 = 1.0f, res2 = 0.0f, fm = 0.0f;    // cortes em 0..1 (10 oitavas)
    float knob[2] { 1.0f, 1.0f };           // so os botoes Cut: um envelope que passa do maximo por um instante nao os deixa "no maximo"
    float drift = 0.0f;                     // quanto dos cortes vem do botao Analog: com o Cut no maximo, o acaso nao conta
};

// Filtros de uma voz. O calculo e feito para ate quatro vozes juntas, com resultado identico ao de uma por vez.
class FilterSection
{
public:
    void reset (float kick = 0.0f) { state.fill (0.0f); state[0] = state[2] = kick; for (auto& e : eq) e.state.fill (0.0f); }
    void snapTo (const FilterTargets&, float sampleRate);

    // Deixa os filtros como se a entrada ja estivesse parada em "level" ha algum tempo: a saida comeca nesse nivel.
    void settle (float level);

    // Valores a atingir ao fim das proximas "length" amostras.
    void setTargets (const FilterTargets&, int length, float sampleRate);

    // x[v]: entrada e saida da voz v; sine[v]: senoide do oscilador 1, que modula o corte do filtro 2 (so e lida se
    // usesSine()).
    static void process (FilterSection* const* voices, int count, int n, float* const* x, const float* const* sine);
    void process (int n, float* x, const float* sine) { FilterSection* self = this; process (&self, 1, n, &x, &sine); }
    bool usesSine() const { return fmActive; }

private:
    enum Value { G1, K1, G2, K2, Blend, Drive, Cut2, Fm, Saturated, Clean, Input, Hard, Error1, Air1, Error2, Air2, kNumValues };
    using Values = std::array<float, (size_t) kNumValues>;
    // Reparte a ressonancia de cada filtro entre ele proprio (o que fica em res1 e res2) e o equalizador (shaped).
    static Values convert (FilterTargets, float invRate, ResonanceEq::Values (&shaped)[2]);
    static float openTop (float cut, float resonance, float invRate);
    bool sameSwitches (const FilterSection& o) const
    {
        return mode.on == o.mode.on && mode.series == o.mode.series && mode.classic == o.mode.classic && mode.mode1 == o.mode.mode1 && mode.slope2 == o.mode.slope2
            && atEnd (0) == o.atEnd (0) && atEnd (1) == o.atEnd (1);
    }
    static bool isPeak (ResonanceBand b) { return b == ResonanceBand::Wide || b == ResonanceBand::Narrow; }
    bool atEnd (int f) const             { return mode.series && ! isPeak (mode.band[f]); }        // onde fica o equalizador da ressonancia
    template <bool classic> static void processGroup (FilterSection* const* voices, int count, int n, float* const* x, const float* const* sine);

    std::array<float, 6> state {};      // memoria do filtro 1 (2) e do filtro 2 (4)
    FilterTargets mode;                 // chaves e modos (mudam sem rampa)
    Values cur {}, goal {}, delta {};
    struct Eq { ResonanceEq::Values cur, goal, delta; ResonanceEq::State state {}; bool active = false; };
    std::array<Eq, 2> eq;
    float invRate = 1.0f / 44100.0f;
    bool fmActive = false;
};

} // namespace es3
