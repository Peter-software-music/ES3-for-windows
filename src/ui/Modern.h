// A skin Moderna: grafite fosco, botoes pretos de ponteiro branco, valores em azul-gelo e luzes laranja. Os controles
// ficam nos mesmos lugares do painel classico (Layout.h): so o desenho e outro. As pecas de Theme.h chamam as daqui.
#pragma once

#include "Theme.h"

namespace ui::modern
{

// ---- a chapa
void panel (Graphics&);                                                     // o fundo inteiro do ES3
void strip (Graphics&);                                                     // a chapa da faixa de baixo
void page (Graphics&, Rect);                                                // o fundo das paginas (Avancado, Ajuda...)
void filterPlate (Graphics&, float degrees);                                // o que gira com o circulo dos filtros, menos os nomes

// ---- letras
extern const Colour kInk, kSoft;
void name (Graphics&, const String&, Point, Align = Align::Centre, float room = 0.0f, float degrees = 0.0f);        // nomes dos controles, em maiusculas
void scale (Graphics&, const String&, Point, Align = Align::Centre);        // numeros e palavras das escalas

// ---- pecas
void knobBody (Graphics&, const RingKnob&);
void knobValue (Graphics&, const RingKnob&, float degrees);
void flatSocket (Graphics&, Point);
void flatKnob (Graphics&, Point, float degrees);
void dialKnob (Graphics&, Point, float degrees);
void tick (Graphics&, Point centre, float degrees, float from, float to);
void fader (Graphics&, Point, bool split);
void handle (Graphics&, Point, float radius);
void lamp (Graphics&, Point, bool on);
void lcd (Graphics&, Rect);
void menuArrow (Graphics&, Rect);
void key (Graphics&, Rect, float corner, bool lit, bool enabled = true);    // botao reto, sem o texto
void raised (Graphics&, Rect, float corner);                                // janelas
void card (Graphics&, Rect, const String& title);                           // quadros das paginas

} // namespace ui::modern
