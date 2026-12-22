// Onde fica cada peca do painel. O fundo e os controles leem as mesmas posicoes.
#pragma once

#include "Theme.h"

namespace ui::place
{

// ---- osciladores
inline const Point pitch[]  { { 119, 98 }, { 88, 163 }, { 119, 229 } };
inline const Point dial[]   { { 228.5f, 99 }, { 170, 163.5f }, { 228.5f, 229 } };
inline const Point number[] { { 279, 98.5f }, { 217.5f, 163.5f }, { 279, 230 } };
inline constexpr float dialRadius = 37.0f;
inline Rect pitchLcd (Point knob)    { return { knob.x - 23, knob.y + 25, 46, 10 }; }

// ---- coluna da esquerda
inline const Rect tune { 19, 72, 24, 10 }, cbdArrow { 5, 159, 10, 10 }, cbd { 16, 159, 30, 10 }, bendUp { 7, 243, 22, 10 }, bendDown { 32, 243, 23, 10 };
inline const Point analog { 31, 115 }, glide { 31, 203 };

// ---- modos de teclado
inline constexpr float topRow = 57.5f;
inline const Point poly { 311, topRow }, mono { 345, topRow }, legato { 379, topRow }, unison { 461, topRow }, fltReset { 576, topRow };
inline const Rect voices { 412, 52, 16, 11 }, oscStartArrow { 496, 52, 10, 11 }, oscStart { 507, 52, 25, 11 };

// ---- circulo dos filtros. Posicoes com os filtros em serie, lado a lado: o som atravessa o 1 e depois o 2. Em paralelo,
// tudo gira 90 graus em volta do centro e eles ficam um sobre o outro
inline const Point disc { 399, 165 };
inline const Point cut1 { 361, 109.5f }, res1 { 335, 165 }, drive { 361, 214 }, cut2 { 436.5f, 110 }, res2 { 463.5f, 162 }, fm2 { 436, 214 };
inline const Point filterButton { 396.6f, 232.6f }, routing { 478, 240 };
inline constexpr float modeX = 375, modeY[] { 138.6f, 151.0f, 164.0f, 176.8f, 189.4f }, slopeX = 421, slopeY[] { 143.2f, 157.0f, 170.8f, 184.2f };
inline constexpr float blendRadius = 90.6f, blendAngle = 22.2f;
inline const Rect brand { 462, 71, 37, 18 };

// ---- RND
inline const Point rnd { 320, 266.5f };
inline constexpr float rndLeft = 362, rndRight = 418;
inline const Rect rndArrow { 465, 261, 10, 11 }, rndGroup { 476, 261, 53, 11 };

// ---- saida e efeitos
inline const Point volume { 526.5f, 121.5f }, sine { 526.5f, 201.5f }, distortion { 590, 93 }, tone { 663, 86.5f }, intensity { 590, 224.5f }, speed { 663, 234 };
inline const Point soft { 575, 131 }, hard { 570.5f, 145.5f }, chorus { 567, 168 }, flanger { 570.5f, 182.5f }, phaser { 575.5f, 197.5f };

// ---- LFOs e envelopes. Os trilhos ficam a 24 pixels um do outro: espacos iguais em qualquer tamanho de janela
inline constexpr float lfo[] { 46, 70, 200 }, env1[] { 292, 316 }, env2[] { 363, 387, 411, 435, 459, 483 }, env3[] { 533, 557, 581, 605, 629, 653 };
inline constexpr float sliderTop = 394, sliderBottom = 455, sliderCentre = 0.5f * (sliderTop + sliderBottom);
inline constexpr float headingRow = 370, highRow = 380, lowRow = 464.5f;
inline constexpr float waveLeft = 117, waveCentre = 134.5f, waveRight = 152;
inline float waveRow (int i)         { return 380.0f + 14.0f * (float) i; }
inline const Rect lfo1Eg { 11, 470, 41, 10 }, lfo1Rate { 64, 470, 41, 10 }, lfo2Rate { 180, 470, 41, 10 };
inline const Rect env1Arrow { 250, 433, 10, 11 }, env1Mode { 261, 433, 24, 11 };

// ---- controladores MIDI
inline constexpr float ctrlLeft[] { 153, 229, 306, 382, 459, 535 };
inline Rect ctrlArrow (int i)        { return { ctrlLeft[i], 499, 10, 10 }; }
inline Rect ctrl (int i)             { return { ctrlLeft[i] + 11, 499, 54, 10 }; }

} // namespace ui::place
