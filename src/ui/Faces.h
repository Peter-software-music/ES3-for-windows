// Paineis alternativos, movidos pelas tabelas de presets/Family.h: cada controle le e escreve os parametros do ES3.
// O que nao se move fica em uma imagem guardada; por cima vao os ponteiros, os cursores e as luzes.
// Ha dois desenhos: o da skin moderna, feito aqui, e o das skins classica e escura (Replicas.cpp). O mouse e o mesmo.
#pragma once

#include "Background.h"
#include "Controls.h"
#include "presets/Family.h"

namespace ui
{

// Um controle na tela: onde ele fica e por onde ele anda.
struct FaceSpot
{
    enum class Kind { Knob, Slider, Fader, Span, Arc, List, Row, Screen, Lamp, Random };
    struct Key { juce::Path shape; Point centre; };         // onde o clique vale e onde vai o nome
    Kind kind;
    const es3::FamilyControl* control = nullptr;
    const es3::FamilyControl* second = nullptr;             // Span e Arc: o outro cursor
    Rect area;                                              // do botao, do curso ou de todas as teclas juntas
    String caption {};
    bool pictures = false;                                  // formas de onda no lugar dos nomes
    Rect way {};                                            // trilhos: o caminho do cursor
    Point centre {};                                        // botoes e arcos: o ponteiro vai de um angulo ao outro
    float radius = 0.0f, from = -135.0f, to = 135.0f;
    std::vector<Key> keys {};

    float angle (float place) const                         { return from + (to - from) * place; }
    int keyOf (float value) const;                          // a tecla acesa; as teclas dividem a faixa do controle em partes iguais
    float valueOf (int key) const;
};

// Onde um valor fica no curso do controle, de 0 a 1, e onde fica o zero dele
float placeOf (const es3::FamilyControl&, float value);
float centreOf (const es3::FamilyControl&);

class FacePanel final : public juce::Component
{
public:
    explicit FacePanel (Services&);

    void show (es3::Synth);                                 // Es3 esconde
    es3::Synth shown() const                                { return isVisible() ? synth : es3::Synth::Es3; }
    void refresh();                                         // chamada pelo relogio do painel
    void redraw();                                          // a skin ou o tamanho mudou

    using Spot = FaceSpot;
    using Kind = FaceSpot::Kind;
    const std::vector<Spot>& spots() const                  { return list; }

    void paintOverChildren (Graphics&) override;
    void resized() override                                 { backdrop.setBounds (getLocalBounds()); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    struct Style { Colour high, low, well, ink, soft, lit, knob, edge; };
    Style style() const;
    void arrange();
    void paintBackdrop (Graphics&);
    void paintStill (Graphics&, const Spot&, const Style&);
    void paintMoving (Graphics&, const Spot&, const Style&);

    int spotAt (Point) const;
    float value (const es3::FamilyControl&) const;
    void change (const es3::FamilyControl&, float value);
    void begin (const es3::FamilyControl&);
    void end();
    void once (const es3::FamilyControl&, float value);
    void tell (const Spot&, const es3::FamilyControl&);
    void menu (const Spot&, const es3::FamilyControl&);
    void randomise();

    Services& services;
    es3::Synth synth = es3::Synth::Es3;
    std::vector<Spot> list;
    bool modern = false;                                    // de qual dos dois desenhos e a lista
    es3::Patch patch;                                       // o som em uso, relido a cada passo do relogio
    std::vector<int> touched;                               // parametros com um gesto de automacao aberto

    int held = -1;
    const es3::FamilyControl* moving = nullptr;
    float position = 0.0f, wheel = 0.0f, amount = 0.3f;     // amount: o tamanho do sorteio
    Point last;
    juce::Random dice;
    Backdrop backdrop { [this] (Graphics& g) { paintBackdrop (g); } };
};

} // namespace ui
