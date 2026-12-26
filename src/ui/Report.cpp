#include "Report.h"

#include "Commands.h"
#include "plugin/Machine.h"

namespace ui
{

namespace
{
const Rect kComputer { 14, 54, 330, 446 }, kStory { 354, 54, 332, 446 };
const Rect kButtonAreas[ReportPage::kButtons] { { 28, 126, 302, 18 }, { 368, 470, 128, 18 }, { 502, 470, 96, 18 }, { 604, 470, 68, 18 } };
constexpr float kFirstRow = 163.0f, kRow = 38.0f, kFieldHeight = 17.0f, kNameCap = 6.4f;

Rect areaOf (int field)
{
    if (field == ReportPage::Title) return { 368, 98, 304, kFieldHeight };
    if (field == ReportPage::Story) return { 368, 140, 304, 262 };
    return { 28, kFirstRow + kRow * (float) field, 302, kFieldHeight };
}

String example (int field)
{
    switch (field)
    {
        case ReportPage::Machine:   return "Dell Inspiron 15 3520";
        case ReportPage::System:    return "Windows 11 Home";
        case ReportPage::Version:   return "24H2 (26100.2605)";
        case ReportPage::Processor: return "Intel Core i5-1235U, 16 GB";
        case ReportPage::Screen:    return "1920 x 1080, 125%";
        case ReportPage::Host:      return "FL Studio 2024";
        case ReportPage::Audio:     return "ASIO, 48000 Hz, 512";
        case ReportPage::Program:   return "ES3 1.5.6, VST3";
        case ReportPage::Title:     return say ("O som estala quando toco acordes", "The sound crackles when I play chords");
        default:                    return say ("O que você fez, o que esperava e o que aconteceu", "What you did, what you expected and what happened");
    }
}
}

String ReportPage::nameOf (int field)
{
    switch (field)
    {
        case Machine:   return say ("Máquina: marca, linha e modelo", "Computer: brand, line and model");
        case System:    return say ("Sistema operacional", "Operating system");
        case Version:   return say ("Versão do sistema", "System version");
        case Processor: return say ("Processador e memória", "Processor and memory");
        case Screen:    return say ("Tela: tamanho e escala", "Screen: size and scale");
        case Host:      return say ("Programa de música", "Music program");
        case Audio:     return say ("Placa de som, taxa e buffer", "Sound card, rate and buffer");
        case Program:   return say ("Versão do ES3", "ES3 version");
        case Title:     return say ("Resumo, em uma linha", "Summary, in one line");
        default:        return say ("Relato", "Report");
    }
}

ReportPage::ReportPage (Services& s, std::function<void()> whenClosed) : services (s), closed (std::move (whenClosed))
{
    setVisible (false);
    setWantsKeyboardFocus (true);
    addAndMakeVisible (backdrop);
    for (int i = 0; i < kFields; ++i)
    {
        auto& f = fields[(size_t) i];
        f = std::make_unique<juce::TextEditor>();
        f->setIndents (6, i == Story ? 5 : 3);
        f->setMultiLine (i == Story);
        f->setReturnKeyStartsNewLine (i == Story);
        f->setInputRestrictions (i == Story ? 20000 : 160);
        f->setScrollBarThickness (8);
        f->setBounds (areaOf (i).toNearestInt());
        f->onEscapeKey = [this] { press (Close); };
        f->onTextChange = [this] { if (incomplete) { incomplete = false; repaint(); } };
        addAndMakeVisible (*f);
    }
}

ReportPage::~ReportPage() = default;

// O que ja foi escrito continua nos campos enquanto a janela do ES3 estiver aberta.
void ReportPage::open()
{
    if (field (Program).isEmpty()) field (Program).setText ("ES3 " JucePlugin_VersionString, false);
    incomplete = false;
    setVisible (true);
    redraw();
    if (isShowing()) field (Title).grabKeyboardFocus();
}

void ReportPage::redraw()
{
    backdrop.redraw();
    if (! isVisible()) return;
    for (int i = 0; i < kFields; ++i)
    {
        auto& f = field (i);
        f.applyFontToAllText (font (Face::Ui, 6.8f));
        f.applyColourToAllText (col::lcdText());
        f.setTextToShowWhenEmpty (example (i), col::lcdText().withMultipliedAlpha (0.42f));
        f.setTitle (nameOf (i));
    }
    repaint();
}

// So depois do clique no botao, que e a permissao.
void ReportPage::fill()
{
    auto& p = services.processor;
    const bool alone = p.wrapperType == juce::AudioProcessor::wrapperType_Standalone;
    String host = say ("nenhum, só o ES3", "none, only ES3");
    if (! alone)
    {
        const juce::File program (juce::PluginHostType::getHostPath());
        host = juce::PluginHostType().getHostDescription();
        host = (host == "Unknown" ? program.getFileNameWithoutExtension() : host) + " " + program.getVersion();
    }
    juce::StringArray audio;
    if (services.audioSystem) audio.add (services.audioSystem());
    if (const int rate = juce::roundToInt (p.getSampleRate()); rate > 0) { audio.add (String (rate) + " Hz"); audio.add (String (p.getBlockSize()) + say (" amostras", " samples")); }
    audio.removeEmptyStrings();
    String screen;
    if (const auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
        screen << d->physicalBounds.getWidth() << " x " << d->physicalBounds.getHeight() << ", " << juce::roundToInt (100.0 * d->scale) << "%";
    const char* qualities[] { "Draft", "Default", "HQ" };

    const String found[] { machine::model(), machine::system(), machine::version(), machine::processor(), screen, host.trim(), audio.joinIntoString (", "),
                           "ES3 " JucePlugin_VersionString + String (alone ? say (", programa independente", ", standalone") : String (", VST3"))
                               + say (", janela em ", ", window at ") + String (services.commands().currentSize()) + "%, " + qualities[juce::jlimit (0, 2, (int) p.quality())] };
    for (int i = 0; i < kDetails; ++i) if (found[i].isNotEmpty()) field (i).setText (found[i], true);
}

String ReportPage::title() const
{
    if (const auto summary = field (Title).getText().trim(); summary.isNotEmpty()) return summary;
    const auto first = field (Story).getText().trim().upToFirstOccurrenceOf ("\n", false, false).trim();
    return first.length() > 80 ? first.substring (0, 78).trim() + utf8 ("…") : first;
}

String ReportPage::text() const
{
    String s;
    s << field (Story).getText().trim() << "\n\n---\n";
    for (int i = 0; i < kDetails; ++i)
        if (const auto v = field (i).getText().trim(); v.isNotEmpty()) s << "- **" << nameOf (i) << ":** " << v << "\n";
    return s;
}

void ReportPage::press (int button)
{
    if (button == Fill) fill();
    if (button == Close) { closed(); return; }
    if (button != Send && button != Copy) return;
    incomplete = field (Story).getText().trim().isEmpty();
    repaint();
    if (incomplete) { field (Story).grabKeyboardFocus(); return; }
    if (button == Send) { closed(); services.commands().sendReport (title(), text()); }
    else services.commands().copyReport (title(), text());
}

int ReportPage::buttonAt (Point p) const
{
    for (int i = 0; i < kButtons; ++i) if (kButtonAreas[i].contains (p)) return i;
    return -1;
}

void ReportPage::mouseDown (const juce::MouseEvent& e) { if (const int b = buttonAt (e.position); b >= 0) press (b); }
void ReportPage::mouseMove (const juce::MouseEvent& e) { if (const int b = buttonAt (e.position); b != hover) { hover = b; repaint(); } }

bool ReportPage::keyPressed (const juce::KeyPress& k)
{
    if (k != juce::KeyPress::escapeKey) return false;
    press (Close);
    return true;
}

void ReportPage::paintBackdrop (Graphics& g)
{
    const Rect page (0, kHeader, kWidth, kHeight - kHeader);
    const auto strong = ink (0xff10262f), soft = ink (0xff24404b), faint = ink (0xff3c5661);
    g.setGradientFill (juce::ColourGradient (metal (0xffc3cfd3), 0, page.getY(), metal (0xff8ea5ad), 0, page.getBottom(), false));
    g.fillRect (Rect (0, 0, kWidth, kHeight));
    brushed (g, page, darkSkin() ? 0.03f : 0.05f, 47);
    card (g, kComputer, say ("Relatar um problema", "Report a problem"));
    card (g, kStory, say ("O que aconteceu", "What happened"));

    paragraph (g, say ("Dados do computador ajudam a achar o defeito. Escreva os que souber ou deixe o ES3 ler do Windows: eles aparecem aqui, para você conferir e mudar.",
                       "Details of the computer help find the fault. Type the ones you know or let ES3 read them from Windows: they show up here for you to check and change."),
               { 28, 82, 302, 0 }, 6.4f, 12.2f, soft);
    for (int i = 0; i < kFields; ++i)
    {
        const auto r = areaOf (i);
        ui::text (g, nameOf (i), { r.getX(), r.getY() - 8.0f }, kNameCap, strong, Face::UiBold, Align::Left);
        lcd (g, r);
    }
    paragraph (g, say ("O ES3 não lê o seu nome, o nome do computador nem números de série.", "ES3 does not read your name, the name of the computer or serial numbers."),
               { 28, kFirstRow + kRow * (float) kDetails - 7.0f, 302, 0 }, 6.0f, 11.6f, faint);
    paragraph (g, say ("Enviar abre a página do ES3 no GitHub com os campos e o relato em um texto só. Para publicar é preciso ter uma conta lá, que é grátis. O relato fica público.",
                       "Send opens the ES3 page on GitHub with the fields and the report in a single text. Publishing needs an account there, which is free. The report is public."),
               { 368, 411, 304, 0 }, 6.4f, 12.2f, soft);
}

void ReportPage::paintOverChildren (Graphics& g)
{
    const String captions[] { say ("Ler os dados deste computador", "Read the details of this computer"), say ("Enviar", "Send"), say ("Copiar o texto", "Copy the text"), say ("Fechar", "Close") };
    for (int i = 0; i < kButtons; ++i) bevelButton (g, kButtonAreas[i], captions[i], i == Send || i == hover);
    if (incomplete) ui::text (g, say ("Escreva o que aconteceu.", "Write what happened."), { areaOf (Story).getRight(), areaOf (Story).getY() - 8.0f }, kNameCap, darkSkin() ? Colour (0xffffa63d) : Colour (0xffa33a00), Face::UiBold, Align::Right);
}

} // namespace ui
