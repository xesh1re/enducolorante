#pragma once
#include "PluginProcessor.h"

namespace enducolorante
{
    // Editor provisional de la Fase 1: solo identifica el plugin. La interfaz definitiva es la Fase 5.
    class PluginEditor : public juce::AudioProcessorEditor
    {
    public:
        explicit PluginEditor (PluginProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override {}

    private:
        PluginProcessor& processor;
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
    };
}
