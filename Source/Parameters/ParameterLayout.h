#pragma once
// Definición única de los parámetros de ENDUCOLORANTE (AudioProcessorValueTreeState).
// Seis controles, nada más: los parámetros internos del detector adaptativo NO se exponen.
#include <juce_audio_processors/juce_audio_processors.h>

namespace enducolorante::params
{
    // Identificadores estables (forman parte de la automatización y del estado guardado: no cambiarlos entre versiones)
    inline constexpr const char* character = "character";   // 0-100 %  Intensidad global
    inline constexpr const char* glow      = "glow";        // 0-100 %  Brillo armónico
    inline constexpr const char* body      = "body";        // 0-100 %  Densidad armónica
    inline constexpr const char* grain     = "grain";       // 0-100 %  Textura
    inline constexpr const char* mix       = "mix";         // 0-100 %  Mezcla original / procesada
    inline constexpr const char* output    = "output";      // -12..+12 dB  Ganancia de salida

    inline constexpr int parameterVersion = 1;

    struct Defaults
    {
        static constexpr float character = 60.0f;
        static constexpr float glow      = 50.0f;
        static constexpr float body      = 50.0f;
        static constexpr float grain     = 25.0f;
        static constexpr float mix       = 100.0f;
        static constexpr float output    = 0.0f;
    };

    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using juce::AudioParameterFloat;
        using juce::AudioParameterFloatAttributes;
        using juce::NormalisableRange;
        using juce::ParameterID;

        const auto percentText = [] (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; };
        const auto percentParse = [] (const juce::String& t) { return t.retainCharacters ("0123456789.-").getFloatValue(); };
        const auto dbText = [] (float v, int) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; };
        const auto dbParse = [] (const juce::String& t) { return t.retainCharacters ("0123456789.-").getFloatValue(); };

        const auto percent = [&] (const char* id, const char* name, float def)
        {
            return std::make_unique<AudioParameterFloat> (ParameterID { id, parameterVersion }, name,
                                                          NormalisableRange<float> (0.0f, 100.0f, 0.1f), def,
                                                          AudioParameterFloatAttributes()
                                                              .withLabel ("%")
                                                              .withStringFromValueFunction (percentText)
                                                              .withValueFromStringFunction (percentParse));
        };

        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        layout.add (percent (character, "CHARACTER", Defaults::character));
        layout.add (percent (glow,      "GLOW",      Defaults::glow));
        layout.add (percent (body,      "BODY",      Defaults::body));
        layout.add (percent (grain,     "GRAIN",     Defaults::grain));
        layout.add (percent (mix,       "MIX",       Defaults::mix));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { output, parameterVersion }, "OUTPUT",
                                                           NormalisableRange<float> (-12.0f, 12.0f, 0.1f), Defaults::output,
                                                           AudioParameterFloatAttributes()
                                                               .withLabel ("dB")
                                                               .withStringFromValueFunction (dbText)
                                                               .withValueFromStringFunction (dbParse)));
        return layout;
    }
}
