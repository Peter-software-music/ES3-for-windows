// Os tres osciladores de uma voz, com sync, modulacao em anel, FM e ruido.
#pragma once

#include "BandLimited.h"
#include "BasicWaves.h"
#include "Halfband.h"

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
    float digi[kNumOscs] {};                    // posicao no banco de Digiwaves, a partir de 0
    float morph[kNumOscs] {};                   // 0 = transicao suave entre Digiwaves, 1 = transicao brusca
    float noiseColour = 0.0f;                   // -1 passa-baixas ("vermelho") .. 0 branco .. +1 passa-altas ("azul")
    float layer[kNumLayers] {};                 // camadas do oscilador 1: triangulo, serra, quadrada e as duas oitavas abaixo
    bool bright = false;                        // realce de agudos das ondas do ES3 (carater classico)
    float level[kNumOscs] {};                   // niveis ja com o triangulo de mistura
};

struct WaveTables
{
    std::array<const DigiwaveBank*, (size_t) kNumOscs> digi {};     // cada oscilador pode usar um banco de Digiwaves
    const BasicWaves* basic = nullptr;                              // ondas basicas importadas; vazio = as do ES3
};

class OscillatorBank
{
public:
    enum class Wave { Off, Digi, Triangle, Saw, Pulse, Sine, SyncSaw, SyncPulse, Ring, Noise, Layers };

    // Interpreta o botao de forma de onda.
    static Wave waveFor (int osc, float waveParam);

    // Destino do audio. No modo HQ o oscilador 1 em senoide/FM e gerado no dobro da taxa, separado dos outros.
    struct Output
    {
        float* mix = nullptr;           // n amostras: soma dos osciladores
        float* sine = nullptr;          // senoide pura na frequencia do oscilador 1 (2n amostras em HQ); nullptr = ninguem usa
        float* twice = nullptr;         // HQ: 2n amostras do oscilador 1 em senoide/FM; nullptr = taxa normal
    };

    void prepare (std::uint32_t seed);
    void setWave (int osc, Wave);

    // Fases no inicio da nota. Em "free" cada oscilador comeca em um ponto aleatorio; em "soft", no
    // cruzamento por zero; em "hard", no ponto mais alto da forma.
    void start (OscStart mode, const OscTargets&, Random&, const BlepKernel&, const WaveTables&, bool twice);

    // Mesma coisa com a voz soando (modo Mono): o salto de fase recebe correcao de banda limitada.
    void restart (OscStart mode, const OscTargets&, Random&, const BlepKernel&, const WaveTables&);

    // Define os valores a atingir ao fim das proximas "length" amostras. A geracao pode ser dividida em
    // varios trechos sem alterar o resultado, seja qual for o tamanho do bloco do host.
    void setTargets (const OscTargets&, int length, float digiLimit, double sampleRate);

    void process (const BlepKernel&, const WaveTables&, int n, const Output&);

private:
    struct Osc
    {
        Wave wave = Wave::Off;
        double phase = 0.0;             // fase do que entra na fila; a saida esta kDelay amostras atras
        bool high = true;               // estado do pulso, para corrigir mudancas de largura
        BlepRing ring;
        float highPass = 0.0f;          // tira os graves falsos do aliasing (veja BandLimited.h)
        float out = 0.0f;               // ultima amostra de saida
        bool jumped = false;            // a onda mudou de repente: a diferenca some em kDelay amostras
        float jump = 0.0f;
        float body = 0.0f;              // graves da onda, para o realce de agudos
        bool bodyFresh = true;
        int cycle = 0;                  // camadas: ciclos contados de 4 em 4, para as oitavas abaixo
        int jumpLeft = 0;
        int basic = -1;                 // onda importada que substitui esta (BasicWave); -1 = nenhuma
        float share = 0.0f;             // parcela dela; diminui quando a largura do pulso se afasta da do arquivo
    };

    static bool usesRing (Wave w) { return w != Wave::Off && w != Wave::Digi && w != Wave::Sine && w != Wave::Noise; }
    double startPhase (OscStart, int index, const OscTargets&, Random&, const WaveTables&) const;
    float shapeAt (const Osc&, int index, double phase, const OscTargets&) const;       // a forma do ES3
    float valueAt (const Osc&, int index, double phase, const OscTargets&) const;       // com a onda importada, se houver
    void findBasic (int index, const OscTargets&);
    bool replaced (int index) const { return tables.basic != nullptr && osc_[(size_t) index].basic >= 0; }
    float imported (int index, double phase) const      // o que a onda importada acrescenta a do ES3 (so vale com replaced())
    {
        const auto& o = osc_[(size_t) index];
        return o.share * tables.basic->difference ((BasicWave) o.basic, basicMip[index], phase);
    }
    static void advanceSaw (Osc&, const BlepKernel&, double inc, int s, double t0, double t1);
    static void advancePulse (Osc&, const BlepKernel&, double inc, double width, int s, double t0, double t1);
    static void advanceTriangle (Osc&, const BlepKernel&, double inc, int s);
    static void advanceLayers (Osc&, const BlepKernel&, const float* gains, double inc, int s);
    float layersAt (const Osc&, double phase, const float* gains) const;
    void brighten (Osc&, int index, float* out, int n) const;
    static void smoothJump (Osc&, float* out, int n);
    void setHighPass();

    void pulse (Osc&, int index, const BlepKernel&, double inc, int s, double restart, bool other);
    void runMaster (const BlepKernel&, int n, float* out, double* heard, double* wrapAt);
    void runSlave (int index, const BlepKernel&, int n, float* out, const double* wrapAt);
    void runSine (const BlepKernel&, int n, const double* heard, float* carrier, float* modulator, float* twice, float* rough);
    float digiwave (int index, double phase, float position, float digital) const;

    // valor de um parametro na amostra s do trecho; nao acumula, para nao depender de como o trecho foi dividido
    template <typename T> T now (T from, T step, int s) const { return from + step * (T) (position + s + 1); }

    std::array<Osc, (size_t) kNumOscs> osc_;
    WaveTables tables;                  // as desta chamada: quem chama pode troca-las entre um trecho e outro
    OscTargets cur, goal, delta;        // inicio, fim e passo do trecho atual
    int position = 0;                   // amostras ja geradas desde setTargets()
    double lag = (double) BlepRing::kDelay;   // atraso da saida em relacao as fases, em amostras
    int mip[kNumOscs] {}, basicMip[kNumOscs] {};
    double steps[kNumOscs] { 64.0, 64.0, 64.0 };        // pontos da tabela curta da senoide (veja sineSteps)
    double stepSize[kNumOscs] { 1.0 / 64.0, 1.0 / 64.0, 1.0 / 64.0 };
    float brightCoef = 0.0f;
    float noiseCoef = 0.0f;
    bool coloured = false;
    double fmOffset = 0.0;              // diferenca acumulada entre a fase modulada e a fase pura do oscilador 1
    float lastModulator = 0.0f;
    float noiseLow = 0.0f;
    Random noiseRng;
};

float fastSine (double phase);          // sen(2*pi*fase) por tabela interpolada (erro < 2e-6)

// Quantos pontos tem a tabela curta que da o aliasing da senoide. Os harmonicos que ela cria sao vizinhos dos multiplos
// de "pontos"; nas notas graves a tabela cresce, para que eles so aparecam dobrados, como nas outras ondas.
double sineSteps (double cyclesPerSample);

} // namespace es3
