// Aparencia do painel: skins, letras, grade de pixels e as pecas desenhadas (botoes giratorios, visores, luzes,
// trilhos). Tudo e desenhado por codigo; nenhuma imagem da Apple e usada.
//
// As coordenadas sao as do painel original, de 700 x 514. O que tem borda reta e levado para a grade de pixels da tela,
// e as pecas redondas sao calculadas ponto a ponto no tamanho exato: por isso a imagem fica nitida em qualquer escala.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "params/Parameters.h"
#include "plugin/Settings.h"
#include "plugin/Text.h"

namespace ui
{

using juce::Colour;
using juce::Graphics;
using juce::String;
using Point = juce::Point<float>;
using Rect = juce::Rectangle<float>;

constexpr int kWidth = 700, kHeight = 514, kHeader = 40;

// ==================================================================== skins
struct Palette
{
    // vidro dos mostradores: osciladores, triangulo e quadrado
    Colour glassTop, glassMid, glassLow, glassEdge, glassRim;
    Colour glyph;                   // icones apagados
    Colour lit;                     // o que esta selecionado
    Colour wire, node, axis;        // linhas, cantos e letras do triangulo e do quadrado
    Colour shutter, shutterEdge;    // cortinas dos osciladores desligados
    Colour horn;                    // meia-lua ao redor do botao do mostrador

    // faixa central: vetor e Router
    Colour bandTop, bandMid, bandLow;
    Colour strip, title, titleInk, box, boxText, boxDim, wellBack, rung;
    Colour plateOn, plateOnInk, plateOff, plateOffInk, plateFrame;

    // valores
    Colour value, valueLight;       // arcos e trilhos
    Colour accent;                  // titulos das janelas e das dicas
    Colour track;                   // parte do anel que sobra

