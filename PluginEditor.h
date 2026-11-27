#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class VioletLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static juce::Colour violet() { return juce::Colour (0xff9b4dff); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float angle = start + pos * (end - start);

        g.setColour (juce::Colour (0xcc150d26));
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);

        juce::Path track, val;
        track.addCentredArc (c.x, c.y, r, r, 0.f, start, end, true);
        val.addCentredArc   (c.x, c.y, r, r, 0.f, start, angle, true);
        g.setColour (juce::Colour (0xff3a2a58));
        g.strokePath (track, juce::PathStrokeType (4.f));
        g.setColour (violet());
        g.strokePath (val, juce::PathStrokeType (4.f));

        juce::Path p;
        p.addRoundedRectangle (-1.5f, -r + 6.f, 3.f, r * 0.4f, 1.5f);
        g.setColour (juce::Colours::white);
        g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& btn, bool, bool) override
    {
        auto b = btn.getLocalBounds().toFloat().reduced (3.f);
        const bool on = btn.getToggleState();
        g.setColour (on ? violet() : juce::Colour (0xaa1a1030));
        g.fillRoundedRectangle (b, 8.f);
        g.setColour (violet().brighter (0.3f));
        g.drawRoundedRectangle (b, 8.f, 1.5f);
        g.setColour (juce::Colours::white);
        g.setFont (14.f);
        g.drawText (btn.getButtonText() + (on ? "  ON" : "  OFF"), b, juce::Justification::centred);
    }
};

class VioletFXAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit VioletFXAudioProcessorEditor (VioletFXAudioProcessor&);
    ~VioletFXAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob { juce::Slider slider; juce::Label label; std::unique_ptr<SliderAtt> att; };
    struct Btn  { juce::ToggleButton button; std::unique_ptr<ButtonAtt> att; };

    VioletFXAudioProcessor& proc;
    VioletLookAndFeel laf;
    juce::Image background, logo;
    juce::ComboBox presetBox;
    std::array<Knob, 8> knobs;
    std::array<Btn, 6> btns;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VioletFXAudioProcessorEditor)
};
