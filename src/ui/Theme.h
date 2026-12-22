// Aparencia do painel: cores medidas na imagem de referencia, fontes livres incorporadas e as pecas
// desenhadas (botoes giratorios, visores, luzes, trilhos). Nenhuma imagem da Apple e usada.
//
// Todas as coordenadas da interface usam os pixels do painel original de 700 x 514.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ui
{

using juce::Colour;
using juce::Graphics;
using juce::String;
using Point = juce::Point<float>;
using Rect = juce::Rectangle<float>;

constexpr int kWidth = 700, kHeight = 514;

namespace col
{
const Colour label      { 0xff1e3a45 };      // textos sobre o metal
const Colour labelSoft  { 0xff3d5b66 };
const Colour lcdBack    { 0xff06130f };
const Colour lcdText    { 0xffe2e33c };
const Colour orange     { 0xffd9894a };
const Colour orangeDark { 0xffa85c1e };
const Colour teal       { 0xff4a7683 };      // aros e curvas escuras
const Colour slate      { 0xff6b808a };      // faixas escuras dos osciladores
const Colour navy       { 0xff011c28 };      // mostradores
const Colour iconOff    { 0xff30677a };
const Colour lime       { 0xff86d036 };
const Colour vecBack    { 0xff011923 };
const Colour vecStrip   { 0xff05708a };
const Colour vecTitle   { 0xff0f6a7e };
const Colour vecLine    { 0xff2f6576 };
const Colour vecText    { 0xffd2e2e8 };
const Colour vecDark    { 0xff03242f };
}

enum class Face { Label, Lcd, Vector, VectorBold };

// "cap" e a altura das letras maiusculas, em pixels do painel.
juce::Font font (Face, float cap);

enum class Align { Left, Centre, Right };
void text (Graphics&, const String&, Point capCentre, float cap, Colour, Face = Face::Label, Align = Align::Centre, float degrees = 0.0f);
float textWidth (const String&, float cap, Face);

// ---- pecas
void ball (Graphics&, Point centre, float radius, float brightness = 1.0f);
void lcd (Graphics&, Rect);
void menuArrow (Graphics&, Rect);
void radio (Graphics&, Point centre, bool on);
void sliderThumb (Graphics&, Point centre, float radius = 6.0f, bool split = false);

// Angulos em graus, 0 = para cima, sentido horario.
Point polar (Point centre, float radius, float degrees);
void arc (Graphics&, Point centre, float radius, float fromDegrees, float toDegrees, float thickness, Colour, bool rounded = false);

struct RingKnob     // botao metalico com anel, usado em osciladores, Volume, efeitos etc.
{
    Point centre; float radius = 19.5f; float arcFrom = -135.0f; bool showArc = true;
};
void ringKnobBody (Graphics&, const RingKnob&);                       // parte fixa
void ringKnobValue (Graphics&, const RingKnob&, float degrees);       // arco laranja, ponteiro e esfera

void flatKnob (Graphics&, Point centre, float degrees);               // botoes do circulo dos filtros
void dialKnob (Graphics&, Point centre, float degrees);               // botao dos mostradores de onda

enum class Icon { Sine, Pulse, Square, Saw, Triangle, ThinPulse, SawDown, SawUp, SquareUni, SquareBi, RandomStep, RandomSmooth };
void icon (Graphics&, Icon, Point centre, float width, float height, Colour, float thickness = 1.0f);
void chain (Graphics&, Point centre, float degrees, Colour);

juce::Path superEllipse (Point centre, float rx, float ry, float power);

// ---- menus e caixas de dialogo no estilo da epoca
class ClassicLook : public juce::LookAndFeel_V4
{
public:
    ClassicLook();

    void drawPopupMenuBackground (Graphics&, int, int) override;
    void drawPopupMenuItem (Graphics&, const juce::Rectangle<int>&, bool separator, bool active, bool highlighted, bool ticked,
                            bool subMenu, const String& text, const String& shortcut, const juce::Drawable*, const Colour*) override;
    void drawCornerResizer (Graphics&, int, int, bool, bool) override;
    juce::Font getPopupMenuFont() override;
    void getIdealPopupMenuItemSize (const String&, bool separator, int standardHeight, int& width, int& height) override;
};

} // namespace ui
