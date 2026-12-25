// Descontinuidades com banda limitada (BLEP) e controle do aliasing.
//
// O controle de aliasing percorre quatro tipos de borda, misturados sem degraus:
//   0%    a mais limpa que o ES3 sabe fazer: correcao de 32 pontos, dobras abaixo de -100 dB na faixa audivel;
//   30%   a borda do ES2 atual, medida nas formas de onda que o proprio ES2 gera (veja docs/OSCILADORES.md);
//   40%   padrao, a meio caminho entre a de cima e a de baixo (ate a 1.5.4, o padrao era 50%);
//   50%   correcao de dois pontos com 40% da forca, mais aspera, perto do Logic Platinum 5.5;
//   65%   nenhuma correcao;
//   100%  as dobras ficam mais fortes do que em um oscilador sem correcao.
//
// Um oscilador sem correcao tambem cria componentes abaixo da nota, um ronco grave que muda a cada tecla. Por isso a
// saida e sempre a onda bem corrigida mais o erro que a falta de correcao causaria, e a parte desse erro que fica abaixo
// da nota e atenuada: sobram os agudos asperos, com os graves falsos bem discretos. Nenhum ruido e acrescentado.
//
// A senoide nao tem bordas. Nela, o mesmo controle mistura a leitura grosseira de uma tabela curta, como nos primeiros
// sintetizadores digitais: aparecem harmonicos agudos que dobram para dentro da faixa audivel (veja digitalSine).
#pragma once

#include <array>

#include "Simd.h"

namespace es3
{

// Degrau e rampa residuais (ideal menos corrigido) de cada tipo de borda, para a distancia u >= 0 em amostras.
struct BlepTables
{
    static constexpr int kDivisions = 512;                  // subdivisoes por amostra
    static constexpr int kCleanReach = 16, kMeasuredReach = 4;
    std::array<float, (size_t) (kCleanReach * kDivisions + 2)> cleanStep {}, cleanRamp {};
    std::array<float, (size_t) (kMeasuredReach * kDivisions + 2)> measuredStep {}, measuredRamp {};

    static const BlepTables& get();                         // construidas na primeira chamada, fora do thread de audio

private:
    BlepTables();
};

class BlepKernel
{
public:
    BlepKernel() : tables (&BlepTables::get()) { setAliasing (0.5f); }

    void setAliasing (float amount01);

    float clean() const    { return gClean; }               // parcela de cada correcao
    float measured() const { return gMeasured; }
    float simple() const   { return gSimple; }              // dois pontos; negativa acima de 65%
    float missing() const  { return gMissing; }             // o que falta para a correcao completa
    float digital() const  { return gDigital; }             // parcela da leitura em degraus da senoide

private:
    friend class BlepRing;
    template <size_t N> static float look (const std::array<float, N>& t, float u)
    {
        const float x = u * (float) BlepTables::kDivisions;
        const int i = (int) x;
        return t[(size_t) i] + (t[(size_t) i + 1] - t[(size_t) i]) * (x - (float) i);
    }

    const BlepTables* tables;
    float gClean = 0.0f, gMeasured = 0.0f, gSimple = 0.4f, gMissing = 0.6f;
    float gBase = 1.0f;                                     // parte da onda base que usa a correcao de dois pontos
    float gDigital = 0.45f;
};

// Fila circular que acumula as amostras e as correcoes. A saida tem atraso fixo de kDelay amostras, igual para
// todas as bordas; os osciladores que nao usam a fila (senoide, Digiwaves) sao lidos com o mesmo atraso.
//
// Uso, por trecho de ate kMaxTick amostras: escreva todas as amostras do trecho (s = 0, 1, 2...) e depois
// retire-as com read(). Nenhuma correcao alcanca uma amostra que ja saiu.
class BlepRing
{
public:
    static constexpr int kDelay = BlepTables::kCleanReach;

    void clear()
    {
        b.fill (0.0f); extra.fill (0.0f);
        pos = 0;
        slow = passed = F4();
        busy = false;
    }

    void add (int s, float v) { b[at (s + kDelay)] += v; }

    // Preenche o passado ao trocar de forma de onda: "ago" amostras antes da proxima (1 .. kDelay).
    void setPast (int ago, float v) { b[at (kDelay - ago)] = v; }

    // Degrau de altura h na fracao t (0..1) entre a amostra s e a seguinte.
    void step (const BlepKernel& k, float h, int s, float t) { stepFrom (k, h, t, s + kDelay); }

    // Degrau exatamente na amostra s (que ja contem o valor novo).
    void stepNow (const BlepKernel& k, float h, int s) { stepFrom (k, h, 1.0f, s + kDelay - 1); }

