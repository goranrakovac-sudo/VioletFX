#include "PluginEditor.h"

VioletFXAudioProcessorEditor::VioletFXAudioProcessorEditor (VioletFXAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);
    setSize (840, 440);

    background = juce::ImageCache::getFromMemory (BinaryData::background_png, BinaryData::background_pngSize);
    logo       = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);

    static const char* knobIds[8]    = { "in", "gate", "low", "mid", "high", "mod", "delay", "out" };
    static const char* knobNames[8]  = { "INPUT", "GATE", "LOW", "MID", "HIGH", "MOD", "DELAY", "OUTPUT" };
    static const char* knobSuffix[8] = { " dB", " dB", " dB", " dB", " dB", "", "", " dB" };
    for (int i = 0; i < 8; ++i)
    {
        auto& k = knobs[(size_t) i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                      juce::MathConstants<float>::pi * 2.75f, true);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        k.slider.setTextValueSuffix (knobSuffix[i]);
        k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (k.slider);

        k.label.setText (knobNames[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setColour (juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible (k.label);

        k.att = std::make_unique<SliderAtt> (proc.apvts, knobIds[i], k.slider);
    }

    static const char* btnIds[6]   = { "gateOn", "eqOn", "phaserOn", "chorusOn", "delayOn", "limOn" };
    static const char* btnNames[6] = { "GATE", "EQ", "PHASER", "CHORUS", "DELAY", "LIMITER" };
    for (int i = 0; i < 6; ++i)
    {
        auto& b = btns[(size_t) i];
        b.button.setButtonText (btnNames[i]);
        addAndMakeVisible (b.button);
        b.att = std::make_unique<ButtonAtt> (proc.apvts, btnIds[i], b.button);
    }

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);
}

VioletFXAudioProcessorEditor::~VioletFXAudioProcessorEditor() { setLookAndFeel (nullptr); }

void VioletFXAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff120a20));
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);
    g.setColour (juce::Colour (0x66000000));
    g.fillAll();

    if (logo.isValid())
        g.drawImage (logo, juce::Rectangle<float> (24.f, 16.f, 200.f, 64.f), juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid);
    else
    {
        g.setColour (juce::Colours::white);
        g.setFont (32.f);
        g.drawText ("VioletFX", 24, 16, 300, 64, juce::Justification::centredLeft);
    }
}

void VioletFXAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    auto top = area.removeFromTop (80);
    presetBox.setBounds (top.removeFromRight (220).withSizeKeepingCentre (220, 28));

    area.removeFromTop (30);
    auto row = area.removeFromTop (160);
    const int kw = row.getWidth() / 8;
    for (auto& k : knobs)
    {
        auto cell = row.removeFromLeft (kw);
        k.label.setBounds (cell.removeFromTop (20));
        k.slider.setBounds (cell);
    }

    area.removeFromTop (30);
    auto brow = area.removeFromTop (44);
    const int bw = brow.getWidth() / 6;
    for (auto& b : btns)
        b.button.setBounds (brow.removeFromLeft (bw));
}
