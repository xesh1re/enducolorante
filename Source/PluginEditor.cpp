#include "PluginEditor.h"

namespace enducolorante
{
    namespace colours
    {
        const juce::Colour charcoal  { 0xff17171a };
        const juce::Colour champagne { 0xffd9c38f };
        const juce::Colour muted     { 0xff8d8a80 };
    }

    PluginEditor::PluginEditor (PluginProcessor& p) : AudioProcessorEditor (&p), processor (p)
    {
        setSize (520, 300);
    }

    void PluginEditor::paint (juce::Graphics& g)
    {
        g.fillAll (colours::charcoal);
        auto r = getLocalBounds().reduced (24);

        auto title = juce::Font (juce::FontOptions (34.0f, juce::Font::bold));
        title.setExtraKerningFactor (0.12f);
        g.setFont (title);
        g.setColour (colours::champagne);
        g.drawText ("ENDUCOLORANTE", r.removeFromTop (60), juce::Justification::centred);

        g.setColour (colours::champagne.withAlpha (0.5f));
        g.fillRect (getWidth() / 2 - 40, r.getY() + 6, 80, 1);
        r.removeFromTop (20);

        g.setColour (colours::muted);
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.drawFittedText (juce::String::fromUTF8 ("Un poco más de carácter en cada sonido."), r.removeFromTop (24), juce::Justification::centred, 1);
        r.removeFromTop (40);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawFittedText (juce::String::fromUTF8 ("Fase 1 · base del plugin. El procesamiento de carácter todavía no está implementado."),
                          r.removeFromTop (30), juce::Justification::centred, 2);
    }
}
