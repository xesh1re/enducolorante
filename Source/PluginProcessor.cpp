#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace enducolorante
{
    static constexpr const char* kStateType = "ENDUCOLORANTE_STATE";

    PluginProcessor::PluginProcessor()
        : AudioProcessor (BusesProperties()
                              .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                              .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, kStateType, params::createLayout())
    {
        pOutput = apvts.getRawParameterValue (params::output);
    }

    void PluginProcessor::prepareToPlay (double sampleRate, int)
    {
        outputGain.reset (sampleRate, 0.02);                                   // rampa de 20 ms (sin clics al automatizar)
        outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    }

    bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& l) const
    {
        // Solo estéreo -> estéreo
        return l.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
            && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
    {
        juce::ScopedNoDenormals noDenormals;                                   // protección contra denormals

        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        for (int c = getTotalNumInputChannels(); c < numChannels; ++c)         // canales de salida sin entrada
            buffer.clear (c, 0, numSamples);

        // Ganancia de salida suavizada. Sin reservas de memoria ni bloqueos.
        outputGain.setTargetValue (juce::Decibels::decibelsToGain (juce::jlimit (-12.0f, 12.0f, pOutput->load())));
        if (outputGain.isSmoothing())
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float g = outputGain.getNextValue();
                for (int c = 0; c < numChannels; ++c)
                    buffer.getWritePointer (c)[i] *= g;
            }
        }
        else
        {
            const float g = outputGain.getTargetValue();
            if (g != 1.0f)
                buffer.applyGain (g);
        }
    }

    void PluginProcessor::getStateInformation (juce::MemoryBlock& dest)
    {
        auto state = apvts.copyState();
        state.setProperty ("stateVersion", 1, nullptr);
        if (auto xml = state.createXml())
            copyXmlToBinary (*xml, dest);
    }

    void PluginProcessor::setStateInformation (const void* data, int size)
    {
        if (data == nullptr || size <= 0) return;
        auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr || ! xml->hasTagName (kStateType)) return;          // estado ajeno o dañado: se ignora

        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
            apvts.replaceState (tree);                                         // parámetros desconocidos o ausentes: valores por defecto/actuales
    }

    juce::AudioProcessorEditor* PluginProcessor::createEditor() { return new PluginEditor (*this); }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new enducolorante::PluginProcessor(); }
