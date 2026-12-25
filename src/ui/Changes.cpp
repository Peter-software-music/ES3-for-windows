// O que mudou em cada versao, a mais nova primeiro. Aparece nas boas-vindas a cada versao instalada e, na ajuda, em Novidades.
// Toda versao precisa da sua lista (um teste confere). O texto completo, usado tambem na pagina de download, fica em docs/NOVIDADES.md.
#include "Help.h"

namespace ui
{

namespace
{
struct Change { const char *title, *titleEn, *body, *bodyEn; };
struct Release { const char* version; std::vector<Change> changes; };

const std::vector<Release>& releases()
{
    static const std::vector<Release> list {
        { "1.5.6", {
            { "RX1, RXM, RXP, RXE e RFM2", "RX1, RXM, RXP, RXE and RFM2",
              "São os nomes, no ES3, de cinco sintetizadores clássicos do Logic. Os presets deles agora abrem: a versão anterior recusava os arquivos de versões antigas do Logic.",
              "These are the names, in ES3, of five classic Logic synthesizers. Their presets now open: the previous version refused the files of older Logic versions." },
            { "Um painel para cada um", "A panel for each one",
              "Basta abrir um preset deles para a tela mudar. Eles tocam com as ondas do ES3, ou com as do ES2 se você as importou.",
              "Opening one of their presets is enough to change the screen. They play with ES3's waves, or with the ES2 ones if you imported them." },
            { "Ressonância nos agudos", "Resonance on the highs",
              "Com o Cut no máximo, a ressonância levanta toda a faixa de 8,5 a 20 kHz, como um equalizador. O botão direito sobre Res tem a opção Banda, com outros formatos.",
              "With Cut at maximum, resonance raises the whole 8.5 to 20 kHz range, like an equalizer. Right-click Res for the Band option, with other shapes." },
            { "Relatar um problema", "Report a problem",
              "No menu de presets e em Avançado: conte o que aconteceu e envie para o GitHub, com os dados do computador, se você quiser.",
              "In the preset menu and in Advanced: tell what happened and send it to GitHub, with the computer's data if you want." },
            { "Suas pastas de presets", "Your preset folders",
              "Uma atualização não mexe na sua organização, nem depois de desinstalar. Presets novos virão sempre em outra pasta: Factory presets 3, 4 e assim por diante.",
              "An update leaves your organisation alone, even after uninstalling. New presets will always come in another folder: Factory presets 3, 4 and so on." },
            { "Aviso de versão nova", "New version notice",
              "O ES3 aberto agora confere a cada meia hora. Antes, só ao abrir a janela, uma vez por dia.",
              "An open ES3 now checks every half hour. Before, only when the window opened, once a day." },
            { "Aliasing em 40%", "Aliasing at 40%",
              "É o novo valor padrão. Os sons e projetos que você já salvou continuam iguais.",
              "This is the new default. The sounds and projects you have already saved stay the same." },
            { "Esta lista", "This list",
              "Aparece a cada versão instalada e fica guardada na Ajuda, em Novidades.",
              "It shows up with every version you install and stays in Help, under What's new." } } },
        { "1.5.4", {
            { "Som mais perto do ES2", "Sound closer to the ES2",
              "Cut com a curva do ES2, Drive com mais saturação, Distortion Hard mais agressiva e dente de serra mais brilhante. O som anterior continua em Avançado, em Caráter do som.",
              "Cut with the ES2 curve, Drive with more saturation, a more aggressive Hard distortion and a brighter sawtooth. The earlier sound is still in Advanced, under Sound character." },
            { "Factory presets 2", "Factory presets 2",
              "42 sons para pop, eletropop, dance pop, eurodance e trance melódico.",
              "42 sounds for pop, electropop, dance pop, eurodance and melodic trance." },
            { "Velocity", "Velocity",
              "Pode controlar o volume e o pan de cada nota, em Avançado.",
              "It can control the volume and the pan of each note, in Advanced." },
            { "Digiwaves nativas", "Native Digiwaves",
              "As 100 ondas são arquivos na sua pasta: podem ser abertas, trocadas, movidas e apagadas.",
              "The 100 waves are files in your folder: they can be opened, replaced, moved and deleted." } } },
        { "1.5.3", {
            { "Macros", "Macros",
              "Nove botões que mudam vários parâmetros de uma vez, na faixa de baixo.",
              "Nine knobs that change several parameters at once, in the bottom strip." },
            { "Desfazer e Refazer", "Undo and Redo",
              "Na barra moderna e no botão direito de cada controle.",
              "In the modern top bar and in the right-click menu of every control." },
            { "Presets em arquivos", "Presets as files",
              "Os presets de fábrica ficam na sua pasta, e o menu acompanha o que você muda nela.",
              "The factory presets are in your folder, and the menu follows what you change there." } } }
    };
    return list;
}
}

HelpTopic changes()
{
    HelpTopic t { say ("Novidades", "What's new"), {} };
    for (const auto& r : releases())
    {
        t.items.push_back ({ HelpItem::Heading, say ("Versão ", "Version ") + r.version, {} });
        for (const auto& c : r.changes) t.items.push_back ({ HelpItem::Entry, say (c.title, c.titleEn), say (c.body, c.bodyEn) });
    }
    return t;
}

} // namespace ui
