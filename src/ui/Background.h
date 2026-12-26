// Tudo o que nao muda com os parametros: metal, faixas, visores, textos fixos e trilhos.
#pragma once

#include "Theme.h"

namespace ui
{

// Desenho guardado em uma imagem com exatamente os pixels da tela, copiada sem redimensionar: e o que mantem a nitidez
// em qualquer tamanho de janela. Enquanto a janela esta sendo esticada, a imagem anterior e aproveitada.
class StillLayer : public juce::Component,
                   private juce::Timer
{
public:
    void paint (Graphics&) final;
    void redraw() { image = {}; repaint(); }                 // algo no desenho mudou
    void setShift (int dy) { setTopLeftPosition (getX(), getY() - shift + dy); shift = dy; redraw(); }        // desenha nas coordenadas de sempre, em outro lugar

protected:
    virtual void render (Graphics&) = 0;                     // em coordenadas do painel
    bool still = true;                                       // falso durante uma animacao: desenha direto, sem guardar

private:
    void timerCallback() override { stopTimer(); settled = true; repaint(); }
    juce::Image image;
    juce::Point<int> corner;                                 // canto da imagem, em pixels da tela
    float imageScale = 0.0f;
    int shift = 0;
    bool settled = false;
    Skin imageSkin = Skin::Classic;
};

class Background final : public StillLayer
{
public:
    Background() { setInterceptsMouseClicks (false, false); setOpaque (true); }

private:
    void render (Graphics&) override;
    void upperMetal (Graphics&);
    void oscillators (Graphics&);
    void filters (Graphics&);
    void output (Graphics&);
    void lower (Graphics&);
};

// Fundo parado da barra superior e da pagina de ajustes.
class Backdrop final : public StillLayer
{
public:
    explicit Backdrop (std::function<void (Graphics&)> f) : drawing (std::move (f)) { setInterceptsMouseClicks (false, false); setOpaque (true); }
private:
    void render (Graphics& g) override { drawing (g); }
    std::function<void (Graphics&)> drawing;
};

// Riscos horizontais do metal escovado, um por linha de pixels.
void brushed (Graphics&, Rect area, float strength, int seed);
void stripMetal (Graphics&);                                 // a chapa da faixa de baixo
void pageMetal (Graphics&, Rect area, int seed);             // a das paginas: Avancado, Ajuda, Relatar e boas-vindas

} // namespace ui
