#include "Tips.h"

namespace ui
{

namespace P = es3::P;

namespace
{
String oscillator (int p)
{
    const int osc = (p - P::Osc1On) / P::kOscFields, field = (p - P::Osc1On) % P::kOscFields;
    switch (field)
    {
        case P::OOn:     return say ("Liga e desliga este oscilador.", "Turns this oscillator on and off.");
        case P::OCoarse: return say ("Altura do oscilador em semitons, até três oitavas para cima ou para baixo.", "Oscillator pitch in semitones, up to three octaves up or down.");
        case P::OFine:   return say ("Ajuste fino da altura, em cents. Uma pequena diferença entre os osciladores deixa o som mais largo.",
                                     "Fine pitch, in cents. A small difference between oscillators makes the sound wider.");
        case P::ODigi:   return say ("Digiwave em uso. Clique para ver a lista e importar outras; arraste para trocar de onda. Em âmbar: a onda pedida pelo preset não está importada, e uma nativa toca no lugar.",
                                     "The Digiwave in use. Click to see the list and import others; drag to change the wave. In amber: the wave the preset asks for is not imported, and a native one plays instead.");
        default: break;
    }
    if (osc == 0) return say ("Forma de onda: Digiwave, triângulo, dente de serra, quadrada, pulso ou senoide. Da senoide até FM, a posição define quanto o oscilador 2 modula a frequência.",
                              "Waveform: Digiwave, triangle, sawtooth, square, pulse or sine. From sine to FM, the position sets how much oscillator 2 modulates the frequency.");
    if (osc == 1) return say ("Forma de onda: Digiwave, Ring (multiplicação pelo oscilador 1), serra e quadrada sincronizadas ao oscilador 1, triângulo, serra e quadrada. Dali em diante, largura do pulso.",
                              "Waveform: Digiwave, Ring (multiplied by oscillator 1), saw and square synced to oscillator 1, triangle, saw and square. From there on, pulse width.");
    return say ("Forma de onda: Digiwave, ruído (Noise), serra e quadrada sincronizadas ao oscilador 1, triângulo, serra e quadrada. Dali em diante, largura do pulso.",
                "Waveform: Digiwave, Noise, saw and square synced to oscillator 1, triangle, saw and square. From there on, pulse width.");
}

String envelope (int field, bool amplitude)
{
    switch (field)
    {
        case P::EAtkMin: case P::EAtkMax:
                          return say ("Tempo de ataque. A metade de baixo vale para as notas mais fortes, a de cima para as mais fracas. Arraste pelo meio para mover as duas.",
                                      "Attack time. The lower half applies to the hardest notes, the upper half to the softest. Drag between them to move both.");
        case P::EDec:     return say ("Tempo de queda até o nível de sustentação.", "Time to fall to the sustain level.");
        case P::ESus:     return say ("Nível mantido enquanto a tecla está pressionada.", "Level held while the key is down.");
        case P::ESusTime: return say ("Movimento da sustentação: para cima ela cresce (rise), para baixo ela cai (fall). No centro (∞) fica parada.",
                                      "Movement of the sustain: up makes it rise, down makes it fall. At the centre (∞) it stays put.");
        case P::ERel:     return say ("Tempo até o silêncio depois de soltar a tecla.", "Time to silence after the key is released.");
        default: break;
    }
    return amplitude ? say ("Quanto a força da tecla muda o volume.", "How much key velocity changes the volume.")
                     : say ("Quanto a força da tecla muda a intensidade deste envelope.", "How much key velocity changes the depth of this envelope.");
}

String routerText (int field)
{
    switch (field)
    {
        case P::RTarget: return say ("O que será modulado. Cada coluna do Router é uma ligação: fonte (Source) → alvo (Target).", "What is modulated. Each Router column is one connection: Source → Target.");
        case P::RSource: return say ("Quem modula: LFOs, envelopes, teclado, controles MIDI…", "What modulates: LFOs, envelopes, keyboard, MIDI controllers…");
        case P::RVia:    return say ("Controle da intensidade. Por exemplo, via ModWhl: a roda de modulação leva a intensidade do triângulo claro até o verde.",
                                     "Controls the depth. For example, via ModWhl: the modulation wheel takes the depth from the light triangle to the green one.");
        case P::RInv:    return say ("Inverte o sentido do via.", "Inverts the via.");
        case P::RBypass: return say ("Desliga esta ligação sem apagar os ajustes.", "Turns this connection off without losing its settings.");
        case P::RInt:    return say ("Intensidade da modulação. Com um via, é o valor com ele no mínimo. Arraste entre os dois triângulos para mover ambos.",
                                     "Modulation depth. With a via, this is the value at its minimum. Drag between the two triangles to move both.");
        default: break;
    }
    return say ("Intensidade da modulação com o via no máximo.", "Modulation depth with the via at its maximum.");
}

String parameterText (int p)
{
    if (p >= P::Osc1On && p <= P::Osc3Digi)         return oscillator (p);
    if (p >= P::Env2AtkMin && p <= P::Env2Vel)      return envelope (p - P::Env2AtkMin, false);
    if (p >= P::Env3AtkMin && p <= P::Env3Vel)      return envelope (p - P::Env3AtkMin, true);
    if (p >= P::Router0 && p < P::Point0)           return routerText ((p - P::Router0) % P::kRouterFields);
    if (p >= P::CtrlA && p <= P::CtrlF)
        return say ("Controle MIDI ligado a esta letra, usada como fonte no Router. Mova um controle e escolha Learn no menu para associá-lo.",
                    "MIDI controller assigned to this letter, a source in the Router. Move a controller and choose Learn in the menu to assign it.");
    if (p >= P::Point0)
        return say ("Tempo entre os dois pontos. Arraste para mudar, duplo clique para digitar. Shift + clique cria um ponto; Alt + clique apaga.",
                    "Time between the two points. Drag to change, double-click to type. Shift + click adds a point; Alt + click deletes it.");
    switch (p)
    {
        case P::Tune:      return say ("Afinação geral, em cents.", "Overall tuning, in cents.");
        case P::Analog:    return say ("Varia um pouco, ao acaso, a afinação e o corte dos filtros de cada nota, como em um sintetizador analógico.",
                                       "Slightly randomises the tuning and filter cutoff of each note, like an analogue synthesizer.");
        case P::Cbd:       return say ("Constant Beat Detuning: aproxima o batimento entre osciladores desafinados nas notas graves e nas agudas.",
                                       "Constant Beat Detuning: evens out the beating between detuned oscillators across low and high notes.");
        case P::Glide:     return say ("Tempo para a altura deslizar de uma nota até a próxima.", "Time for the pitch to slide from one note to the next.");
        case P::BendUp:    return say ("Quantos semitons o Pitch Bend sobe.", "How many semitones Pitch Bend goes up.");
        case P::BendDown:  return say ("Quantos semitons o Pitch Bend desce. link repete o valor da subida.", "How many semitones Pitch Bend goes down. link repeats the upward value.");
        case P::KeyMode:   return say ("poly toca acordes. mono toca uma nota por vez e recomeça os envelopes. legato só recomeça depois que todas as teclas são soltas.",
                                       "poly plays chords. mono plays one note at a time and restarts the envelopes. legato restarts only after all keys are released.");
        case P::Voices:    return say ("Quantas notas podem soar ao mesmo tempo, de 1 a 32. Menos vozes usam menos processador.", "How many notes can sound at once, 1 to 32. Fewer voices use less CPU.");
        case P::Unison:    return say ("Empilha vozes na mesma nota: todas em mono e legato, duas em poly. Analog controla a desafinação entre elas.",
                                       "Stacks voices on the same note: all of them in mono and legato, two in poly. Analog sets the detuning between them.");
        case P::OscStart:  return say ("Como a onda começa em cada nota: free, em qualquer ponto; soft, do zero; hard, do ponto mais alto, com ataque mais marcado.",
                                       "How the wave starts on each note: free, anywhere; soft, from zero; hard, from its peak, with a sharper attack.");
        case P::FltReset:  return say ("Reinicia os filtros a cada nota, para que todas comecem iguais.", "Resets the filters on every note, so that they all start the same.");
        case P::Volume:    return say ("Volume de saída.", "Output volume.");

        case P::FltOn:     return say ("Liga e desliga os dois filtros.", "Turns both filters on and off.");
        case P::FltSeries: return say ("series: o som passa pelo filtro 1 e depois pelo 2. parallel: passa pelos dois ao mesmo tempo. O círculo gira para mostrar o caminho.",
                                       "series: the sound goes through filter 1 and then 2. parallel: through both at once. The circle turns to show the path.");
        case P::FltBlend:  return say ("Equilíbrio entre os filtros: de um lado prevalece o 1, do outro o 2.", "Balance between the filters: filter 1 at one end, filter 2 at the other.");
        case P::FltDrive:  return say ("Satura cada nota separadamente dentro dos filtros, sem embolar os acordes.", "Overdrives each note separately inside the filters, keeping chords clear.");
        case P::Flt1Mode:  return say ("Tipo do filtro 1. Lo: tira agudos. Hi: tira graves. Peak: realça uma região. BR: tira uma região. BP: deixa passar só uma região.",
                                       "Filter 1 type. Lo: removes highs. Hi: removes lows. Peak: boosts a band. BR: removes a band. BP: passes only a band.");
        case P::Flt1Cut: case P::Flt2Cut:
                           return say ("Frequência de corte: onde o filtro começa a agir.", "Cutoff frequency: where the filter starts to act.");
        case P::Flt1Res: case P::Flt2Res:
                           return say ("Ressonância: realça os sons em torno do corte.", "Resonance: emphasises the sound around the cutoff.");
        case P::Flt2Slope: return say ("Inclinação do filtro 2, que tira agudos. Quanto mais dB, mais forte o corte.", "Slope of filter 2, which removes highs. More dB, steeper cut.");
        case P::Flt2Fat:   return say ("Preserva os graves quando a ressonância do filtro 2 está alta.", "Keeps the low end when filter 2 resonance is high.");
        case P::Flt2Fm:    return say ("Modula o corte do filtro 2 com uma senoide na altura do oscilador 1. Dá sons metálicos e ásperos.",
                                       "Modulates filter 2 cutoff with a sine at the pitch of oscillator 1. For metallic, rough sounds.");
        case P::SineLevel: return say ("Soma uma senoide na altura do oscilador 1 direto na saída, sem passar pelos filtros. Reforça os graves.",
                                       "Adds a sine at the pitch of oscillator 1 straight to the output, bypassing the filters. Strengthens the low end.");

        case P::Lfo1Eg:    return say ("Para cima, o LFO 1 entra aos poucos (delay). Para baixo, ele some aos poucos (decay). No centro, é constante.",
                                       "Up: LFO 1 fades in (delay). Down: it fades out (decay). At the centre it is constant.");
        case P::Lfo1Rate:  return say ("Velocidade do LFO 1. Cada nota tem o seu.", "Speed of LFO 1. Every note has its own.");
        case P::Lfo2Rate:  return say ("Velocidade do LFO 2, comum a todas as notas. Acima do centro, livre em Hz; abaixo, no andamento da música. No centro (dc), parado.",
                                       "Speed of LFO 2, shared by all notes. Above the centre, free in Hz; below, in time with the song. At the centre (dc), still.");
        case P::Lfo1Wave: case P::Lfo2Wave:
                           return say ("Forma do LFO: triângulo, serra para baixo, serra para cima, quadrada positiva, quadrada para os dois lados, degraus ao acaso e ondas ao acaso.",
                                       "LFO shape: triangle, saw down, saw up, positive square, square both ways, random steps and random waves.");

        case P::Env1AtkMin: case P::Env1AtkMax:
                            return envelope (P::EAtkMin, false);
        case P::Env1Dec:    return say ("Tempo de queda do envelope 1. Com a letra R acima, é o tempo depois de soltar a tecla.", "Decay time of envelope 1. With the letter R above, it is the time after the key is released.");
        case P::Env1Release:return say ("D: ataque e queda, sem esperar a tecla. R: mantém o nível até soltar a tecla, e então cai.", "D: attack and decay, regardless of the key. R: holds until the key is released, then falls.");
        case P::Env1Mode:   return say ("Poly: um envelope por nota. Mono: um só, que espera todas as teclas soltas para recomeçar. Retrig: um só, que recomeça a cada nota.",
                                        "Poly: one envelope per note. Mono: a single one, restarted after all keys are released. Retrig: a single one, restarted by every note.");

        case P::DistAmount:     return say ("Intensidade da distorção, na saída.", "Amount of distortion at the output.");
        case P::DistHard:       return say ("Soft: satura como válvula. Hard: corta de forma dura, digital.", "Soft: saturates like a valve. Hard: clips hard, digital style.");
        case P::DistTone:       return say ("Brilho do som distorcido.", "Brightness of the distorted sound.");
        case P::ModFxType:      return say ("Efeito de modulação: Chorus, Flanger ou Phaser.", "Modulation effect: Chorus, Flanger or Phaser.");
        case P::ModFxIntensity: return say ("Intensidade do efeito de modulação.", "Depth of the modulation effect.");
        case P::ModFxSpeed:     return say ("Velocidade do efeito de modulação.", "Speed of the modulation effect.");

        case P::VecMode:       return say ("O que os pontos do Vector movem: o triângulo (Mix), o quadrado (XY) ou os dois. Off desliga.", "What the Vector points move: the triangle (Mix), the square (XY) or both. Off disables it.");
        case P::VecSolo:       return say ("Para o movimento no ponto selecionado, para você ouvir e ajustar só ele.", "Freezes the movement at the selected point, so that you can hear and adjust just that one.");
        case P::VecEnvMode:    return say ("Normal: espera no ponto de sustentação e segue ao soltar a tecla. Finish: vai até o último ponto sem esperar.",
                                           "Normal: waits at the sustain point and moves on when the key is released. Finish: runs to the last point without waiting.");
        case P::VecCurve:      return say ("Forma do caminho entre um ponto e outro.", "Shape of the path between points.");
        case P::VecLoopMode:   return say ("Repetição entre o ponto de loop e o de sustentação: para a frente, para trás ou alternada.", "Repeats between the loop and sustain points: forward, backward or alternating.");
        case P::VecLoopRate:   return say ("Velocidade do loop. À esquerda, no andamento da música; à direita, livre; no centro (as set), a soma dos tempos dos pontos.",
                                           "Loop speed. Left, in time with the song; right, free; centre (as set), the sum of the point times.");
        case P::VecLoopCount:  return say ("Quantas vezes o loop se repete.", "How many times the loop repeats.");
        case P::VecLoopSmooth: return say ("Tempo da passagem do fim de volta para o começo do loop.", "Time of the transition from the end back to the start of the loop.");
        case P::VecTimeScale:  return say ("Estica ou encurta todos os tempos de uma vez.", "Stretches or shortens all the times at once.");
        case P::VecXTarget:    return say ("O que o eixo horizontal do quadrado controla.", "What the horizontal axis of the square controls.");
        case P::VecYTarget:    return say ("O que o eixo vertical do quadrado controla.", "What the vertical axis of the square controls.");
        case P::VecXInt: case P::VecYInt:
                               return say ("Intensidade deste eixo.", "Depth of this axis.");

        case P::Transpose:     return say ("Desloca todas as notas recebidas, em semitons.", "Shifts every incoming note, in semitones.");
        case P::Aliasing:      return say ("Quanto dos agudos \"dobrados\" dos osciladores digitais fica no som. 0%: o mais limpo possível. 30%: como nas ondas medidas do ES2. 50%: o padrão. Acima disso, mais áspero.",
                                           "How much of the digital oscillators' folded highs stays in the sound. 0%: as clean as possible. 30%: as in the measured ES2 waves. 50%: the default. Above that, harsher.");
        default: break;
    }
    return {};
}
}

Tip tipFor (int key)
{
    if (key >= 0 && key < es3::kNumParams)
    {
        const auto body = parameterText (key);
        return body.isEmpty() ? Tip() : Tip { String (es3::spec (key).name), body };
    }
    switch (key)
    {
        case tip::Random:          return { "RND", say ("Sorteia novos valores para o grupo escolhido ao lado. Nunca mexe no volume nem na afinação geral.", "Rolls new values for the group chosen on the right. Never touches the volume or the overall tuning.") };
        case tip::RandomAmount:    return { "RND Int", say ("O tamanho das mudanças do sorteio: pequenas à esquerda, totais à direita.", "How big the random changes are: small on the left, total on the right.") };
        case tip::RandomGroup:     return { "RND", say ("Quais partes do som o sorteio pode mudar.", "Which parts of the sound the randomiser may change.") };
        case tip::ChainCuts:       return { "Cut 1 + Cut 2", say ("Arraste para mover o corte dos dois filtros ao mesmo tempo.", "Drag to move the cutoff of both filters at once.") };
        case tip::ChainOne:        return { "Cut + Res 1", say ("Arraste na vertical para o corte e na horizontal para a ressonância do filtro 1.", "Drag vertically for cutoff and horizontally for resonance of filter 1.") };
        case tip::ChainTwo:        return { "Cut + Res 2", say ("Arraste na vertical para o corte e na horizontal para a ressonância do filtro 2.", "Drag vertically for cutoff and horizontally for resonance of filter 2.") };
        case tip::Triangle:        return { say ("Triângulo de mistura", "Mix triangle"), say ("Volume relativo dos osciladores: perto de um canto, aquele oscilador fica mais alto. Com o Vector ligado, edita o ponto selecionado.",
                                                                                              "Relative level of the oscillators: closer to a corner, that oscillator is louder. With Vector on, it edits the selected point.") };
        case tip::Square:          return { say ("Quadrado XY", "XY square"), say ("Controla ao mesmo tempo os dois destinos escolhidos em X Target e Y Target. Com o Vector ligado, edita o ponto selecionado.",
                                                                                  "Controls the two destinations chosen in X Target and Y Target at once. With Vector on, it edits the selected point.") };
        case tip::EnvelopePoints:  return { "Vector", say ("Clique em um ponto para selecioná-lo. Shift + clique em um trecho cria um ponto; Alt + clique em um ponto o apaga.",
                                                           "Click a point to select it. Shift + click a segment adds a point; Alt + click a point deletes it.") };
        case tip::EnvelopeSustain: return { say ("Sustentação (S)", "Sustain (S)"), say ("Clique nesta tarja para escolher o ponto onde o som espera enquanto a tecla está pressionada.", "Click this strip to choose the point where the sound waits while the key is down.") };
        case tip::EnvelopeLoop:    return { "Loop (L)", say ("Clique nesta tarja para escolher o ponto onde o loop começa.", "Click this strip to choose the point where the loop starts.") };
        case tip::FixTiming:       return { "Fix Timing", say ("Grava o Time Scaling nos próprios tempos dos pontos e o devolve a 100%.", "Writes Time Scaling into the point times and returns it to 100%.") };
        case tip::RouterPage:      return { "Router", say ("Mostra as dez ligações de modulação.", "Shows the ten modulation connections.") };
        case tip::VectorPage:      return { "Vector", say ("Mostra o envelope que move o triângulo e o quadrado ao longo da nota.", "Shows the envelope that moves the triangle and the square along the note.") };
        case tip::Brand:           return { "ES3", say ("Clique para ver a versão, os criadores e a licença.", "Click to see the version, creators and licence.") };

        case tip::PresetName:      return { say ("Presets", "Presets"), say ("Clique para abrir a lista de presets, salvar, importar pastas e soundbanks e mudar o tamanho da janela.", "Click to open the preset list, save, import folders and soundbanks and change the window size.") };
        case tip::PresetArrows:    return { say ("Preset anterior e próximo", "Previous and next preset"), say ("Percorre os presets na ordem do menu.", "Steps through the presets in menu order.") };
        case tip::Bypass:          return { "Bypass", say ("Silencia o ES3 sem perder nada do que está ajustado.", "Silences ES3 without losing any setting.") };
        case tip::Compare:         return { "Compare", say ("Alterna entre o som editado e o preset como foi aberto.", "Switches between the edited sound and the preset as it was loaded.") };
        case tip::Copy:            return { "Copy", say ("Copia o som inteiro, para colar em outro ES3.", "Copies the whole sound, to paste into another ES3.") };
        case tip::Paste:           return { "Paste", say ("Cola o som copiado de outro ES3.", "Pastes the sound copied from another ES3.") };
        case tip::Advanced:        return { say ("Avançado", "Advanced"), say ("Alterna entre o sintetizador e os ajustes: qualidade, aliasing, aparência, idioma e pastas.", "Switches between the synthesizer and the settings: quality, aliasing, appearance, language and folders.") };
        case tip::SideChain:       return { "Side Chain", say ("Mostra se há áudio ligado à entrada auxiliar, usada pela fonte SideCh do Router.", "Shows whether audio is connected to the auxiliary input, used by the SideCh source in the Router.") };
        case tip::View:            return { "View", say ("Tamanho da janela.", "Window size.") };

        case tip::Quality:         return { say ("Qualidade", "Quality"), say ("Draft usa menos processador. Default equilibra. HQ é o mais limpo e usa mais. Vale para este ES3 e fica salvo no projeto.", "Draft uses less CPU. Default is balanced. HQ is the cleanest and uses more. Applies to this ES3 and is saved with the project.") };
        case tip::HqOffline:       return { say ("Exportar em HQ", "Export in HQ"), say ("Ao exportar a música, o ES3 usa a qualidade HQ, mesmo que você toque em Draft ou Default.", "When the song is exported, ES3 uses HQ quality even if you play in Draft or Default.") };
        case tip::Skin:            return { "Skin", say ("Cores do sintetizador: a clássica ou a escura.", "Colours of the synthesizer: classic or dark.") };
        case tip::TopBar:          return { say ("Barra superior", "Top bar"), say ("Só a barra de cima muda: a clássica ou a moderna, como no Logic atual.", "Only the top bar changes: the classic one, or a modern one like the current Logic.") };
        case tip::Language:        return { say ("Idioma", "Language"), say ("Muda os menus, os ajustes e as mensagens. O que está escrito no painel do sintetizador continua igual.", "Changes the menus, settings and messages. What is written on the synthesizer panel stays the same.") };
        case tip::TipWindow:       return { say ("Janela de ajuda", "Help window"), say ("Liga e desliga estas explicações, que aparecem quando o mouse fica parado sobre um controle.", "Turns these explanations on and off. They appear when the mouse rests on a control.") };
        case tip::Animations:      return { say ("Animações", "Animations"), say ("O giro dos filtros e o fechamento dos osciladores.", "The turning filters and the closing oscillators.") };
        case tip::Wheel:           return { say ("Roda do mouse", "Mouse wheel"), say ("Desligada, a roda não altera nenhum controle por acidente.", "When off, the wheel cannot change a control by accident.") };
        case tip::KnobSpeed:       return { say ("Velocidade dos botões", "Knob speed"), say ("Quanto o valor anda conforme você arrasta. Shift sempre dá o ajuste fino.", "How far the value moves as you drag. Shift always gives fine control.") };
        case tip::Voices:          return { say ("Vozes soando", "Voices sounding"), say ("Quantas notas estão soando agora, contando as que ainda estão terminando.", "How many notes are sounding now, including those still fading out.") };
        case tip::Load:            return { say ("Processador", "CPU"), say ("Quanto de um núcleo do processador este ES3 está usando. Compare enquanto troca entre Draft, Default e HQ.", "How much of one CPU core this ES3 is using. Compare it while switching between Draft, Default and HQ.") };
        case tip::Panic:           return { say ("Silenciar tudo", "All notes off"), say ("Interrompe qualquer nota presa.", "Stops any stuck note.") };
        case tip::Presets:         return { say ("Pasta de presets", "Preset folder"), say ("Cada pasta que você criar ali vira uma aba do menu. O que mudar no Explorador muda no ES3.", "Every folder you create there becomes a tab in the menu. Changes in Explorer show up in ES3.") };
        case tip::Digiwaves:       return { "Digiwaves", say ("As ondas importadas ficam em uma pasta sua. As do ES2, se importadas, passam a ser as ondas padrão.", "Imported waves live in a folder of yours. The ES2 ones, once imported, become the default waves.") };
        default: break;
    }
    return {};
}

// ==================================================================== janela
void TipView::show (int newKey, const Tip& tip, Point mouse, const String& value)
{
    shown = newKey;
    content = tip;
    current = value;
    if (content.title.isEmpty()) { setVisible (false); return; }

    juce::Image dummy (juce::Image::ARGB, 1, 1, true);
    Graphics g (dummy);
    const float h = std::ceil (19.0f + paragraph (g, content.body, { 0, 0, kTextWidth, 0 }, 6.2f, 11.6f, {}, Face::Vector, false) + 6.0f), w = kTextWidth + 16.0f;
    const float x = juce::jlimit (3.0f, (float) kWidth - w - 5.0f, std::round (mouse.x + 12.0f));
    const float y = mouse.y + 20.0f + h > (float) kHeight - 4.0f ? mouse.y - h - 10.0f : mouse.y + 20.0f;
    setBounds (Rect (x, std::round (juce::jmax (3.0f, y)), w + 3.0f, h + 4.0f).toNearestInt());
    setVisible (true);
    toFront (false);
    repaint();
}

void TipView::paint (Graphics& g)
{
    const Pixels px (g);
    const float one = px.line (1.0f);
    const auto r = getLocalBounds().toFloat().withTrimmedRight (3.0f).withTrimmedBottom (4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (r.translated (1.6f, 2.4f), 4.0f);
    g.setColour (Colour (0xff2f93ab));
    g.fillRoundedRectangle (r, 4.0f);
    g.setGradientFill (juce::ColourGradient (Colour (0xff06303f), 0, 0, Colour (0xff021924), 0, r.getHeight(), false));
    g.fillRoundedRectangle (r.reduced (one), 3.4f);
    const float room = current.isNotEmpty() ? juce::jmin (80.0f, textWidth (current, 6.4f, Face::Vector)) : 0.0f;
    text (g, content.title, { 8.0f, 10.5f }, 6.8f, Colour (0xff9be04a), Face::VectorBold, Align::Left, 0.0f, kTextWidth - room - 8.0f);
    if (room > 0.0f) text (g, current, { 8.0f + kTextWidth, 10.5f }, 6.4f, Colour (0xffe2e33c), Face::Vector, Align::Right, 0.0f, 80.0f);
    paragraph (g, content.body, { 8.0f, 19.0f, kTextWidth, 0 }, 6.2f, 11.6f, Colour (0xffd5e4ea), Face::Vector);
}

} // namespace ui
