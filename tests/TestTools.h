// Ferramentas de medicao usadas pelos testes: renderizacao, espectro, frequencia.
#pragma once

#include <complex>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "dsp/Engine.h"

namespace es3::test
{

struct Audio
{
    std::vector<float> left, right;
    double fs = 48000.0;
    size_t size() const { return left.size(); }
};

// Patch limpo para medir: um oscilador, sem filtro, envelope retangular.
inline Patch plainPatch()
{
    Patch p;
    p.useOldMix();                      // o triangulo no canto do oscilador 1
    p[P::FltOn] = 0;
    p[P::Volume] = 0;
    p[P::Env3AtkMin] = p[P::Env3AtkMax] = 0;
    p[P::Env3Dec] = 1000; p[P::Env3Sus] = 1; p[P::Env3Rel] = 5; p[P::Env3Vel] = 0;
    p[P::OscStart] = (float) (int) OscStart::Soft;
    return p;
}

struct Session
{
    Engine engine;
    double fs;
    explicit Session (const Patch& p, double sampleRate = 48000.0) : fs (sampleRate)
    {
        engine.setPatch (p);
        engine.prepare (fs);
    }
    Audio render (double seconds, int block = 256)
    {
        Audio a;
        a.fs = fs;
        const int n = (int) std::lround (seconds * fs);
        a.left.resize ((size_t) n);
        a.right.resize ((size_t) n);
        for (int i = 0; i < n; i += block)
            engine.render (a.left.data() + i, a.right.data() + i, std::min (block, n - i));
        return a;
    }
};

inline Audio playNote (const Patch& p, int note, double seconds, double fs = 48000.0, float velocity = 1.0f)
{
    Session s (p, fs);
    s.engine.noteOn (note, velocity);
    return s.render (seconds);
}

// Toda analise passa por aqui: ler alem do fim da gravacao daria um numero qualquer, diferente em cada computador.
inline void checkRange (const std::vector<float>& x, size_t from, size_t count)
{
    if (count == 0 || from > x.size() || count > x.size() - from)
        throw std::out_of_range ("analise de " + std::to_string (count) + " amostras a partir de " + std::to_string (from)
                                 + " em uma gravacao de " + std::to_string (x.size()));
}

// Amplitude (pico) de uma componente em "hz", com janela de Blackman-Harris.
inline double toneAmplitude (const std::vector<float>& x, double fs, double hz, size_t from = 0, size_t count = 0)
{
    if (count == 0) count = x.size() - from;
    checkRange (x, from, count);
    double re = 0, im = 0, sum = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const double t = 2.0 * kPi * (double) i / (double) count;
        const double w = 0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t);
        const double ph = 2.0 * kPi * hz * (double) i / fs;
        re += w * x[from + i] * std::cos (ph);
        im -= w * x[from + i] * std::sin (ph);
        sum += w;
    }
    return 2.0 * std::sqrt (re * re + im * im) / sum;
}

inline double toDb (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

// O brilho das ondas do ES3, em dB: 2,2 vezes os agudos, com um polo em 9 kHz. As formas puras sao medidas descontando-o.
inline double sheen (double hz, double fs = 48000.0)
{
    const double c = 1.0 - std::exp (-2.0 * kPi * 9000.0 / fs);
    const auto low = c / (1.0 - (1.0 - c) * std::polar (1.0, -2.0 * kPi * hz / fs));
    return toDb (std::abs (1.0 + 1.2 * (1.0 - low)));
}

inline double rms (const std::vector<float>& x, size_t from = 0, size_t count = 0)
{
    if (count == 0) count = x.size() - from;
    checkRange (x, from, count);
    double s = 0;
    for (size_t i = from; i < from + count; ++i) s += (double) x[i] * x[i];
    return std::sqrt (s / (double) count);
}

inline double peak (const std::vector<float>& x, size_t from = 0, size_t count = 0)
{
    if (count == 0) count = x.size() - from;
    checkRange (x, from, count);
    double s = 0;
    for (size_t i = from; i < from + count; ++i) s = std::max (s, (double) std::fabs (x[i]));
    return s;
}

inline std::complex<double> toneVector (const std::vector<float>& x, double fs, double hz, size_t from, size_t count)
{
    checkRange (x, from, count);
    std::complex<double> sum = 0;
    for (size_t i = 0; i < count; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2.0 * kPi * (double) i / (double) count);
        sum += (w * x[from + i]) * std::polar (1.0, -2.0 * kPi * hz * (double) (from + i) / fs);
    }
    return sum;
}

// Frequencia exata perto de "guess", pela rotacao de fase entre duas janelas (alcance: +-fs / (2 * hop)).
inline double measureFrequency (const std::vector<float>& x, double fs, double guess, size_t from = 4800, size_t window = 16384, size_t hop = 1024)
{
    for (int pass = 0; pass < 3; ++pass)
    {
        const auto a = toneVector (x, fs, guess, from, window), b = toneVector (x, fs, guess, from + hop, window);
        guess += std::arg (b * std::conj (a)) * fs / (2.0 * kPi * (double) hop);
        hop *= 2;
    }
    return guess;
}

inline double cents (double measured, double expected) { return 1200.0 * std::log2 (measured / expected); }

inline bool allFinite (const std::vector<float>& x)
{
    for (float v : x) if (! std::isfinite (v)) return false;
    return true;
}

// FFT radix-2 simples (n potencia de 2); devolve o espectro de potencia com janela de Blackman-Harris.
inline std::vector<double> powerSpectrum (const std::vector<float>& x, size_t from, size_t n)
{
    checkRange (x, from, n);
    std::vector<std::complex<double>> a (n);
    for (size_t i = 0; i < n; ++i)
    {
        const double t = 2.0 * kPi * (double) i / (double) n;
        a[i] = (0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t)) * x[from + i];
    }
    for (size_t i = 1, j = 0; i < n; ++i)
    {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1)
    {
        const std::complex<double> wl = std::polar (1.0, -2.0 * kPi / (double) len);
        for (size_t i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0);
            for (size_t k = 0; k < len / 2; ++k)
            {
                const auto u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v;
                w *= wl;
            }
        }
    }
    std::vector<double> out (n / 2);
    for (size_t i = 0; i < out.size(); ++i) out[i] = std::norm (a[i]);
    return out;
}

// Energia fora dos harmonicos de f0 (aliasing e ruido) abaixo de maxHz, em dB relativos a parte harmonica.
inline double inharmonicDb (const std::vector<float>& x, double fs, double f0, size_t from, size_t n, double maxHz = 18000.0)
{
    const auto s = powerSpectrum (x, from, n);
    double harmonic = 0, other = 0;
    const double bin = fs / (double) n;
    for (size_t i = 4; i < s.size(); ++i)
    {
        const double f = (double) i * bin, k = std::max (1.0, std::round (f / f0));
        if (std::fabs (f - k * f0) < 5.0 * bin) harmonic += s[i];
        else if (f < maxHz) other += s[i];
    }
    return 10.0 * std::log10 (std::max (other, 1e-30) / std::max (harmonic, 1e-30));
}

} // namespace es3::test
