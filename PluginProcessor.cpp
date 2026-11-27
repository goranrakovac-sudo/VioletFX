#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const char* floatIds[8] = { "in", "gate", "low", "mid", "high", "mod", "delay", "out" };
    const char* boolIds[6]  = { "gateOn", "eqOn", "phaserOn", "chorusOn", "delayOn", "limOn" };

    struct Preset { const char* name; float v[8]; bool b[6]; };
    //                         in   gate  low  mid  high mod   delay out
    const Preset presets[] = {
        { "Init",             {  0, -60,  0,  0,  0, 0.0f, 0.0f,  0 }, { false,false,false,false,false,true } },
        { "Clean Boost",      {  6, -60,  1,  0,  2, 0.0f, 0.0f,  0 }, { false,true ,false,false,false,true } },
        { "Tight Gate",       {  0, -45, -2,  1,  2, 0.0f, 0.0f,  0 }, { true ,true ,false,false,false,true } },
        { "Vocal Space",      {  0, -55, -2,  2,  3, 0.3f, 0.25f, 0 }, { true ,true ,false,true ,true ,true } },
        { "Psychedelic Wash", {  0, -60,  0, -1,  2, 0.6f, 0.4f, -2 }, { false,false,true ,true ,true ,true } },
    };
    constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));
}

juce::AudioProcessorValueTreeState::ParameterLayout VioletFXAudioProcessor::createLayout()
{
    using Range = juce::NormalisableRange<float>;
    using Float = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<Float> (juce::ParameterID { "in", 1 },    "Input",     Range (-24.f, 24.f, 0.1f), 0.f));
    l.add (std::make_unique<Float> (juce::ParameterID { "gate", 1 },  "Gate",      Range (-80.f, 0.f, 0.1f), -60.f));
    l.add (std::make_unique<Float> (juce::ParameterID { "low", 1 },   "EQ Low",    Range (-12.f, 12.f, 0.1f), 0.f));
    l.add (std::make_unique<Float> (juce::ParameterID { "mid", 1 },   "EQ Mid",    Range (-12.f, 12.f, 0.1f), 0.f));
    l.add (std::make_unique<Float> (juce::ParameterID { "high", 1 },  "EQ High",   Range (-12.f, 12.f, 0.1f), 0.f));
    l.add (std::make_unique<Float> (juce::ParameterID { "mod", 1 },   "Mod Mix",   Range (0.f, 1.f, 0.01f), 0.f));
    l.add (std::make_unique<Float> (juce::ParameterID { "delay", 1 }, "Delay Mix", Range (0.f, 1.f, 0.01f), 0.f));
    l.add (std::make_unique<Float> (juce::ParameterID { "out", 1 },   "Output",    Range (-24.f, 12.f, 0.1f), 0.f));

    const char* names[6] = { "Gate On", "EQ On", "Phaser On", "Chorus On", "Delay On", "Limiter On" };
    for (int i = 0; i < 6; ++i)
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { boolIds[i], 1 }, names[i], i == 5));

    return l;
}

VioletFXAudioProcessor::VioletFXAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VioletFX", createLayout())
{
}

bool VioletFXAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == l.getMainInputChannelSet();
}

void VioletFXAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock,
                                  (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) };

    inGain.prepare (spec);  inGain.setRampDurationSeconds (0.02);
    outGain.prepare (spec); outGain.setRampDurationSeconds (0.02);

    lowShelf.prepare (spec); midPeak.prepare (spec); highShelf.prepare (spec);
    phaser.prepare (spec);
    chorus.prepare (spec);
    delayLine.setMaximumDelayInSamples ((int) (sampleRate * 2.0));
    delayLine.prepare (spec);
    limiter.prepare (spec);
    limiter.setThreshold (-0.3f);
    limiter.setRelease (50.f);

    phaser.setRate (0.4f);  phaser.setDepth (0.7f);
    phaser.setCentreFrequency (800.f); phaser.setFeedback (0.4f);
    chorus.setRate (1.2f);  chorus.setDepth (0.4f);
    chorus.setCentreDelay (7.f); chorus.setFeedback (0.1f);

    auto coef = [sampleRate] (float t) { return 1.0f - std::exp (-1.0f / (float) (sampleRate * t)); };
    envAtk = coef (0.001f); envRel = coef (0.05f);
    gAtk   = coef (0.002f); gRel   = coef (0.08f);
    gateEnv = 0.f; gateGain = 1.f;

    lowShelf.reset(); midPeak.reset(); highShelf.reset();
    phaser.reset(); chorus.reset(); delayLine.reset(); limiter.reset();
}

void VioletFXAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = buffer.getNumChannels();
    const int n = buffer.getNumSamples();
    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, n);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    // 1) input gain
    inGain.setGainDecibels (get ("in"));
    inGain.process (ctx);

    // 2) gate
    if (get ("gateOn") > 0.5f)
    {
        const float thr = juce::Decibels::decibelsToGain (get ("gate"));
        for (int s = 0; s < n; ++s)
        {
            float lvl = 0.f;
            for (int c = 0; c < numCh; ++c) lvl = juce::jmax (lvl, std::abs (buffer.getSample (c, s)));
            gateEnv += (lvl - gateEnv) * (lvl > gateEnv ? envAtk : envRel);
            const float target = gateEnv > thr ? 1.f : 0.f;
            gateGain += (target - gateGain) * (target > gateGain ? gAtk : gRel);
            for (int c = 0; c < numCh; ++c) buffer.getWritePointer (c)[s] *= gateGain;
        }
    }
    else gateGain = 1.f;

    // 3) 3-band EQ
    if (get ("eqOn") > 0.5f)
    {
        using juce::Decibels;
        *lowShelf.state  = *Coef::makeLowShelf  (sr, 200.f,  0.707f, Decibels::decibelsToGain (get ("low")));
        *midPeak.state   = *Coef::makePeakFilter (sr, 1000.f, 0.8f,   Decibels::decibelsToGain (get ("mid")));
        *highShelf.state = *Coef::makeHighShelf (sr, 5000.f, 0.707f, Decibels::decibelsToGain (get ("high")));
        lowShelf.process (ctx); midPeak.process (ctx); highShelf.process (ctx);
    }

    // 4) phaser + 5) chorus (zajednicki "Mod Mix" knob)
    const float mod = get ("mod");
    if (get ("phaserOn") > 0.5f) { phaser.setMix (mod); phaser.process (ctx); }
    if (get ("chorusOn") > 0.5f) { chorus.setMix (mod); chorus.process (ctx); }

    // 6) delay (380 ms, feedback 35%)
    if (get ("delayOn") > 0.5f)
    {
        const float mix = get ("delay");
        const float delaySamples = (float) (sr * 0.38);
        for (int c = 0; c < numCh; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            for (int s = 0; s < n; ++s)
            {
                const float in  = d[s];
                const float del = delayLine.popSample (c, delaySamples);
                delayLine.pushSample (c, in + del * 0.35f);
                d[s] = in + del * mix;
            }
        }
    }

    // 7) limiter
    if (get ("limOn") > 0.5f) limiter.process (ctx);

    // 8) output gain
    outGain.setGainDecibels (get ("out"));
    outGain.process (ctx);
}

juce::AudioProcessorEditor* VioletFXAudioProcessor::createEditor() { return new VioletFXAudioProcessorEditor (*this); }

int VioletFXAudioProcessor::getNumPrograms() { return numPresets; }
const juce::String VioletFXAudioProcessor::getProgramName (int i) { return juce::isPositiveAndBelow (i, numPresets) ? presets[i].name : ""; }

void VioletFXAudioProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, numPresets)) return;
    currentProgram = index;
    for (int i = 0; i < 8; ++i)
        if (auto* p = apvts.getParameter (floatIds[i]))
            p->setValueNotifyingHost (p->convertTo0to1 (presets[index].v[i]));
    for (int i = 0; i < 6; ++i)
        if (auto* p = apvts.getParameter (boolIds[i]))
            p->setValueNotifyingHost (presets[index].b[i] ? 1.f : 0.f);
}

void VioletFXAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void VioletFXAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VioletFXAudioProcessor(); }
