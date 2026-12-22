// Os tres osciladores de uma voz, com sync, modulacao em anel, FM e ruido.
#pragma once

#include "BandLimited.h"
#include "Digiwaves.h"

namespace es3
{

// Relacao de fase comum a todas as formas (fase p de 0 a 1):
//   senoide = sen(2*pi*p); triangulo em fase com a senoide; dente de serra = 1 - 2p (sobe de repente e desce,
//   como nas gravacoes de referencia); quadrada/pulso = alto enquanto p < largura.
struct OscTargets
{
    double inc[kNumOscs] {};                    // ciclos por amostra
    float width[kNumOscs] { 0.5f, 0.5f, 0.5f }; // largura do pulso
    float fmDepth = 0.0f;                       // FM linear do oscilador 1 pelo 2
    float digi[kNumOscs] {};                    // posicao na lista de Digiwaves, 0..99
    float morph[kNumOscs] {};                   // 0 = transicao suave entre Digiwaves, 1 = transicao brusca
    float noiseColour = 0.0f;                   // -1 passa-baixas ("vermelho") .. 0 branco .. +1 passa-altas ("azul")
    float level[kNumOscs] {};                   // niveis ja com o triangulo de mistura
};

class OscillatorBank
{
public:
    enum class Wave { Off, Digi, Triangle, Saw, Pulse, Sine, SyncSaw, SyncPulse, Ring, Noise };

    // Interpreta o botao de forma de onda.
    static Wave waveFor (int osc, float waveParam);

    void prepare (std::uint32_t seed);
    void setWave (int osc, Wave w) { osc_[(size_t) osc].wave = w; }

    // Fases no inicio da nota. Em "free" cada oscilador comeca em um ponto aleatorio; em "soft", no
    // cruzamento por zero; em "hard", no ponto mais alto da forma.
    void start (OscStart mode, const OscTargets&, Random&);

    // Mesma coisa com a voz soando (modo Mono): o salto de fase recebe correcao de banda limitada.
    void restart (OscStart mode, const OscTargets&, Random&, const BlepKernel&);
    void snapTo (const OscTargets& t) { cur = goal = t; }

    // Define os valores a atingir ao fim das proximas "length" amostras. A geracao pode ser dividida em
    // varios trechos sem alterar o resultado, seja qual for o tamanho do bloco do host.
    void setTargets (const OscTargets&, int length, float digiLimit, double sampleRate);

    // mix = soma dos osciladores; sine = senoide pura na frequencia do oscilador 1.
    void process (const BlepKernel&, const DigiwaveBank&, int n, float* mix, float* sine);

private:
    struct Osc
    {
        Wave wave = Wave::Off;
        double phase = 0.0;
        bool high = true;               // estado do pulso, para corrigir mudancas de largura
        BlepRing ring;
        float out = 0.0f;
    };

    double startPhase (OscStart, int index, const OscTargets&, Random&) const;
    static float valueAt (const Osc&, int index, double phase, const OscTargets&);
    static void advanceSaw (Osc&, const BlepKernel&, double inc, double t0, double t1);
    static void advancePulse (Osc&, const BlepKernel&, double inc, double width, double t0, double t1);
    static void advanceTriangle (Osc&, const BlepKernel&, double inc);

    std::array<Osc, (size_t) kNumOscs> osc_;
    OscTargets cur, goal, delta;
    int mip[kNumOscs] {};
    float noiseCoef = 0.0f;
    bool coloured = false;
    double fmOffset = 0.0;              // diferenca acumulada entre a fase modulada e a fase pura do oscilador 1
    float noiseLow = 0.0f;
    BlepRing pureSine;                  // atrasa a senoide pura junto com os osciladores
    Random noiseRng;
};

float fastSine (double phase);          // sen(2*pi*fase) por tabela interpolada (erro < 2e-6)

} // namespace es3
