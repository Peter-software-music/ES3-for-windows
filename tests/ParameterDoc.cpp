// Escreve docs/PARAMETROS.md a partir da propria tabela de parametros, para que o documento nunca fique
// desatualizado. Com "--conferir <arquivo>", apenas verifica se o documento corresponde ao codigo.
//
//   es3_parameter_doc > docs/PARAMETROS.md
//   es3_parameter_doc --conferir docs/PARAMETROS.md
#include <cstdio>
#include <fstream>
#include <iterator>

#include "params/Parameters.h"

using namespace es3;

namespace
{
std::string text;
void line (const std::string& s = {}) { text += s + "\n"; }

std::string join (const std::vector<std::string>& v, size_t from = 0)
{
    std::string s;
    for (size_t i = from; i < v.size(); ++i) s += (i > from ? ", " : "") + v[i];
    return s;
}

std::string range (int i)
{
    const auto& s = spec (i);
    if (s.kind == ParamKind::Toggle) return "Off, On";
    if (s.kind == ParamKind::Choice)
    {
        if (s.choices == targetNames()) return "alvos do Router";
        if (s.choices == sourceNames()) return "fontes do Router";
        return s.choices.size() > 12 ? s.choices.front() + " … " + s.choices.back() + " (" + std::to_string (s.choices.size()) + " opções)" : join (s.choices);
    }
    if (s.unit == Unit::CtrlNumber) return "0 a 127 (número do controlador MIDI)";
    if (s.unit == Unit::Digiwave) return "1 (" + valueToText (i, 1) + ") a 100 (" + valueToText (i, 100) + ")";
    if (s.unit == Unit::Osc1Wave) return "Digiwave, Triangle, Sawtooth, Square, Pulse, Sine … FM 100%";
    if (s.unit == Unit::Osc2Wave) return "Digiwave, Ring, Saw Sync, Square Sync, Triangle, Sawtooth, Square … Pulse 1%";
    if (s.unit == Unit::Osc3Wave) return "Digiwave, Noise, Saw Sync, Square Sync, Triangle, Sawtooth, Square … Pulse 1%";
    if (s.unit == Unit::SustainTime) return "fall 0.0 ms … INF … rise 0.0 ms";
    if (s.unit == Unit::CutNorm) return "0.000 (20 Hz) a 1.000 (20480 Hz)";
    if (s.unit == Unit::LoopRate) return "32 bars … 1/64T, as set, 0.012 Hz … 100.00 Hz";
    if (s.unit == Unit::Lfo2Rate) return "32 bars … 1/64T, DC, 0.010 Hz … 100.00 Hz";
    return valueToText (i, s.min) + " a " + valueToText (i, s.max);
}

void table() { line ("| ID | Nome no programa de música | Faixa | Padrão |"); line ("|---|---|---|---|"); }
void row (int i) { const auto& s = spec (i); line ("| `" + s.id + "` | " + s.name + " | " + range (i) + " | " + valueToText (i, s.def) + " |"); }

// "mod1_target" -> "modN_target"
std::string numbered (std::string s) { const auto at = s.find ('1'); s[at] = 'N'; return s; }
void genericRow (int i, bool showDefault)
{
    const auto& s = spec (i);
    line ("| `" + numbered (s.id) + "` | " + numbered (s.name) + " | " + range (i) + " | " + (showDefault ? valueToText (i, s.def) : std::string ("ver abaixo")) + " |");
}

void build()
{
    line ("# Parâmetros");
    line();
    line ("> Arquivo gerado por `es3_parameter_doc` a partir de `src/params/Parameters.cpp`. Não edite à mão: um teste");
    line ("> automático falha se ele não corresponder ao código.");
    line();
    int automatable = 0;
    for (int i = 0; i < kNumParams; ++i) automatable += spec (i).retired ? 0 : 1;
    line ("O ES3 tem **" + std::to_string (automatable) + " parâmetros automatizáveis**, mais o Bypass. Todos aparecem no FL Studio e em outros");
    line ("programas de música com o nome da segunda coluna.");
    line();
    line ("O **ID** é a identidade permanente do parâmetro. Ele é usado nos projetos salvos e nos arquivos `.es3`, e por isso");
    line ("nunca muda entre versões. Um parâmetro novo recebe um ID novo; um projeto antigo, que não o contém, usa o valor padrão.");
    line();
    line ("Nos presets `.es3`, os valores podem ser escritos como aparecem no painel (`30%`, `1/16`, `250 ms`, `800 Hz`) ou em número.");
    line();

    struct Section { const char* title; Group group; };
    const Section sections[] {
        { "Geral", Group::Global }, { "Osciladores", Group::Oscillators }, { "Filtros", Group::Filter }, { "Saída", Group::Amp },
        { "LFOs", Group::Lfo }, { "Envelopes", Group::Envelope }, { "Efeitos", Group::Effects }, { "Controladores MIDI", Group::Midi },
        { "Vector Envelope", Group::Vector }, { "Macros", Group::Macros }, { "Ajustes avançados", Group::Advanced } };
    for (const auto& s : sections)
    {
        line (std::string ("## ") + s.title);
        line();
        table();
        for (int i = 0; i < kNumParams; ++i) if (spec (i).group == s.group && ! spec (i).retired) row (i);
        line();
    }

    line ("## Sem efeito");
    line();
    line ("Ficam na lista só para não mudar a ordem dos outros no programa de música. O valor nunca sai do padrão:");
    line();
    for (int i = 0; i < kNumParams; ++i) if (spec (i).retired) line ("- `" + spec (i).id + "` (" + spec (i).name + ")");
    line();

    line ("## Pontos do Vector Envelope");
    line();
    line ("São " + std::to_string (kMaxVectorPoints) + " pontos. Troque `N` pelo número do ponto, de 1 a " + std::to_string (kMaxVectorPoints) + ". O tempo do ponto 1 não é usado.");
    line();
    table();
    for (int f = 0; f < P::kPointFields; ++f)
    {
        std::string id = spec (P::point (1, f)).id;
        const auto& s = spec (P::point (1, f));
        std::string name = s.name;
        id[id.find ('2')] = 'N'; name[name.find ('2')] = 'N';
        line ("| `" + id + "` | " + name + " | " + range (P::point (1, f)) + " | " + valueToText (P::point (1, f), s.def) + " |");
    }
    line();

    line ("## Router");
    line();
    line ("São " + std::to_string (kNumRouters) + " linhas. Troque `N` pelo número da linha, de 1 a " + std::to_string (kNumRouters) + ".");
    line();
    table();
    for (int f = 0; f < P::kRouterFields; ++f)
        genericRow (P::router (0, f), f == P::RInv || f == P::RBypass);
    line();
    line ("Ligações que já vêm montadas:");
    line();
    line ("| Linha | Alvo | Fonte | Via | Intensidade com via no mínimo | com via no máximo |");
    line ("|---|---|---|---|---|---|");
    const Patch p;
    for (int r = 0; r < kNumRouters; ++r)
        if (p.i (P::router (r, P::RTarget)) != 0)
        {
            std::string s = "| " + std::to_string (r + 1);
            for (int f : { P::RTarget, P::RSource, P::RVia, P::RInt, P::RViaInt }) s += " | " + valueToText (P::router (r, f), p[P::router (r, f)]);
            line (s + " |");
        }
    line();
    line ("**Alvos:** " + join (targetNames(), 1) + ".");
    line();
    line ("**Fontes:** " + join (sourceNames(), 1) + ".");
}
}

int main (int argc, char** argv)
{
    build();
    if (argc == 3 && std::string (argv[1]) == "--conferir")
    {
        std::ifstream f (argv[2], std::ios::binary);
        std::string saved ((std::istreambuf_iterator<char> (f)), {}), clean;
        for (char c : saved) if (c != '\r') clean += c;
        if (clean == text) { std::printf ("%s corresponde aos %d parametros do codigo\n", argv[2], kNumParams); return 0; }
        std::printf ("%s esta desatualizado: gere de novo com es3_parameter_doc\n", argv[2]);
        return 1;
    }
    std::fwrite (text.data(), 1, text.size(), stdout);
    return 0;
}
