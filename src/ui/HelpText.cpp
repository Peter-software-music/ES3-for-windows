// O texto do manual, nas duas linguas. As explicacoes dos parametros sao as mesmas das dicas (Tips.cpp).
#include "Help.h"

#include "ES3Assets.h"
#include "Tips.h"
#include "presets/Family.h"

namespace ui
{

namespace P = es3::P;

namespace
{
struct Name                                             // aceita um texto ja traduzido ou um igual nas duas linguas
{
    Name (const String& s) : text (s) {}
    Name (const char* s) : text (utf8 (s)) {}
    String text;
};

struct Topic
{
    explicit Topic (String title) { t.title = std::move (title); }
    Topic& head (const char* pt, const char* en)                                  { t.items.push_back ({ HelpItem::Heading, say (pt, en), {} }); return *this; }
    Topic& text (const char* pt, const char* en)                                  { t.items.push_back ({ HelpItem::Text, {}, say (pt, en) }); return *this; }
    Topic& entry (const Name& name, const char* pt, const char* en)               { t.items.push_back ({ HelpItem::Entry, name.text, say (pt, en) }); return *this; }
    Topic& entry (const char* pt, const char* en, const char* bodyPt, const char* bodyEn) { return entry (say (pt, en), bodyPt, bodyEn); }
    Topic& control (const Name& name, int tipKey)                                 { t.items.push_back ({ HelpItem::Entry, name.text, tipFor (tipKey).body }); return *this; }
    HelpTopic t;
};

HelpTopic start()
{
    Topic t (say ("Primeiros passos", "Getting started"));
    t.text ("O ES3 é um sintetizador inspirado no ES2 clássico: três osciladores, dois filtros, três envelopes, dois LFOs, dez ligações de modulação e um envelope vetorial. Esta ajuda explica cada parte e cada controle.",
            "ES3 is a synthesizer inspired by the classic ES2: three oscillators, two filters, three envelopes, two LFOs, ten modulation connections and a vector envelope. This help explains every section and every control.");
    t.head ("Tocar", "Playing")
     .entry ("Como plugin", "As a plugin", "Coloque o ES3 em uma pista de instrumento do seu programa de música e toque pelo teclado MIDI, ou pelas notas gravadas na pista.",
             "Place ES3 on an instrument track of your music program and play it from a MIDI keyboard, or from the notes recorded on the track.")
     .entry ("Como programa", "As a program", "Abra o ES3 pelo Menu Iniciar. Toque com um teclado MIDI ou com o teclado desenhado na parte de baixo da janela, usando o mouse.",
             "Open ES3 from the Start menu. Play with a MIDI keyboard or with the keyboard drawn at the bottom of the window, using the mouse.")
     .entry ("Presets", "Presets", "As setas ao lado do nome passam de um som para outro. Clique no nome para ver a lista inteira.",
             "The arrows beside the name step from one sound to the next. Click the name to see the whole list.");
    t.head ("Mexer nos controles", "Using the controls")
     .entry ("Arrastar", "Drag", "Para cima ou para baixo, muda o valor. O número aparece logo abaixo do controle. Se o mouse passar do fim do curso, o controle espera ele voltar.",
             "Up or down changes the value. The number appears just below the control. If the mouse goes past the end of the range, the control waits for it to come back.")
     .entry ("Shift", "Shift", "Segure enquanto arrasta para o ajuste fino.", "Hold it while dragging for fine control.")
     .entry ("Duplo clique", "Double-click", "Volta ao valor padrão. Nos visores, abre uma caixa para digitar o valor.", "Returns to the default value. On the displays, opens a box to type the value.")
     .entry ("Botão direito", "Right-click", "Digitar, copiar e colar valores, e abrir o menu de automação do programa de música.", "Type, copy and paste values, and open the automation menu of the music program.")
     .entry ("Roda do mouse", "Mouse wheel", "Muda o controle que está sob o mouse. Pode ser desligada em Avançado.", "Changes the control under the mouse. It can be turned off in Advanced.")
     .entry ("Parar o mouse", "Rest the mouse", "Mostra a explicação do controle. Com uma explicação aberta, a do controle seguinte aparece na hora.",
             "Shows the explanation of the control. While one is open, the next control shows its own at once.")
     .entry ("Desfazer e Refazer", "Undo and Redo", "Os botões da barra moderna voltam e repetem as mudanças feitas na janela. Os mesmos comandos estão no botão direito de cada controle.",
             "The buttons of the modern top bar take back and repeat the changes made in the window. The same commands are in the right-click menu of every control.")
     .entry ("Comparar", "Compare", "Acende quando o som foi mudado. Alterna entre ele e o preset como foi aberto.", "Lights up when the sound has been changed. Switches between it and the preset as it was loaded.");
    t.head ("Sortear sons", "Random sounds")
     .control ("RND", tip::Random)
     .control ("RND Int", tip::RandomAmount)
     .control (say ("Grupo", "Group"), tip::RandomGroup);
    return t.t;
}

HelpTopic path()
{
    Topic t (say ("O caminho do som", "Signal path"));
    t.text ("Cada nota passa por estas etapas, na ordem do painel:", "Each note goes through these stages, in the order of the panel:")
     .entry ("1. Osciladores", "1. Oscillators", "Três geradores de onda. O número verde de cada um liga e desliga.", "Three waveform generators. The green number of each one turns it on and off.")
     .entry ("2. Triângulo", "2. Triangle", "Define quanto de cada oscilador segue adiante. No centro, os três têm o mesmo volume.", "Sets how much of each oscillator goes on. At the centre, all three have the same level.")
     .entry ("3. Filtros", "3. Filters", "Dois filtros, um depois do outro (series) ou lado a lado (parallel). O Drive engrossa o som dentro deles.",
             "Two filters, one after the other (series) or side by side (parallel). Drive thickens the sound inside them.")
     .entry ("4. ENV 3", "4. ENV 3", "Abre e fecha o volume da nota: é o envelope que faz o som começar e terminar.", "Opens and closes the level of the note: the envelope that makes the sound start and end.")
     .entry ("5. Sine Level", "5. Sine Level", "Soma uma senoide que não passa pelos filtros, para reforçar os graves.", "Adds a sine that bypasses the filters, to strengthen the low end.")
     .entry ("6. Efeitos", "6. Effects", "Distortion e, depois dela, Chorus, Flanger ou Phaser. Valem para o som inteiro.", "Distortion and, after it, Chorus, Flanger or Phaser. They act on the whole sound.")
     .entry ("7. Volume", "7. Volume", "O volume final.", "The final level.");
    t.head ("O que move o som", "What moves the sound")
     .text ("Sem modulação, o som fica parado. Quem dá movimento são os LFOs, os envelopes, o teclado e os controles MIDI. O Router liga cada um deles ao parâmetro que você quiser. O Vector move a mistura dos osciladores e mais dois parâmetros ao longo da nota.",
            "Without modulation the sound stands still. LFOs, envelopes, the keyboard and MIDI controllers give it movement. The Router connects each of them to the parameter you want. The Vector moves the oscillator mix and two more parameters along the note.");
    return t.t;
}

HelpTopic oscillators()
{
    Topic t (say ("Osciladores", "Oscillators"));
    t.text ("Os três osciladores têm os mesmos controles. O 2 e o 3 podem ser sincronizados ao 1, e o 2 pode modular a frequência do 1 (FM) ou ser multiplicado por ele (Ring).",
            "The three oscillators have the same controls. 2 and 3 can be synced to 1, and 2 can modulate the frequency of 1 (FM) or be multiplied by it (Ring).");
    t.control ("1  2  3", P::Osc1On)
     .control (say ("Botão com anel", "Ring knob"), P::Osc1Coarse)
     .control (say ("Visor da direita", "Right display"), P::Osc1Fine)
     .control (say ("Onda do 1", "Wave of 1"), P::Osc1Wave)
     .control (say ("Onda do 2", "Wave of 2"), P::Osc2Wave)
     .control (say ("Onda do 3", "Wave of 3"), P::Osc3Wave)
     .control ("Digiwave", P::Osc1Digi)
     .control (say ("Triângulo", "Triangle"), tip::Triangle)
     .control ("Osc Start", P::OscStart)
     .control ("Aliasing", P::Aliasing);
    t.head ("Sons especiais", "Special sounds")
     .entry ("FM", "No oscilador 1, vá além da senoide. Quanto mais perto de FM, mais o oscilador 2 modula o 1. A onda e a afinação do 2 definem o timbre: experimente 12, 19 ou 24 semitons.",
             "On oscillator 1, go past the sine. The closer to FM, the more oscillator 2 modulates 1. The wave and tuning of 2 define the timbre: try 12, 19 or 24 semitones.")
     .entry ("Sync", "Nas ondas em sync do 2 e do 3, a onda recomeça junto com a do 1. Suba a afinação delas, ou mova essa afinação com um envelope pelo Router, para o som rasgado clássico.",
             "With the sync waves of 2 and 3, the wave restarts together with that of 1. Raise their pitch, or move it with an envelope through the Router, for the classic tearing sound.")
     .entry ("Ring", "No oscilador 2. Afinações sem relação simples com o 1 dão sons de sino e de metal.", "On oscillator 2. Tunings with no simple relation to 1 give bell and metal sounds.")
     .entry (say ("Largura do pulso", "Pulse width"), "No 2 e no 3, depois da quadrada, o pulso fica mais fino. Ligue um LFO lento a Osc2Wave ou Osc3Wave no Router para o som largo de cordas (PWM).",
             "On 2 and 3, past the square, the pulse gets thinner. Connect a slow LFO to Osc2Wave or Osc3Wave in the Router for the wide string sound (PWM).")
     .entry ("Noise", "O ruído do oscilador 3. No Router, Osc3Wave deixa o ruído mais escuro ou mais claro.", "The noise of oscillator 3. In the Router, Osc3Wave makes the noise darker or brighter.");
    return t.t;
}

HelpTopic filters()
{
    Topic t (say ("Filtros", "Filters"));
    t.control ("Filter", P::FltOn)
     .control ("series / parallel", P::FltSeries)
     .control ("Blend", P::FltBlend)
     .control ("Drive", P::FltDrive)
     .control ("Flt Reset", P::FltReset);
    t.head ("Filtro 1", "Filter 1")
     .control (say ("Tipo", "Type"), P::Flt1Mode)
     .control ("Cut", P::Flt1Cut)
     .control ("Res", P::Flt1Res);
    t.head ("Filtro 2", "Filter 2")
     .control ("12, 18, 24 dB", P::Flt2Slope)
     .control ("Fat", P::Flt2Fat)
     .control ("Cut", P::Flt2Cut)
     .control ("Res", P::Flt2Res)
     .control ("FM", P::Flt2Fm);
    t.head ("Banda da ressonância", "Resonance band")
     .text ("Clique em Res com o botão direito e abra Banda. Cada filtro tem a sua, e o desenho dela aparece no meio do botão.", "Right-click Res and open Band. Each filter has its own, and its drawing shows in the middle of the knob.")
     .entry (say ("Automática", "Automatic"), "Um pico no corte. Só com o Cut no máximo, vira um shelf: toda a faixa de 8,5 a 20 kHz sobe por igual, até 24 dB. Perto do fim do curso surgem os erros digitais.",
             "A peak at the cutoff. Only with Cut at maximum, it becomes a shelf: the whole 8.5 to 20 kHz range rises evenly, up to 24 dB. Near the end of its travel come the digital errors.")
     .entry (say ("Pico largo", "Wide peak"), "Uma montanha larga em torno do corte, até 13 kHz.", "A wide hill around the cutoff, up to 13 kHz.")
     .entry (say ("Pico estreito", "Narrow peak"), "Uma montanha estreita em torno do corte, até 13 kHz.", "A narrow hill around the cutoff, up to 13 kHz.")
     .entry ("Shelf", "Tudo acima de 8 kHz sobe por igual, em qualquer posição do Cut.", "Everything above 8 kHz rises evenly, wherever Cut is.");
    t.head ("Correntes", "Chains")
     .text ("Os desenhos de corrente entre os botões movem dois controles de uma vez.", "The chain drawings between the knobs move two controls at once.")
     .control ("Cut 1 + Cut 2", tip::ChainCuts)
     .control ("Cut + Res", tip::ChainOne);
    return t.t;
}

HelpTopic envelopes()
{
    Topic t (say ("Envelopes", "Envelopes"));
    t.text ("Um envelope é um movimento que começa quando a tecla é pressionada. A ENV 3 controla sempre o volume da nota. A ENV 1 e a ENV 2 só agem quando são escolhidas como fonte no Router; a ENV 2 costuma abrir e fechar os filtros.",
            "An envelope is a movement that starts when the key is pressed. ENV 3 always controls the level of the note. ENV 1 and ENV 2 only act when chosen as a source in the Router; ENV 2 usually opens and closes the filters.");
    t.head ("ENV 2 e ENV 3", "ENV 2 and ENV 3")
     .control ("A", P::Env3AtkMin)
     .control ("D", P::Env3Dec)
     .control ("S", P::Env3Sus)
     .control ("Time", P::Env3SusTime)
     .control ("R", P::Env3Rel)
     .control ("Vel (ENV 2)", P::Env2Vel)
     .control ("Vel (ENV 3)", P::Env3Vel);
    t.head ("ENV 1", "ENV 1")
     .control ("A", P::Env1AtkMin)
     .control ("D / R", P::Env1Dec)
     .control (say ("A letra D ou R", "The letter D or R"), P::Env1Release)
     .control ("Poly, Mono, Retrig", P::Env1Mode);
    return t.t;
}

HelpTopic lfos()
{
    Topic t ("LFOs");
    t.text ("Um LFO é uma onda lenta que fica repetindo. Sozinho não muda nada: escolha LFO1 ou LFO2 como fonte no Router. No som inicial, a roda de modulação já aumenta o vibrato do LFO 1.",
            "An LFO is a slow, repeating wave. On its own it changes nothing: choose LFO1 or LFO2 as a source in the Router. In the initial sound, the modulation wheel already increases the vibrato of LFO 1.");
    t.head ("LFO 1", "LFO 1").control ("EG", P::Lfo1Eg).control ("Rate", P::Lfo1Rate);
    t.head ("LFO 2", "LFO 2").control ("Rate", P::Lfo2Rate);
    t.head ("Os dois", "Both").control ("Wave", P::Lfo1Wave);
    return t.t;
}

HelpTopic router()
{
    Topic t ("Router");
    t.text ("São dez ligações iguais, uma por coluna. Em cada uma, a fonte (Source) move o alvo (Target), e o via, se houver, controla a intensidade.",
            "Ten identical connections, one per column. In each one, the Source moves the Target, and the via, if any, controls the depth.");
    t.control ("Target", P::router (0, P::RTarget))
     .control ("via", P::router (0, P::RVia))
     .control ("Source", P::router (0, P::RSource))
     .control (say ("Triângulo", "Triangle"), P::router (0, P::RInt))
     .control (say ("Triângulo dividido", "Split triangle"), P::router (0, P::RViaInt))
     .control ("inv", P::router (0, P::RInv))
     .control ("b/p", P::router (0, P::RBypass));
    t.head ("Fontes", "Sources")
     .entry ("LFO1, LFO2", "Ondas lentas que se repetem. O LFO 1 recomeça a cada nota; o LFO 2 é o mesmo para todas.", "Slow waves that repeat. LFO 1 restarts on every note; LFO 2 is the same one for all of them.")
     .entry ("ENV1, ENV2, ENV3", "O movimento de cada envelope, do começo ao fim da nota.", "The movement of each envelope, from the start to the end of the note.")
     .entry ("Pad-X, Pad-Y", "A posição no quadrado XY.", "The position in the XY square.")
     .entry ("Max", "Um valor fixo, no máximo. Útil para somar uma quantidade parada ou para usar com um via.", "A fixed value, at maximum. Useful to add a constant amount or to use with a via.")
     .entry ("Kybd, Velo", "A tecla tocada, contada a partir de C3, e a força com que ela foi tocada.", "The key played, counted from C3, and how hard it was played.")
     .entry ("Bender, ModWhl, Touch", "Pitch Bend, roda de modulação e pressão do teclado (aftertouch). Whl+To soma a roda e a pressão.", "Pitch Bend, modulation wheel and keyboard pressure (aftertouch). Whl+To adds the wheel and the pressure.")
     .entry ("Ctrl A-F", "Seis controles MIDI à sua escolha, na faixa de baixo do painel.", "Six MIDI controllers of your choice, in the bottom strip of the panel.")
     .entry ("RndN01, RndN02", "Um sorteio a cada nota. O RndN02 desliza com o Glide.", "A random value for each note. RndN02 slides with Glide.")
     .entry ("SideCh", "O volume do áudio ligado à entrada Side Chain do plugin.", "The level of the audio connected to the plugin's Side Chain input.");
    t.head ("Alvos", "Targets")
     .entry ("Pitch123, Pitch 1-3, Detune", "A afinação dos três osciladores, de um deles, ou a distância entre eles.", "The tuning of the three oscillators, of one of them, or the distance between them.")
     .entry ("OscWaves, Osc1Wave…", "A forma de onda: largura do pulso, FM, cor do ruído, posição na lista de Digiwaves.", "The waveform: pulse width, FM, colour of the noise, position in the Digiwave list.")
     .entry ("OscWaveB, Osc1WaveB…", "A passagem entre Digiwaves, suave ou por degraus. No oscilador 1 em FM, multiplica a FM.", "The transition between Digiwaves, smooth or stepped. On oscillator 1 in FM, it multiplies the FM.")
     .entry ("SineLev1, OscLScle, Osc1Levl…", "O volume da senoide extra, da soma dos osciladores ou de um deles.", "The level of the extra sine, of the sum of the oscillators or of one of them.")
     .entry ("Cutoff, Reso, LPF FM, FltBlend", "Corte e ressonância de cada filtro, FM do filtro 2 e o equilíbrio entre os filtros. Cut 1+2 move os dois cortes juntos; Cut1inv2, em sentidos opostos.",
             "Cutoff and resonance of each filter, FM of filter 2 and the balance between the filters. Cut 1+2 moves both cutoffs together; Cut1inv2 moves them in opposite directions.")
     .entry ("Amp, Pan", "O volume da nota e a posição entre esquerda e direita.", "The level of the note and its position between left and right.")
     .entry ("Lfo1Rate, Env2…, Env3…, Glide", "Velocidades e tempos. Com 1.00 ficam dez vezes maiores.", "Speeds and times. At 1.00 they become ten times larger.");
    return t.t;
}

HelpTopic vector()
{
    Topic t ("Vector");
    t.text ("O Vector é um envelope de até 16 pontos. Cada ponto guarda uma posição no triângulo de mistura e outra no quadrado XY; enquanto a nota soa, o ES3 vai de um ponto ao outro. Para editar, selecione um ponto e mova o triângulo ou o quadrado.",
            "The Vector is an envelope of up to 16 points. Each point holds a position in the mix triangle and another in the XY square; while the note sounds, ES3 travels from point to point. To edit, select a point and move the triangle or the square.");
    t.head ("Pontos", "Points")
     .control (say ("Linha de pontos", "Line of points"), tip::EnvelopePoints)
     .control (say ("Tempos", "Times"), P::Point0)
     .control ("S", tip::EnvelopeSustain)
     .control ("L", tip::EnvelopeLoop);
    t.head ("Controles", "Controls")
     .control ("Vector Mode", P::VecMode)
     .control ("Solo Point", P::VecSolo)
     .control ("Env Mode", P::VecEnvMode)
     .control ("Curve", P::VecCurve)
     .control ("Loop Mode", P::VecLoopMode)
     .control ("Loop Rate", P::VecLoopRate)
     .control ("Loop Count", P::VecLoopCount)
     .control ("Loop Smooth", P::VecLoopSmooth)
     .control ("Time Scaling", P::VecTimeScale)
     .control ("Fix Timing", tip::FixTiming);
    t.head ("Triângulo e quadrado", "Triangle and square")
     .control (say ("Triângulo", "Triangle"), tip::Triangle)
     .control (say ("Quadrado XY", "XY square"), tip::Square)
     .control ("X Target", P::VecXTarget)
     .control ("Y Target", P::VecYTarget)
     .control ("X Int, Y Int", P::VecXInt)
     .text ("Enquanto você arrasta, os cantos do triângulo mostram a porcentagem de cada oscilador, e o quadrado mostra os valores de X e Y, de -1.00 a 1.00.",
            "While you drag, the corners of the triangle show the percentage of each oscillator, and the square shows the values of X and Y, from -1.00 to 1.00.");
    return t.t;
}

HelpTopic output()
{
    Topic t (say ("Saída e efeitos", "Output and effects"));
    t.control ("Volume", P::Volume)
     .control ("Sine Level", P::SineLevel);
    t.head ("Distortion", "Distortion")
     .control ("Distortion", P::DistAmount)
     .control ("Tone", P::DistTone)
     .control ("Soft / Hard", P::DistHard);
    t.head ("Chorus, Flanger, Phaser", "Chorus, Flanger, Phaser")
     .control (say ("Tipo", "Type"), P::ModFxType)
     .control ("Intensity", P::ModFxIntensity)
     .control ("Speed", P::ModFxSpeed);
    return t.t;
}

HelpTopic keyboard()
{
    Topic t (say ("Teclado e afinação", "Keyboard and tuning"));
    t.control ("poly, mono, legato", P::KeyMode)
     .control ("Voices", P::Voices)
     .control ("unison", P::Unison)
     .control ("Tune", P::Tune)
     .control ("Analog", P::Analog)
     .control ("CBD", P::Cbd)
     .control ("Glide", P::Glide)
     .control (say ("Bend range, para cima", "Bend range, up"), P::BendUp)
     .control (say ("Bend range, para baixo", "Bend range, down"), P::BendDown)
     .control (say ("Transposição", "Transpose"), P::Transpose);
    return t.t;
}

HelpTopic macros()
{
    Topic t (say ("Macros e MIDI", "Macros and MIDI"));
    t.text ("A faixa de baixo do painel tem três botões.", "The bottom strip of the panel has three buttons.")
     .control ("Macro", tip::MacroStrip)
     .control ("MIDI", tip::MidiStrip)
     .control ("Macro only", tip::MacroOnly);
    t.head ("Os macros", "The macros")
     .text ("Um macro muda vários parâmetros de uma vez, sem mexer nos botões deles. No centro, não muda nada. Duplo clique devolve o macro ao centro.",
            "A macro changes several parameters at once, without moving their knobs. At the centre it changes nothing. Double-click returns the macro to the centre.");
    for (const auto& [name, p] : std::initializer_list<std::pair<const char*, int>> { { "Detune", P::MacroDetune }, { "Wave", P::MacroWave }, { "Cutoff", P::MacroCutoff }, { "Reso", P::MacroReso },
             { "Mod", P::MacroMod }, { "Atk", P::MacroAttack }, { "Dec", P::MacroDecay }, { "Sus", P::MacroSustain }, { "Rel", P::MacroRelease } })
        t.control (name, p);
    t.entry ("Vol", "O mesmo Volume da saída.", "The same as the output Volume.");
    t.head ("Associar um controle MIDI", "Assigning a MIDI controller")
     .entry ("1. Learn", "Com a faixa em MIDI, clique em uma letra e escolha Learn. Mova o botão, o fader ou a roda do seu teclado: o ES3 reconhece o controle.",
             "With the strip in MIDI mode, click a letter and choose Learn. Move the knob, fader or wheel of your keyboard: ES3 recognises the controller.")
     .entry ("2. Router", "Use a letra escolhida (Ctrl A a Ctrl F) como Source ou como via de uma ligação.", "Use the chosen letter (Ctrl A to Ctrl F) as the Source or the via of a connection.")
     .entry (say ("Automação", "Automation"), "Todos os parâmetros, inclusive os macros, também aparecem na lista de automação do programa de música.", "Every parameter, macros included, also appears in the automation list of the music program.");
    return t.t;
}

HelpTopic presets()
{
    Topic t ("Presets");
    t.text ("Clique no nome do preset, na barra superior, para abrir o menu.", "Click the preset name, in the top bar, to open the menu.")
     .entry ("Próximo, Anterior", "Next, Previous", "Percorrem os presets na ordem do menu, como as setas da barra.", "Step through the presets in menu order, like the arrows of the bar.")
     .entry ("Copiar, Colar", "Copy, Paste", "Levam o som inteiro de um ES3 para outro.", "Take the whole sound from one ES3 to another.")
     .entry ("Carregar", "Load", "Abre um arquivo .es3 ou um .pst salvo no Logic. Também funciona arrastar o arquivo para a janela.", "Opens an .es3 file or a .pst saved in Logic. Dragging the file onto the window works too.")
     .entry ("Salvar", "Save", "Grava por cima do preset aberto. Se o som ainda não tem um arquivo, pergunta onde salvar.", "Overwrites the open preset. If the sound does not have a file yet, it asks where to save.")
     .entry ("Salvar como", "Save as", "Em .es3, em .pst para o Logic, ou como preset padrão: o som com que cada ES3 novo começa.", "As .es3, as .pst for Logic, or as the default preset: the sound every new ES3 starts with.")
     .entry ("Soundbanks", "Um soundbank é uma pasta de presets com um nome. Crie um, guarde sons nele e exporte tudo em um arquivo .es3bank para outra pessoa importar.",
             "A soundbank is a named folder of presets. Create one, store sounds in it and export it all to one .es3bank file for someone else to import.")
     .entry ("Importar", "Import", "Traz uma pasta de presets, arquivos, um ZIP ou um soundbank. Restaurar os presets de fábrica devolve os que foram apagados ou mudados.",
             "Brings in a preset folder, files, a ZIP or a soundbank. Restore the factory presets brings back the ones that were deleted or changed.")
     .entry ("Mostrar a pasta do usuário", "Show the user folder", "Abre a pasta Documentos > ES3 no Explorador de Arquivos.", "Opens the Documents > ES3 folder in File Explorer.")
     .entry ("Init", "Volta ao som inicial, simples, para começar do zero.", "Goes back to the simple initial sound, to start from scratch.");
    t.head ("Os arquivos", "The files")
     .text ("Os presets são arquivos comuns, em Documentos > ES3 > Presets. O menu é um espelho dessa pasta: criar, renomear, mover ou apagar pastas e arquivos no Explorador muda o menu em cerca de dois segundos. Isso vale também para as duas pastas de presets de fábrica, que são suas para editar: a primeira mostra cada recurso do ES3; Factory presets 2 traz sons para pop, eletropop, eurodance e trance.",
            "Presets are ordinary files, in Documents > ES3 > Presets. The menu mirrors that folder: creating, renaming, moving or deleting folders and files in Explorer changes the menu in about two seconds. This also applies to the two factory preset folders, which are yours to edit: the first one shows each feature of ES3; Factory presets 2 has sounds for pop, electropop, eurodance and trance.");
    t.head ("Presets do ES2", "ES2 presets")
     .text ("O ES3 abre arquivos .pst que você salvou no seu Mac e converte o som para o mais próximo que consegue. Ele avisa quando algo não tem equivalente e grava um relatório em Documentos > ES3. No Mac, eles costumam ficar em Música > Audio Music Apps > Plug-In Settings > ES2.",
            "ES3 opens .pst files you saved on your Mac and converts the sound as closely as it can. It tells you when something has no equivalent and writes a report in Documents > ES3. On the Mac they are usually in Music > Audio Music Apps > Plug-In Settings > ES2.");
    t.head ("Presets RX1, RXM, RXP, RXE e RFM2", "RX1, RXM, RXP, RXE and RFM2 presets")
     .text ("Os .pst de outros cinco sintetizadores clássicos do Logic também abrem, do mesmo jeito. No ES3 eles têm nomes próprios: RX1, RXM (mono), RXP (poly), RXE (ensemble) e RFM2 (FM). Os osciladores são os do ES3, com as ondas escolhidas em Avançado.",
            "The .pst files of five other classic Logic synthesizers open the same way. In ES3 they have names of their own: RX1, RXM (mono), RXP (poly), RXE (ensemble) and RFM2 (FM). The oscillators are ES3's, with the waves chosen in Advanced.")
     .text ("Ao abrir um deles, a tela muda para a UI daquele sintetizador: um painel só com os controles que ele tem. Edição avançada mostra o mesmo som no painel completo do ES3, e Voltar deixa o painel do ES3 até o próximo preset.",
            "When you open one of them, the screen changes to the UI of that synthesizer: a panel with only the controls it has. Advanced edit shows the same sound on the full ES3 panel, and Back keeps the ES3 panel until the next preset.")
     .text ("A porcentagem estima quanto do comportamento de cada um o ES3 reproduz. Ela vem da comparação dos controles, um a um, com a documentação pública, não de medidas do som original.",
            "The percentage estimates how much of the behaviour of each one ES3 reproduces. It comes from comparing the controls, one by one, with the public documentation, not from measurements of the original sound.");
    for (auto s : { es3::Synth::Rx1, es3::Synth::RxM, es3::Synth::RxP, es3::Synth::RxE, es3::Synth::Rfm2 })
        t.t.items.push_back ({ HelpItem::Entry, es3::synthInfo (s).name, String (es3::familyLikeness (s)) + say ("% de semelhança estimada.", "% estimated similarity.") });
    t.head ("Escolher a UI", "Choosing the UI")
     .text ("As UIs do RX1, RXM, RXP, RXE e RFM2 também servem para criar os seus presets. Cada uma é liberada quando você importa presets daquele sintetizador, recentes ou antigos: um só já basta. Até lá, ela aparece com um cadeado.",
            "The UIs of RX1, RXM, RXP, RXE and RFM2 can also be used to create your own presets. Each one is unlocked when you import presets of that synthesizer, recent or old: a single one is enough. Until then it shows a padlock.")
     .entry ("Trocar", "Changing", "Em Avançado > Aparência, avisos e mouse, a linha UI tem um botão para cada uma. Trocar de UI não muda o som.",
             "In Advanced > Appearance, notices and mouse, the UI row has a button for each one. Changing the UI does not change the sound.")
     .entry ("Começar um som", "Starting a sound", "Init mantém a UI que está na tela e começa pelo som inicial dela. Use-o antes de criar um preset: em um som feito em outra UI, alguns controles podem não ter efeito.",
             "Init keeps the UI on the screen and starts from its initial sound. Use it before creating a preset: with a sound made on another UI, some controls may have no effect.")
     .entry ("Salvar", "Saving", "Cada preset guarda a UI em que foi salvo, e um soundbank leva essa informação junto. Quem abrir o preset vê a mesma UI.",
             "Every preset stores the UI it was saved with, and a soundbank carries that along. Whoever opens the preset sees the same UI.")
     .entry ("Voltar", "Back", "Devolve o painel do ES3. Com a UI escolhida por você, é o único botão que aparece; Edição avançada surge quando é o preset que traz a UI.",
             "Returns to the ES3 panel. With a UI you chose yourself, it is the only button shown; Advanced edit appears when it is the preset that brings the UI.")
     .entry ("Mudar UI ao trocar preset", "Change UI when the preset changes", "Ligado, cada preset abre com a UI dele. Desligado, a UI que está na tela continua.", "When on, each preset opens with its own UI. When off, the UI on the screen stays.");
    return t.t;
}

HelpTopic digiwaves()
{
    Topic t ("Digiwaves");
    t.text ("As Digiwaves são ondas digitais curtas que os osciladores podem tocar no lugar das ondas clássicas. O ES3 tem 100 ondas próprias e aceita as que você importar.",
            "Digiwaves are short digital waves the oscillators can play instead of the classic waveforms. ES3 has 100 waves of its own and accepts the ones you import.");
    t.head ("Escolher", "Choosing")
     .text ("Gire o botão de onda até a Digiwave e clique no nome dela para ver a lista. Arrastar o nome percorre as ondas da mesma pasta.",
            "Turn the wave knob to Digiwave and click its name to see the list. Dragging the name steps through the waves of the same folder.");
    t.head ("Importar", "Importing")
     .entry ("Arquivos", "Files", "WAV ou AIFF com um único ciclo da onda. Arraste os arquivos, a pasta ou o ZIP para a janela, ou use Avançado > Presets e Digiwaves.",
             "WAV or AIFF with a single cycle of the wave. Drag the files, the folder or the ZIP onto the window, or use Advanced > Presets and Digiwaves.")
     .entry ("Ondas do ES2", "ES2 waves", "Se você gerou os arquivos das Digiwaves do seu ES2, o ES3 as reconhece pelos nomes. Elas passam a ser as Digiwaves padrão, e os presets .pst usam a onda certa.",
             "If you generated the files of your ES2 Digiwaves, ES3 recognises them by name. They become the default Digiwaves, and .pst presets use the right wave.")
     .entry ("Ondas básicas", "Basic waves", "Arquivos chamados sine, triangle, saw, square ou pulse não entram na lista: eles tomam o lugar das ondas básicas do próprio ES3, em todos os presets. Para voltar às do ES3: Avançado > Ondas dos osciladores.",
             "Files called sine, triangle, saw, square or pulse do not go into the list: they take the place of ES3's own basic waves, in every preset. To go back to the ES3 ones: Advanced > Oscillator waves.");
    t.head ("As ondas nativas", "The native waves")
     .text ("As 100 ondas do ES3 também são arquivos, em Documentos > ES3 > Digiwaves > Digiwaves do ES3. Edite ou troque um deles, mantendo o nome, e a onda muda em todos os presets que a usam. Mover, renomear ou apagar muda a lista. Para voltar ao começo: Restaurar as Digiwaves nativas, no menu das Digiwaves.",
            "The 100 ES3 waves are files too, in Documents > ES3 > Digiwaves > ES3 Digiwaves. Edit or replace one of them, keeping its name, and the wave changes in every preset that uses it. Moving, renaming or deleting changes the list. To start over: Restore the native Digiwaves, in the Digiwave menu.");
    t.head ("Os seus arquivos", "Your files")
     .text ("As ondas importadas ficam em Documentos > ES3 > Digiwaves, no seu computador, e não são enviadas a lugar nenhum. Importe apenas arquivos que você gerou ou que tem o direito de usar.",
            "Imported waves stay in Documents > ES3 > Digiwaves, on your computer, and are not sent anywhere. Import only files that you generated or have the right to use.");
    return t.t;
}

HelpTopic advanced()
{
    Topic t (say ("Avançado", "Advanced"));
    t.text ("O botão Avançado, na barra superior, troca o painel pelos ajustes. Qualidade, Aliasing, velocidade, camadas e transposição ficam salvos no projeto; o resto vale para todas as janelas do ES3 neste computador.",
            "The Advanced button, in the top bar, switches the panel to the settings. Quality, Aliasing, velocity, layers and transpose are saved with the project; the rest applies to every ES3 window on this computer.");
    t.head ("Som", "Sound")
     .control (say ("Qualidade", "Quality"), tip::Quality)
     .control (say ("Exportar em HQ", "Export in HQ"), tip::HqOffline)
     .control ("Aliasing", P::Aliasing)
     .control (say ("Ondas dos osciladores", "Oscillator waves"), tip::OscWaves)
     .control (say ("Velocidade > volume", "Velocity > volume"), P::VelVolume)
     .control (say ("Velocidade > panorama", "Velocity > pan"), P::VelPan)
     .control (say ("Camadas do Osc 1", "Osc 1 layers"), P::LayerTriangle)
     .control (say ("Transposição", "Transpose"), P::Transpose)
     .control (say ("Vozes soando", "Voices sounding"), tip::Voices)
     .control (say ("Processador", "CPU"), tip::Load)
     .control (say ("Silenciar tudo", "All notes off"), tip::Panic)
     .control (say ("Relatar um problema", "Report a problem"), tip::Report)
     .control (say ("Salvar como padrão", "Save as default"), tip::SaveDefaults);
    t.head ("Aparência, avisos e mouse", "Appearance, notices and mouse")
     .control ("Skin", tip::Skin)
     .control ("UI", tip::ChooseFace)
     .control (say ("Mudar UI ao trocar preset", "Change UI when the preset changes"), tip::FollowPreset)
     .control (say ("Barra superior", "Top bar"), tip::TopBar)
     .control (say ("Idioma", "Language"), tip::Language)
     .control (say ("Tamanho", "Size"), tip::View)
     .control (say ("Janela de ajuda", "Help window"), tip::TipWindow)
     .control (say ("Animações", "Animations"), tip::Animations)
     .control (say ("Versão nova", "New version"), tip::Updates)
     .control (say ("Roda do mouse", "Mouse wheel"), tip::Wheel)
     .control (say ("Velocidade dos botões", "Knob speed"), tip::KnobSpeed);
    t.head ("Presets e Digiwaves", "Presets and Digiwaves")
     .control ("Presets", tip::Presets)
     .control ("Digiwaves", tip::Digiwaves);
    return t.t;
}

HelpTopic standalone()
{
    Topic t (say ("Programa independente", "Standalone program"));
    t.text ("O mesmo ES3, sem precisar de um programa de música. O botão Áudio e MIDI, no alto da janela, abre os ajustes do som.",
            "The same ES3, with no need for a music program. The Audio & MIDI button, at the top of the window, opens the sound settings.");
    t.head ("Áudio e MIDI", "Audio & MIDI")
     .entry ("Sistema", "System", "O caminho entre o ES3 e a placa de som. Windows Audio funciona em qualquer computador; em baixa latência ele responde mais rápido, e no modo exclusivo os outros programas ficam sem som. ASIO, se a sua placa tiver, dá o menor atraso.",
             "The path between ES3 and the sound card. Windows Audio works on any computer; with low latency it responds faster, and in the exclusive mode other programs have no sound. ASIO, if your card has it, gives the lowest delay.")
     .entry ("Saída", "Output", "A placa de som ou o fone por onde o ES3 toca.", "The sound card or headphones ES3 plays through.")
     .entry ("Taxa de amostragem", "Sample rate", "44.100 ou 48.000 Hz servem para quase tudo. Taxas maiores usam mais processador.", "44,100 or 48,000 Hz suit almost everything. Higher rates use more CPU.")
     .entry ("Tamanho do buffer", "Buffer size", "Quanto som é preparado de cada vez. Pequeno: responde mais rápido ao teclado. Grande: evita falhas em computadores lentos. Uma opção com outro sistema escrito ao lado também troca de sistema.",
             "How much sound is prepared at a time. Small: responds faster to the keyboard. Large: avoids dropouts on slow computers. An option with another system written next to it also switches to that system.")
     .entry ("Falhas no som", "Dropouts", "Quantas vezes o som não ficou pronto a tempo. Se o número sobe enquanto você toca, aumente o buffer.", "How many times the sound was not ready in time. If the number rises while you play, use a larger buffer.")
     .entry ("Teclados MIDI", "MIDI keyboards", "Os teclados que o ES3 ouve ficam com a luz acesa. Clique em um para ligar ou desligar.", "The keyboards ES3 listens to have their light on. Click one to turn it on or off.")
     .entry ("Testar o som", "Test the sound", "Toca um som curto pela saída escolhida.", "Plays a short sound through the chosen output.")
     .entry ("Painel do driver", "Driver panel", "Os ajustes do próprio driver da placa. Só aparece com ASIO.", "The settings of the card's own driver. It only appears with ASIO.");
    return t.t;
}

HelpTopic recipes()
{
    Topic t (say ("Receitas", "Recipes"));
    t.text ("Comece sempre por Init, no menu de presets.", "Always start from Init, in the preset menu.")
     .entry ("Baixo", "Bass", "Oscilador 1 em dente de serra e 2 em quadrada, uma oitava abaixo (-12 s). Cut 2 em 0.110 e um pouco de Drive. No Router, ENV2 em Cut 1+2 com intensidade 0.30; na ENV 2, D em 300 ms e S em zero. Modo mono.",
             "Oscillator 1 on sawtooth and 2 on square, one octave down (-12 s). Cut 2 at 0.110 and a little Drive. In the Router, ENV2 to Cut 1+2 with depth 0.30; in ENV 2, D at 300 ms and S at zero. Mono mode.")
     .entry ("Pad largo", "Wide pad", "Três dentes de serra, com o 2 em +8 cents e o 3 em -8 cents. Cut 2 em 0.390 e, no Router, um LFO2 lento em Cut 1+2 com intensidade 0.08. Na ENV 3, A em 800 ms e R em 1500 ms. Chorus com Intensity em 40%.",
             "Three sawtooths, with 2 at +8 cents and 3 at -8 cents. Cut 2 at 0.390 and, in the Router, a slow LFO2 to Cut 1+2 with depth 0.08. In ENV 3, A at 800 ms and R at 1500 ms. Chorus with Intensity at 40%.")
     .entry ("Solo de sync", "Sync lead", "Triângulo no canto do oscilador 2, em serra com sync, +7 semitons. No Router, ENV1 em Pitch 2 com intensidade 0.60; na ENV 1, D em 600 ms. Modo legato e Glide em 60 ms.",
             "Triangle at the corner of oscillator 2, on synced saw, +7 semitones. In the Router, ENV1 to Pitch 2 with depth 0.60; in ENV 1, D at 600 ms. Legato mode and Glide at 60 ms.")
     .entry ("Sino em FM", "FM bell", "Triângulo no canto do oscilador 1, com a onda no meio do caminho entre a senoide e FM. Oscilador 2 em triângulo, +19 semitons: ele não é ouvido, só modula o 1. Na ENV 3, D em 2500 ms, S em zero e R em 1500 ms.",
             "Triangle at the corner of oscillator 1, with the wave halfway between sine and FM. Oscillator 2 on triangle, +19 semitones: it is not heard, it only modulates 1. In ENV 3, D at 2500 ms, S at zero and R at 1500 ms.")
     .entry ("Cordas PWM", "PWM strings", "Osciladores 2 e 3 um pouco depois da quadrada, com 6 cents de diferença, e o triângulo entre os dois. LFO1 em Osc2Wave e LFO2 em Osc3Wave, com 0.25. Na ENV 3, A em 200 ms.",
             "Oscillators 2 and 3 just past the square, 6 cents apart, and the triangle between them. LFO1 to Osc2Wave and LFO2 to Osc3Wave, at 0.25. In ENV 3, A at 200 ms.")
     .entry ("Som que se transforma", "Evolving sound", "Três ondas bem diferentes e Vector Mode em Mix. Crie quatro pontos e, em cada um, leve o triângulo a um lugar. Loop Mode em Alternate e Loop Smooth em 200 ms.",
             "Three very different waves and Vector Mode on Mix. Create four points and, in each one, take the triangle to a different place. Loop Mode on Alternate and Loop Smooth at 200 ms.");
    return t.t;
}

HelpTopic trouble()
{
    Topic t (say ("Problemas comuns", "Troubleshooting"));
    t.entry ("Não sai som", "No sound", "Confira se o Bypass está desligado, se há algum oscilador ligado, se o corte dos filtros não está fechado e se o Volume não está no mínimo. No programa independente, abra Áudio e MIDI e use o botão Testar o som.",
             "Check that Bypass is off, that an oscillator is on, that the filter cutoff is not closed and that Volume is not at minimum. In the standalone program, open Audio & MIDI and use the Test the sound button.")
     .entry ("O som falha ou estala", "The sound breaks up", "Aumente o buffer, escolha a qualidade Draft ou diminua Voices.", "Raise the buffer size, choose Draft quality or lower Voices.")
     .entry ("Atraso ao tocar", "Delay when playing", "Diminua o buffer. No programa independente, prefira ASIO ou o Windows Audio de baixa latência.", "Lower the buffer size. In the standalone program, prefer ASIO or the low latency Windows Audio.")
     .entry ("Uma nota ficou presa", "A note is stuck", "Avançado > Silenciar tudo.", "Advanced > All notes off.")
     .entry ("Um clique no começo da nota", "A click at the start of the note", "É o efeito de Osc Start. Em soft, o clique some.", "It comes from Osc Start. On soft, the click disappears.")
     .entry ("Digiwave em âmbar", "Digiwave in amber", "A onda que o preset pede não está importada neste computador, e uma parecida toca no lugar.", "The wave the preset asks for is not imported on this computer, and a similar one plays instead.")
     .entry ("Um .pst soa diferente", "A .pst sounds different", "A conversão é aproximada. Importar as suas Digiwaves do ES2 resolve a maior parte dos casos.", "The conversion is approximate. Importing your ES2 Digiwaves solves most cases.")
     .entry ("O ES3 não aparece no programa de música", "ES3 does not show up in the music program", "Peça ao programa para procurar plugins VST3 de novo. O arquivo fica em Arquivos de Programas > Common Files > VST3.",
             "Ask the program to scan for VST3 plugins again. The file is in Program Files > Common Files > VST3.")
     .entry ("Outro problema", "Another problem", "Use Relatar um problema, no menu de presets ou em Avançado. A página tem espaço para contar o que aconteceu e campos sobre o computador, que o ES3 preenche se você pedir. Enviar abre o GitHub com o texto pronto, para você publicar com a sua conta.",
             "Use Report a problem, in the preset menu or in Advanced. The page has room to tell what happened and fields about the computer, which ES3 fills in if you ask. Send opens GitHub with the text ready for you to publish with your account.");
    return t.t;
}

// O arquivo e o mesmo do instalador: a primeira linha e o titulo, e as que comecam com um numero abrem uma parte.
HelpTopic terms()
{
    HelpTopic t { say ("Termos de uso", "Terms of use"), {} };
    const bool en = es3::english();
    auto lines = juce::StringArray::fromLines (juce::String::fromUTF8 (en ? ES3Assets::TERMSOFUSE_txt : ES3Assets::TERMOSDEUSO_txt, en ? ES3Assets::TERMSOFUSE_txtSize : ES3Assets::TERMOSDEUSO_txtSize));
    lines.remove (0);
    for (const auto& line : lines)
        if (line.trim().isNotEmpty())
        {
            const bool heading = juce::CharacterFunctions::isDigit (line[0]);
            t.items.push_back ({ heading ? HelpItem::Heading : HelpItem::Text, heading ? line.trim() : String(), heading ? String() : line.trim() });
        }
    return t;
}
}

std::vector<HelpTopic> helpTopics()
{
    return { start(), path(), oscillators(), filters(), envelopes(), lfos(), router(), vector(), output(), keyboard(), macros(), presets(), digiwaves(), advanced(), standalone(), recipes(), trouble(), changes(), terms() };
}

} // namespace ui
