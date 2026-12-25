#include "Filters.h"

namespace es3
{

// g = tan(pi * fc / fs), com o corte limitado a 47% da taxa de amostragem
template <typename T> static ES3_INLINE T warp (T cutNorm, T invRate, T limit)
{
    const T hz = T (20.0f) * fastExp2 (T (10.0f) * lower (upper (cutNorm, T (-0.2f)), T (1.1f)));
    return fastTan (T (kPiF) * lower (hz * invRate, limit));
}

// Na taxa normal, um filtro todo aberto (20 kHz) quase nao toca nos agudos: a conta digital os espreme contra o limite da
// taxa. Em taxas altas e no HQ ele se comporta como um circuito e ja escureceria a partir de 10 kHz. Para o "aberto" soar
// igual em todos os casos, ali o corte passa de 20 kHz no fim do curso. A ressonancia, que tem nota propria, nao se desloca.
float FilterSection::openTop (float cut, float resonance, float invRate)
{
    const float over = std::max (cut - 0.86f, 0.0f), calm = 1.0f - clamp01 (resonance);
    const float amount = clamp01 ((1.0f / invRate - 48000.0f) * (1.0f / 40200.0f));           // 0 ate 48 kHz, 1 a partir de 88,2 kHz
    return cut + 3.3f * over * over * calm * calm * amount;
}

static ES3_INLINE float rise (float x, float from, float to) { const float t = clamp01 ((x - from) / (to - from)); return t * t * (3.0f - 2.0f * t); }

// O equalizador da ressonancia. O ganho cresce com ela, ate 24 dB.
namespace eq
{
constexpr float kMaxDb = 24.0f;
constexpr float kShelfHz = 7600.0f;                         // aqui o shelf esta a 3 dB do topo; em 8,5 kHz, a menos de 1,5
constexpr float kPeakTop = 0.935f;                          // 13 kHz, o meio da faixa de 8,5 a 20 kHz: dai o pico nao passa
constexpr float kWideQ = 0.7f, kNarrowQ = 6.0f;
constexpr float kOpenFrom = 0.975f, kOpenTo = 0.997f;       // de 17 a 20 kHz: onde o corte passa a valer como "no maximo"
constexpr float kStrange = 0.33f;
}

FilterSection::Values FilterSection::convert (FilterTargets t, float invRate, ResonanceEq::Values (&shaped)[2])
{
    const float cut[2] { t.cut1, t.cut2 }, res[2] { t.res1, t.res2 };
    float* const own[2] { &t.res1, &t.res2 };
    float shelf[2] {}, strange[2] {};                       // 0..1: quanto do ganho maximo e das frequencias estranhas
    for (int f : { 0, 1 })
    {
        shaped[f].fill (0.0f);
        ResonanceEq::silence (shaped[f]);
        if (res[f] <= 0.0f) continue;
        // "No maximo" quer dizer o botao Cut no fim do curso e nada fechando o filtro. O FM do filtro 2 o fecha a cada ciclo.
        const float open = rise (std::min (cut[f] - t.drift, t.knob[f]), eq::kOpenFrom, eq::kOpenTo) * (f == 1 ? 1.0f - rise (t.fm, 0.0f, 0.1f) : 1.0f);
        const float part = t.band[f] == ResonanceBand::Auto ? (t.classic ? open : 0.0f) : 1.0f, over = clamp01 ((res[f] - 0.74f) * (1.0f / 0.26f));
        *own[f] = res[f] * (1.0f - part);
        if (isPeak (t.band[f])) continue;
        shelf[f] = res[f] * part;
        strange[f] = t.classic ? over * over * open : 0.0f;
    }
    if (t.series)
    {
        // Os dois realces ficam no fim, um depois do outro: somados, nao passam do ganho de um. O Blend desvia parte do som de um dos
        // filtros, e com ela a sua ressonancia. E o apito de um filtro que oscila nos agudos nao pode ser realcado pelo outro.
        auto keeps = [&] (int other) { return 1.0f - rise (*own[other], 0.5f, 0.74f) * rise (cut[other], 0.75f, 0.85f); };
        const float first = (1.0f - std::max (t.blend, 0.0f)) * keeps (1), second = (1.0f - std::max (-t.blend, 0.0f)) * keeps (0);
        shelf[0] *= first; strange[0] *= first;
        const float left = second * (1.0f - shelf[0]);
        shelf[1] *= left; strange[1] *= left;
    }
    for (int f : { 0, 1 })
    {
        auto& e = shaped[f];
        if (isPeak (t.band[f]) && res[f] > 0.0f)
        {
            // no corte, cada polo a mais do filtro 2 tira 3 dB: o pico devolve, para ter a mesma altura nas tres inclinacoes
            const float a = dbToGain (0.5f * (eq::kMaxDb * res[f] + (f == 1 ? 3.0f * (float) t.slope2 * rise (res[f], 0.0f, 0.25f) : 0.0f)));
            e[ResonanceEq::WidthA] = 1.0f / ((t.band[f] == ResonanceBand::Wide ? eq::kWideQ : eq::kNarrowQ) * a);
            e[ResonanceEq::WidthB] = 1.0f;
            e[ResonanceEq::MidA] = e[ResonanceEq::WidthA] * (a * a - 1.0f);
        }
        if (shelf[f] <= 0.0f) continue;
        const float a = dbToGain (0.25f * eq::kMaxDb * shelf[f]);                               // cada secao da metade do ganho
        e[ResonanceEq::G] = fastTan (kPiF * eq::kShelfHz * invRate);
        e[ResonanceEq::WidthA] = 1.8477591f;                                                     // Butterworth de quarta ordem
        e[ResonanceEq::WidthB] = 0.7653669f;
        e[ResonanceEq::Top] = a * a;
        e[ResonanceEq::MidA] = e[ResonanceEq::WidthA] * (1.0f - a) * a;
        e[ResonanceEq::MidB] = e[ResonanceEq::WidthB] * (1.0f - a) * a;
        e[ResonanceEq::Strange] = eq::kStrange * strange[f];
        e[ResonanceEq::Hold] = std::exp (-invRate / 0.02f);
    }

    // os cortes passam pela mesma conta usada em cada amostra quando ha FM
    float g[4] {};
    const float cut2 = openTop (t.cut2, t.res2, invRate), cuts[4] { openTop (t.cut1, t.res1, invRate), cut2, std::min (cut[0], eq::kPeakTop), std::min (cut[1], eq::kPeakTop) };
    warp (F4::load (cuts), F4 (invRate), F4 (0.47f)).store (g);
    for (int f : { 0, 1 }) if (isPeak (t.band[f])) shaped[f][ResonanceEq::G] = g[2 + f];

    Values v {};
    v[G1] = g[0];
    v[K1] = Filter1::damping (t.res1);
    v[G2] = g[1];
    v[K2] = Filter2::feedback (t.res2);
    v[Blend] = t.blend;
    v[Drive] = t.classic ? Overdrive::classicGain (t.drive) : Overdrive::gain (t.drive);
    v[Saturated] = t.classic ? Overdrive::classicSaturated (t.drive) : Overdrive::saturated (t.drive);
    v[Clean] = t.classic ? Overdrive::classicClean (t.drive) : Overdrive::clean (t.drive);
    if (t.classic)
    {
        auto error = [] (float cut, float res) { const float over = clamp01 ((res - 0.74f) * (1.0f / 0.26f)); return 0.55f * over * over * rise (cut, 0.80f, 0.97f); };
        auto air = [] (float tangent) { return 0.6f / (1.0f + 4.0f * tangent * tangent); };
        v[Hard] = Overdrive::classicHard (t.drive);
        v[Error1] = error (t.cut1, t.res1); v[Air1] = air (g[0]);
        v[Error2] = error (t.cut2, t.res2); v[Air2] = air (g[1]);
    }
    v[Cut2] = cut2;
    v[Fm] = t.fm;
    v[Input] = t.fat ? 1.0f + v[K2] : 1.0f + Filter2::kMinFeedback;         // "Fat" devolve os graves perdidos
    return v;
}

void FilterSection::snapTo (const FilterTargets& t, float sampleRate)
{
    mode = t;
    invRate = 1.0f / sampleRate;
    ResonanceEq::Values shaped[2];
    cur = goal = convert (t, invRate, shaped);
    delta.fill (0.0f);
    for (size_t f : { 0u, 1u })
    {
        eq[f].cur = eq[f].goal = shaped[f];
        eq[f].delta.fill (0.0f);
        eq[f].active = ! ResonanceEq::idle (shaped[f]);
    }
    fmActive = t.fm > 1.0e-4f;
}

void FilterSection::settle (float x)
{
    if (! mode.on) return;
    const float kick1 = state[0], kick2 = state[2];                         // o impulso do Flt Reset continua valendo
    auto overdrive = [this] (float v)
    {
        const float x = goal[Drive] * v;
        float knee[4];
        Overdrive::knee (F4 (x)).store (knee);
        return lerp (2.0f * std::tanh (0.5f * x), knee[0], goal[Hard]) * goal[Saturated] + goal[Clean] * v;
    };
    const float around1 = mode.series ? std::max (goal[Blend], 0.0f) : 0.0f, around2 = mode.series ? std::max (-goal[Blend], 0.0f) : 1.0f;
    const float first = lerp (x, overdrive (x), around2);
    const bool passes = mode.mode1 != Filter1Mode::Hi && mode.mode1 != Filter1Mode::BP;     // com a entrada parada, estes dao zero
    const float a = passes ? first : 0.0f, second = mode.series ? overdrive (lerp (a, x, around1)) : first;
    // escada em repouso: os quatro polos no mesmo nivel u = sat (entrada - k u)
    float u = 0.0f;
    for (int i = 0; i < 24; ++i) u = lerp (u, 2.0f * std::tanh (0.5f * (second * goal[Input] - goal[K2] * u)), 0.25f);
    state = { kick1, first, u + kick2, u, u, u };
    const float out[2] { a, u }, end = lerp (u, a, around2);                // com a entrada parada, o equalizador nao muda nada
    for (int f : { 0, 1 }) if (eq[(size_t) f].active) { const float v = atEnd (f) ? end : out[f]; eq[(size_t) f].state = { 0.0f, v, 0.0f, v, std::fabs (v), 0.0f }; }
}

void FilterSection::setTargets (const FilterTargets& t, int length, float sampleRate)
{
    mode = t;
    invRate = 1.0f / sampleRate;
    cur = goal;
    ResonanceEq::Values shaped[2];
    goal = convert (t, invRate, shaped);
    const float r = 1.0f / (float) length;
    for (size_t i = 0; i < cur.size(); ++i) delta[i] = (goal[i] - cur[i]) * r;
    for (size_t f : { 0u, 1u })
    {
        auto& e = eq[f];
        const bool was = ! ResonanceEq::idle (e.goal), now = ! ResonanceEq::idle (shaped[f]);
        if (! was && ! now) { if (e.active) { e.active = false; e.state.fill (0.0f); } continue; }
        // ao entrar e ao sair, so o ganho se move; a frequencia e a largura ja sao (ou continuam) as do realce
        e.cur = was ? e.goal : shaped[f];
        e.goal = now ? shaped[f] : e.goal;
        if (! was) ResonanceEq::silence (e.cur);
        if (! now) ResonanceEq::silence (e.goal);
        for (size_t i = 0; i < e.cur.size(); ++i) e.delta[i] = (e.goal[i] - e.cur[i]) * r;
        e.active = true;
    }
    fmActive = goal[Fm] > 1.0e-4f || cur[Fm] > 1.0e-4f;
}

void FilterSection::process (FilterSection* const* voices, int count, int n, float* const* x, const float* const* sine)
{
    for (int i = 0; i < count;)
    {
        // quatro vozes por vez, enquanto as chaves forem as mesmas
        int j = i + 1;
        while (j < count && j - i < 4 && voices[i]->sameSwitches (*voices[j])) ++j;
        if (voices[i]->mode.on)
        {
            if (voices[i]->mode.classic) processGroup<true> (voices + i, j - i, n, x + i, sine + i);
            else processGroup<false> (voices + i, j - i, n, x + i, sine + i);
        }
        i = j;
    }
}

template <bool classic>
void FilterSection::processGroup (FilterSection* const* voices, int count, int n, float* const* x, const float* const* sine)
{
    static const float silence[2 * kMaxTick] {};
    float spare[2 * kMaxTick];
    float* audio[4];
    const float* mod[4];
    bool fm = false;
    alignas (16) float lanes[4] {};
    auto gather = [&] (auto&& read) { for (int v = 0; v < 4; ++v) lanes[v] = v < count ? read (*voices[v]) : 0.0f; return F4::load (lanes); };
    for (int v = 0; v < 4; ++v)
    {
        audio[v] = v < count ? x[v] : spare;
        mod[v] = v < count && voices[v]->fmActive ? sine[v] : silence;
        fm |= v < count && voices[v]->fmActive;
    }

    const auto& mode = voices[0]->mode;
    F4 now[kNumValues], step[kNumValues];
    size_t moving[kNumValues], numMoving = 0;           // em geral, quase todos os valores estao parados
    for (size_t i = 0; i < (size_t) kNumValues; ++i)
    {
        now[i] = gather ([i] (const FilterSection& f) { return f.cur[i]; });
        step[i] = gather ([i] (const FilterSection& f) { return f.delta[i]; });
        if (lanes[0] != 0.0f || lanes[1] != 0.0f || lanes[2] != 0.0f || lanes[3] != 0.0f) moving[numMoving++] = i;
    }
    Filter1 f1;
    Filter2 f2;
    f1.s1 = gather ([] (const FilterSection& f) { return f.state[0]; });
    f1.s2 = gather ([] (const FilterSection& f) { return f.state[1]; });
    for (size_t i = 0; i < 4; ++i) f2.s[i] = gather ([i] (const FilterSection& f) { return f.state[i + 2]; });
    ResonanceEq shape[2];
    bool shaped[2] {};
    static const ResonanceEq::Values resting = [] { ResonanceEq::Values v {}; ResonanceEq::silence (v); return v; }();
    for (size_t f : { 0u, 1u })
    {
        for (int v = 0; v < count; ++v) shaped[f] |= voices[v]->eq[f].active;
        if (! shaped[f]) continue;
        // a voz sem realce passa sem mudar: ganho 1 e memoria parada em zero
        for (size_t i = 0; i < (size_t) ResonanceEq::kNumValues; ++i)
        {
            shape[f].now[i] = gather ([f, i] (const FilterSection& s) { return s.eq[f].active ? s.eq[f].cur[i] : resting[i]; });
            shape[f].step[i] = gather ([f, i] (const FilterSection& s) { return s.eq[f].active ? s.eq[f].delta[i] : 0.0f; });
        }
        for (size_t i = 0; i < 6; ++i) shape[f].s[i] = gather ([f, i] (const FilterSection& s) { return s.eq[f].state[i]; });
    }
    const F4 useFm = gather ([] (const FilterSection& f) { return f.fmActive ? 1.0f : 0.0f; });
    const F4 invRate = gather ([] (const FilterSection& f) { return f.invRate; });

    const F4 lowest = F4 (ResonanceEq::kLowest) * invRate, range = F4 (ResonanceEq::kHighest - ResonanceEq::kLowest) * invRate;
    const bool atEnd[2] { voices[0]->atEnd (0), voices[0]->atEnd (1) };
    auto shapeOf = [&] (int f, bool end, F4 x) { return shaped[f] && atEnd[f] == end ? shape[f].process (x, lowest, range) : x; };

    auto overdrive = [&now] (F4 v)
    {
        const F4 x = now[Drive] * v;
        F4 y = Overdrive::saturate (x);
        if constexpr (classic) y += now[Hard] * (Overdrive::knee (x) - y);
        return y * now[Saturated] + now[Clean] * v;
    };
    auto read = [] (const float* const* from, int i, F4 (&to)[4])
    {
        for (size_t v = 0; v < 4; ++v) to[v] = F4::load (from[v] + i);
        transpose (to[0], to[1], to[2], to[3]);
    };

    // De quatro em quatro amostras, ja com uma faixa por voz; um trecho que nao e multiplo de quatro passa por uma copia.
    float tail[4][4], tailMod[4][4] {};
    for (int i = 0; i < n; i += 4)
    {
        const int length = std::min (4, n - i);
        float* at[4];
        const float* atMod[4];
        for (size_t v = 0; v < 4; ++v)
        {
            at[v] = audio[v] + i;
            atMod[v] = mod[v] + i;
            if (length < 4)
            {
                for (int s = 0; s < 4; ++s) { tail[v][s] = s < length ? at[v][s] : 0.0f; tailMod[v][s] = s < length ? atMod[v][s] : 0.0f; }
                at[v] = tail[v];
                atMod[v] = tailMod[v];
            }
        }
        F4 in[4], sn[4];
        read (at, 0, in);
        if (fm) read (atMod, 0, sn);

        for (size_t s = 0; s < (size_t) length; ++s)
        {
            for (size_t p = 0; p < numMoving; ++p) now[moving[p]] += step[moving[p]];
            F4 g2 = now[G2];
            if (fm)      // a senoide pura do oscilador 1 desloca o corte do filtro 2 em ate +-5 oitavas
                g2 = whereAbove (useFm, 0.5f, warp (now[Cut2] + F4 (0.5f) * now[Fm] * sn[s], invRate, F4 (0.47f)), g2);

            const FilterCharacter c1 { now[Error1], now[Air1] }, c2 { now[Error2], now[Air2] };
            const F4 dry = in[s], blend = now[Blend];
            if (mode.series)
            {
                // Um overdrive entre os filtros. Blend positivo contorna o filtro 1; negativo acrescenta um overdrive
                // antes do filtro 1 e contorna o filtro 2.
                const F4 around1 = upper (blend, 0.0f), around2 = upper (F4() - blend, 0.0f);
                const F4 a = shapeOf (0, false, f1.process<classic> (dry + around2 * (overdrive (dry) - dry), now[G1], now[K1], mode.mode1, c1));
                const F4 b = shapeOf (1, false, f2.process<classic> (overdrive (a + around1 * (dry - a)), g2, now[K2], now[Input], mode.slope2, c2));
                in[s] = shapeOf (1, true, shapeOf (0, true, b + around2 * (a - b)));
            }
            else
            {
                const F4 d = overdrive (dry);
                const F4 a = shapeOf (0, false, f1.process<classic> (d, now[G1], now[K1], mode.mode1, c1));
                const F4 b = shapeOf (1, false, f2.process<classic> (d, g2, now[K2], now[Input], mode.slope2, c2));
                // -1 = so filtro 1, +1 = so filtro 2; no meio, os dois com ganho 1 (e o que iguala o volume dos presets reais)
                in[s] = a * lower (F4 (1.0f) - blend, 1.0f) + b * lower (F4 (1.0f) + blend, 1.0f);
            }
        }

        transpose (in[0], in[1], in[2], in[3]);
        for (size_t v = 0; v < 4; ++v)
        {
            in[v].store (at[v]);
            if (length < 4) for (int s = 0; s < length; ++s) audio[v][i + s] = tail[v][s];
        }
    }

    auto scatter = [&] (F4 value, auto&& write) { value.store (lanes); for (int v = 0; v < count; ++v) write (*voices[v], lanes[v]); };
    for (size_t i = 0; i < (size_t) kNumValues; ++i) scatter (now[i], [i] (FilterSection& f, float v) { f.cur[i] = v; });
    scatter (f1.s1, [] (FilterSection& f, float v) { f.state[0] = v; });
    scatter (f1.s2, [] (FilterSection& f, float v) { f.state[1] = v; });
    for (size_t i = 0; i < 4; ++i) scatter (f2.s[i], [i] (FilterSection& f, float v) { f.state[i + 2] = v; });
    for (size_t f : { 0u, 1u })
    {
        if (! shaped[f]) continue;
        for (size_t i = 0; i < (size_t) ResonanceEq::kNumValues; ++i) scatter (shape[f].now[i], [f, i] (FilterSection& s, float v) { if (s.eq[f].active) s.eq[f].cur[i] = v; });
        for (size_t i = 0; i < 6; ++i) scatter (shape[f].s[i], [f, i] (FilterSection& s, float v) { if (s.eq[f].active) s.eq[f].state[i] = v; });
    }
}

} // namespace es3