    // visores e botoes com uma letra acesa
    Colour lcdBack, lcdText;
    Colour on, off;
};

// Classica: o metal claro do ES2 e as UIs dos outros sintetizadores como nos originais. Escura: as mesmas UIs, com os tons trocados.
// Moderna: outro desenho, em grafite, com os controles nos mesmos lugares (Modern.h).
using Skin = Settings::Skin;
Skin skinInUse();
void setSkin (Skin);
inline bool darkSkin()      { return skinInUse() == Skin::Dark; }
inline bool modernSkin()    { return skinInUse() == Skin::Modern; }
inline bool nightSkin()     { return skinInUse() != Skin::Classic; }         // letras claras sobre chapas escuras

const Palette& look();                        // as cores da skin em uso
Colour metal (juce::uint32 classic);          // chapas, curvas e relevos, escritos com a cor da skin classica
Colour ink (juce::uint32 classic);            // textos e tracos sobre a chapa

namespace col
{
inline Colour lcdBack()   { return look().lcdBack; }
inline Colour lcdText()   { return look().lcdText; }
inline Colour label()     { return ink (0xff1e3a45); }             // textos sobre o metal
inline Colour labelSoft() { return ink (0xff4a626c); }
}

// ==================================================================== grade de pixels da tela
class Pixels
{
public:
    explicit Pixels (Graphics& g) : k (std::max (0.1f, g.getInternalContext().getPhysicalPixelScaleFactor())) {}
    float operator() (float v) const                 { return std::round (v * k) / k; }                 // a borda de pixel mais proxima
    float mid (float v) const                        { return (std::floor (v * k) + 0.5f) / k; }        // o centro do pixel
    float one (float n = 1.0f) const                 { return n / k; }
    float line (float thickness = 1.0f) const        { return std::max (1.0f, std::round (thickness * k)) / k; }
    Point operator() (Point p) const                 { return { (*this) (p.x), (*this) (p.y) }; }
    Rect operator() (Rect r) const                   { return Rect::leftTopRightBottom ((*this) (r.getX()), (*this) (r.getY()), (*this) (r.getRight()), (*this) (r.getBottom())); }
    const float k;                                   // pixels por unidade
};

// ==================================================================== texto
// Label a VectorBold sao as letras do painel; Ui e UiBold, as de menus, janelas, dicas e da barra moderna; Book a Title, as do RX1 e do RFM2 classicos.
enum class Face { Label, Small, Heavy, Lcd, Vector, VectorBold, Ui, UiBold, Book, BookBold, Title };
enum class Align { Left, Centre, Right };

// "cap" e a altura das maiusculas, em unidades do painel. Sem rotacao, as letras sao ajustadas a grade de pixels.
// Com "room" maior que zero, o texto e estreitado para caber nessa largura.
void text (Graphics&, const String&, Point capCentre, float cap, Colour, Face = Face::Label, Align = Align::Centre, float degrees = 0.0f, float room = 0.0f);
float textWidth (const String&, float cap, Face);
juce::Font font (Face, float cap);                   // para caixas de texto e janelas do JUCE

// Texto corrido, quebrado em linhas. Devolve a altura usada; com paint = false, so mede.
float paragraph (Graphics&, const String&, Rect area, float cap, float lineHeight, Colour, Face = Face::Ui, bool paint = true);
float paragraphHeight (const String&, float width, float cap, float lineHeight, Face = Face::Ui);

// ==================================================================== pecas
void sphere (Graphics&, Point centre, float radius);                       // esfera metalica dos trilhos
void sliderThumb (Graphics&, Point centre, float radius = 6.0f, bool split = false);
void lcd (Graphics&, Rect);
void menuArrow (Graphics&, Rect);
void radio (Graphics&, Point centre, bool on);

// Angulos em graus, 0 = para cima, sentido horario.
Point polar (Point centre, float radius, float degrees);
Point turned (Point, Point centre, float degrees);                         // gira um ponto em volta de outro
void arc (Graphics&, Point centre, float radius, float fromDegrees, float toDegrees, float thickness, Colour, bool rounded = false);

struct RingKnob                 // botao metalico com anel: osciladores, Volume, efeitos...
{
    Point centre; float radius = 19.5f; float arcFrom = -135.0f;
    float closed = 0.0f;        // cortina do oscilador desligado sobre o anel, de 0 a 1
};
void ringKnobBody (Graphics&, const RingKnob&);                            // parte fixa: aro e sulco
void ringKnobValue (Graphics&, const RingKnob&, float degrees);            // arco, sombra, cone e ponteiro
void ringTick (Graphics&, Point centre, float degrees, float from, float to);        // risco em volta de um botao

void flatKnobSocket (Graphics&, Point centre);                             // botoes do circulo dos filtros
void flatKnob (Graphics&, Point centre, float degrees);
void bandMark (Graphics&, Point centre, es3::ResonanceBand, Colour ink, Colour shade);      // o formato escolhido para a ressonancia; nada no automatico
void dialKnob (Graphics&, Point centre, float degrees);                    // botao dos mostradores de onda

// As duas cortinas que fecham um oscilador desligado, vindas dos lados. Cada uma tem um recorte em volta do botao.
void shutters (Graphics&, Point centre, float radius, float notch, float closed);

// Botao da barra classica, das janelas e da pagina avancada
void bevelButton (Graphics&, Rect, const String& caption, bool lit = false, bool enabled = true);
void popupBox (Graphics&, Rect, const String& value, bool lit = false, bool enabled = true);      // caixa que abre um menu
void raisedPlate (Graphics&, Rect, float corner);                          // chapa com relevo
constexpr float kTitleStrip = 26.0f;
void windowPlate (Graphics&, Rect, const String& title);                   // janela sobre o painel, com a tarja do titulo; escurece o resto
void card (Graphics&, Rect, const String& title);                          // quadro das paginas de ajustes e de ajuda
void notePlate (Graphics&, Rect);                                          // quadro escuro das dicas e dos valores

enum class Icon { Sine, Pulse, Square, Saw, Triangle, ThinPulse, SawDown, SawUp, SquareUni, SquareBi, RandomStep, RandomSmooth };
void icon (Graphics&, Icon, Point centre, float width, float height, Colour, float thickness = 1.0f);
void chain (Graphics&, Point centre, float degrees, Colour);
void discLogo (Graphics&, Point centre, float radius);                     // o simbolo do ES3: um disco

juce::Path superEllipse (Point centre, float rx, float ry, float power);

// Letras e pecas ja calculadas. Cada painel aberto segura uma: quando o ultimo fecha, a memoria e devolvida.
class DrawingCache
{
public:
    DrawingCache();
    ~DrawingCache();
private:
    struct Shared;
    std::unique_ptr<Shared> shared;
};

} // namespace ui
