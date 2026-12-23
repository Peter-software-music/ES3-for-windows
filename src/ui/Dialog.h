// Janelas de aviso, perguntas e informacoes, desenhadas dentro do proprio painel como uma chapa de metal do ES3.
#pragma once

#include "Theme.h"

namespace ui
{

class Dialog final : public juce::Component
{
public:
    struct Choice { String caption; std::function<void()> action; };

    Dialog();
    ~Dialog() override;

    void message (const String& title, const String& text);
    void ask (const String& title, const String& text, std::vector<Choice>);           // a primeira opcao e a principal (Enter)
    // accept devolve um aviso (vazio = tudo certo, e a janela fecha)
    void type (const String& title, const String& text, const String& initial, const String& confirm, std::function<String (const String&)> accept);
    void about (std::vector<Choice>);
    void close();

    bool isOpen() const { return isVisible(); }
    const String& shownTitle() const { return heading; }
    const String& shownText() const { return body; }
    juce::TextEditor* field() const { return editor.get(); }
    void press (int button);
    std::function<void()> onOpenOrClose;                    // o painel abre espaco para a janela, se estiver reduzido

    void paint (Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    bool keyPressed (const juce::KeyPress&) override;

private:
    void open (const String& title, const String& text, std::vector<Choice>, float width);
    void layout();
    void confirm();
    int buttonAt (Point) const;
    Rect buttonArea (int) const;
    float textHeight() const;

    enum class Kind { Message, About } kind = Kind::Message;
    String heading, body, warning;
    std::vector<Choice> choices;
    std::function<String (const String&)> accept;
    std::unique_ptr<juce::TextEditor> editor;
    Rect plate;
    float width = 380.0f;
    int hover = -1, serial = 0;                             // serial muda a cada janela aberta
};

} // namespace ui
