// Quatro valores calculados ao mesmo tempo: os filtros processam quatro vozes de uma vez, uma por faixa.
// SSE2 existe em todo processador x64. Em outras arquiteturas as mesmas contas saem de um laco comum.
#pragma once

#include "MathUtils.h"

#if defined (_M_X64) || defined (__SSE2__)
 #include <emmintrin.h>
 #define ES3_SSE2 1
#else
 #define ES3_SSE2 0
#endif

namespace es3
{

#if ES3_SSE2

struct F4
{
    __m128 v;
    ES3_INLINE F4() : v (_mm_setzero_ps()) {}
    ES3_INLINE F4 (__m128 x) : v (x) {}
    ES3_INLINE F4 (float x) : v (_mm_set1_ps (x)) {}
    static ES3_INLINE F4 load (const float* p)  { return _mm_loadu_ps (p); }
    ES3_INLINE void store (float* p) const      { _mm_storeu_ps (p, v); }

    friend ES3_INLINE F4 operator+ (F4 a, F4 b) { return _mm_add_ps (a.v, b.v); }
    friend ES3_INLINE F4 operator- (F4 a, F4 b) { return _mm_sub_ps (a.v, b.v); }
    friend ES3_INLINE F4 operator* (F4 a, F4 b) { return _mm_mul_ps (a.v, b.v); }
    friend ES3_INLINE F4 operator/ (F4 a, F4 b) { return _mm_div_ps (a.v, b.v); }
    ES3_INLINE F4& operator+= (F4 b)            { v = _mm_add_ps (v, b.v); return *this; }
};

ES3_INLINE F4 lower (F4 a, F4 b)         { return _mm_min_ps (a.v, b.v); }
ES3_INLINE F4 upper (F4 a, F4 b)         { return _mm_max_ps (a.v, b.v); }
ES3_INLINE F4 whereAbove (F4 a, F4 limit, F4 yes, F4 no)                    // a > limit ? yes : no, em cada faixa
{
    const __m128 m = _mm_cmpgt_ps (a.v, limit.v);
    return _mm_or_ps (_mm_and_ps (m, yes.v), _mm_andnot_ps (m, no.v));
}
ES3_INLINE void transpose (F4& a, F4& b, F4& c, F4& d) { _MM_TRANSPOSE4_PS (a.v, b.v, c.v, d.v); }
ES3_INLINE F4 shiftIn (float first, F4 a)               // { first, a0, a1, a2 }
{
    return _mm_move_ss (_mm_shuffle_ps (a.v, a.v, _MM_SHUFFLE (2, 1, 0, 0)), _mm_set_ss (first));
}
ES3_INLINE float lastOf (F4 a)           { return _mm_cvtss_f32 (_mm_shuffle_ps (a.v, a.v, _MM_SHUFFLE (3, 3, 3, 3))); }

// 2^x, com a mesma aproximacao de fastExp2 (float)
ES3_INLINE F4 fastExp2 (F4 x)
{
    x = lower (upper (x, -126.0f), 126.0f);
    const __m128i cut = _mm_cvttps_epi32 (x.v);                         // arredonda para zero...
    const __m128 back = _mm_cvtepi32_ps (cut);
    const __m128i whole = _mm_add_epi32 (cut, _mm_castps_si128 (_mm_cmplt_ps (x.v, back)));      // ... e desce 1 nos negativos
    const F4 f = _mm_sub_ps (x.v, _mm_cvtepi32_ps (whole));
    const F4 p = F4 (1.0f) + f * (F4 (0.69314718f) + f * (F4 (0.24022651f) + f * (F4 (0.05550411f) + f * (F4 (0.00961813f) + f * F4 (0.00133336f)))));
    return _mm_mul_ps (p.v, _mm_castsi128_ps (_mm_slli_epi32 (_mm_add_epi32 (whole, _mm_set1_epi32 (127)), 23)));
}

#else

struct F4
{
    float v[4];
    ES3_INLINE F4() : v { 0.0f, 0.0f, 0.0f, 0.0f } {}
    ES3_INLINE F4 (float x) : v { x, x, x, x } {}
    static ES3_INLINE F4 load (const float* p)  { F4 r; for (int i = 0; i < 4; ++i) r.v[i] = p[i]; return r; }
    ES3_INLINE void store (float* p) const      { for (int i = 0; i < 4; ++i) p[i] = v[i]; }
    template <typename Op> static F4 each (F4 a, F4 b, Op op) { for (int i = 0; i < 4; ++i) a.v[i] = op (a.v[i], b.v[i]); return a; }

    friend ES3_INLINE F4 operator+ (F4 a, F4 b) { return each (a, b, [] (float x, float y) { return x + y; }); }
    friend ES3_INLINE F4 operator- (F4 a, F4 b) { return each (a, b, [] (float x, float y) { return x - y; }); }
    friend ES3_INLINE F4 operator* (F4 a, F4 b) { return each (a, b, [] (float x, float y) { return x * y; }); }
    friend ES3_INLINE F4 operator/ (F4 a, F4 b) { return each (a, b, [] (float x, float y) { return x / y; }); }
    ES3_INLINE F4& operator+= (F4 b)            { return *this = *this + b; }
};

ES3_INLINE F4 lower (F4 a, F4 b)         { return F4::each (a, b, [] (float x, float y) { return x < y ? x : y; }); }
ES3_INLINE F4 upper (F4 a, F4 b)         { return F4::each (a, b, [] (float x, float y) { return x > y ? x : y; }); }
ES3_INLINE F4 whereAbove (F4 a, F4 limit, F4 yes, F4 no) { for (int i = 0; i < 4; ++i) no.v[i] = a.v[i] > limit.v[i] ? yes.v[i] : no.v[i]; return no; }
ES3_INLINE void transpose (F4& a, F4& b, F4& c, F4& d)
{
    F4* row[4] { &a, &b, &c, &d };
    for (int i = 0; i < 4; ++i) for (int j = i + 1; j < 4; ++j) std::swap (row[i]->v[j], row[j]->v[i]);
}
ES3_INLINE F4 shiftIn (float first, F4 a) { for (int i = 3; i > 0; --i) a.v[i] = a.v[i - 1]; a.v[0] = first; return a; }
ES3_INLINE float lastOf (F4 a)           { return a.v[3]; }
ES3_INLINE F4 fastExp2 (F4 x) { for (auto& f : x.v) f = fastExp2 (f); return x; }

#endif

ES3_INLINE F4 fastTanh (F4 x)
{
    x = lower (upper (x, -3.0f), 3.0f);
    const F4 x2 = x * x;
    return x * (F4 (27.0f) + x2) / (F4 (27.0f) + F4 (9.0f) * x2);
}

ES3_INLINE F4 fastTan (F4 x)
{
    const F4 x2 = x * x;
    return x * (F4 (945.0f) + x2 * (F4 (-105.0f) + x2)) / (F4 (945.0f) + x2 * (F4 (-420.0f) + F4 (15.0f) * x2));
}

// Numeros minusculos ("desnormais") deixam o processador ate cem vezes mais lento; aqui eles viram zero.
// O estado anterior e devolvido ao programa hospedeiro no fim.
class NoDenormals
{
public:
#if ES3_SSE2
    NoDenormals() : before (_mm_getcsr()) { _mm_setcsr (before | 0x8040u); }
    ~NoDenormals() { _mm_setcsr (before); }
private:
    unsigned before;
#else
    NoDenormals() {}
#endif
    NoDenormals (const NoDenormals&) = delete;
    NoDenormals& operator= (const NoDenormals&) = delete;
};

} // namespace es3
