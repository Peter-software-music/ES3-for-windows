// Parametro do plugin ligado a uma entrada da tabela em params/Parameters.h.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "params/Parameters.h"

class PluginParameter final : public juce::AudioProcessorParameterWithID
{
public:
    explicit PluginParameter (int tableIndex)
        : AudioProcessorParameterWithID (juce::ParameterID { es3::spec (tableIndex).id, 1 }, es3::spec (tableIndex).name),
          index (tableIndex), info (es3::spec (tableIndex)),
          plain (info.def), normalised (es3::toNormalised (info, info.def)) {}

    // ---- valor em unidades reais (o que o motor e a interface usam)
    float get() const noexcept { return plain.load (std::memory_order_relaxed); }

    // Altera avisando o host (automacao); chamar no thread da interface.
    void setFromUi (float newPlainValue)
    {
        const float n = es3::toNormalised (info, es3::constrain (info, newPlainValue));
        if (n != getValue()) setValueNotifyingHost (n);
    }

    const int index;
    const es3::ParamSpec& info;

    // ---- AudioProcessorParameter
    float getValue() const override { return normalised.load (std::memory_order_relaxed); }

    void setValue (float n) override
    {
        n = std::isfinite (n) ? juce::jlimit (0.0f, 1.0f, n) : es3::toNormalised (info, info.def);
        const float p = es3::fromNormalised (info, n);
        plain.store (p, std::memory_order_relaxed);
        normalised.store (isDiscrete() ? es3::toNormalised (info, p) : n, std::memory_order_relaxed);
    }

    float getDefaultValue() const override { return es3::toNormalised (info, info.def); }
    bool isDiscrete() const override       { return info.kind != es3::ParamKind::Float; }
    bool isBoolean() const override        { return info.kind == es3::ParamKind::Toggle; }
    int getNumSteps() const override       { return isDiscrete() ? (int) (info.max - info.min) + 1 : juce::AudioProcessor::getDefaultNumParameterSteps(); }

    juce::String getText (float n, int maxLength) const override
    {
        const juce::String t (es3::valueToText (index, es3::fromNormalised (info, n)));
        return maxLength > 0 ? t.substring (0, maxLength) : t;
    }

    float getValueForText (const juce::String& text) const override
    {
        float v = 0.0f;
        return es3::textToValue (index, text.toStdString(), v) ? es3::toNormalised (info, v) : getValue();
    }

private:
    std::atomic<float> plain, normalised;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginParameter)
};