    // Mudanca de inclinacao (por amostra) na fracao t depois da amostra s.
    void ramp (const BlepKernel& k, float ds, int s, float t)
    {
        const float u = 1.0f - t, before = ds * u * u * u * (1.0f / 6.0f), after = ds * t * t * t * (1.0f / 6.0f);
        simple (k, s + kDelay, before, after);
        if (k.gMeasured > 0.0f) spread<BlepTables::kMeasuredReach> (k.tables->measuredRamp, k.gMeasured * ds, t, s + kDelay, 1.0f);
        if (k.gClean > 0.0f) spread<BlepTables::kCleanReach> (k.tables->cleanRamp, k.gClean * ds, t, s + kDelay, 1.0f);
    }

    // Parte dos graves falsos que fica: 9 dB abaixo do que um oscilador sem correcao cria (e do que a versao 1.0.0 tinha).
    static constexpr float kLows = 0.35f;

    // Retira n amostras. O erro da correcao passa por quatro passa-altas em serie; para o processador calcula-los ao
    // mesmo tempo, cada um trabalha uma amostra adiante do seguinte (o erro ja esta pronto com antecedencia).
    void read (float* out, int n, float highPass)
    {
        if (! busy)
        {
            for (int i = 0; i < n; ++i) { out[i] = b[(size_t) pos]; b[(size_t) pos] = 0.0f; pos = (pos + 1) & kMask; }
            return;
        }
        F4 s = slow, p = passed;
        const F4 k (highPass);
        for (int i = 0; i < n; ++i)
        {
            const F4 x = shiftIn (extra[at (3)], p);
            s += (x - s) * k;
            p = x - s;
            const float high = lastOf (p);
            out[i] = b[(size_t) pos] + high + kLows * (extra[(size_t) pos] - high);
            b[(size_t) pos] = extra[(size_t) pos] = 0.0f;
            pos = (pos + 1) & kMask;
        }
        slow = s;
        passed = p;
    }

    // Uma vez por passo de controle (nunca no meio de um, para o resultado nao depender do bloco do host): sem erro novo
    // e com o passa-altas ja vazio, ele deixa de ser calculado.
    void rest()
    {
        if (! busy || ++quiet <= 8) return;
        float left[4];
        slow.store (left);
        if (std::fabs (left[0]) + std::fabs (left[1]) + std::fabs (left[2]) + std::fabs (left[3]) >= 1.0e-6f) return;
        slow = passed = F4();
        busy = false;
    }

    // Uma vez e meia a nota: -20 dB na propria nota e -40 dB uma oitava abaixo dela.
    static float highPassFor (float cyclesPerSample) { const float x = 3.0f * kPiF * cyclesPerSample; return x / (1.0f + x); }

private:
    static constexpr int kSize = 64, kMask = kSize - 1;       // cabe um trecho, o atraso e o alcance
    static_assert (kSize >= kMaxTick + 2 * kDelay);
    size_t at (int offset) const { return (size_t) ((pos + offset) & kMask); }

    // Correcao de dois pontos (residuo antes e depois da borda): inteira na onda base; o que falta vira erro.
    void simple (const BlepKernel& k, int c, float before, float after)
    {
        const size_t i = at (c), j = at (c + 1);
        if (k.gBase > 0.0f) { b[i] += k.gBase * before; b[j] += k.gBase * after; }
        if (k.gMissing != 0.0f)
        {
            extra[i] -= k.gMissing * before; extra[j] -= k.gMissing * after;
            busy = true;
            quiet = 0;
        }
    }

    // Soma o residuo antes da borda e, com o sinal "after", depois dela.
    template <int reach, size_t N> void spread (const std::array<float, N>& table, float gain, float t, int c, float after)
    {
        for (int j = 0; j < reach; ++j)
        {
            b[at (c - j)]     += gain * BlepKernel::look (table, (float) j + t);
            b[at (c + 1 + j)] += gain * after * BlepKernel::look (table, (float) (j + 1) - t);
        }
    }

    void stepFrom (const BlepKernel& k, float h, float t, int c)
    {
        const float u = 1.0f - t;
        simple (k, c, 0.5f * h * u * u, -0.5f * h * t * t);
        if (k.gMeasured > 0.0f) spread<BlepTables::kMeasuredReach> (k.tables->measuredStep, k.gMeasured * h, t, c, -1.0f);
        if (k.gClean > 0.0f) spread<BlepTables::kCleanReach> (k.tables->cleanStep, k.gClean * h, t, c, -1.0f);
    }

    std::array<float, (size_t) kSize> b {}, extra {};         // onda corrigida e erro da correcao
    int pos = 0, quiet = 0;
    bool busy = false;                                        // ha erro a filtrar
    F4 slow, passed;                                          // os quatro passa-altas
};

} // namespace es3
