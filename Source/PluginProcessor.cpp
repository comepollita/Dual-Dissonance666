#include "PluginProcessor.h"
#include "PluginEditor.h"

DualDissonanceAudioProcessor::DualDissonanceAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout DualDissonanceAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterFloat>("DOWN_MIX", "DOWN MIX", NormalisableRange<float>(0.0f, 1.0f), 1.0f));
    p.push_back (std::make_unique<AudioParameterFloat>("MASTER_MIX", "MASTER MIX", NormalisableRange<float>(0.0f, 1.0f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat>("UP_MIX", "UP MIX", NormalisableRange<float>(0.0f, 1.0f), 1.0f));
    p.push_back (std::make_unique<AudioParameterFloat>("DOWN_PITCH", "DOWN PITCH", NormalisableRange<float>(-400.0f, 0.0f), -200.0f, " cents"));
    p.push_back (std::make_unique<AudioParameterFloat>("UP_PITCH", "UP PITCH", NormalisableRange<float>(0.0f, 400.0f), 200.0f, " cents"));
    p.push_back (std::make_unique<AudioParameterFloat>("AMOUNT", "AMOUNT", NormalisableRange<float>(0.0f, 100.0f), 0.0f, "%"));
    p.push_back (std::make_unique<AudioParameterFloat>("RATE", "RATE", NormalisableRange<float>(0.05f, 10.0f), 2.0f, " Hz"));
    p.push_back (std::make_unique<AudioParameterBool>("SYNC", "FREE / SYNC", false));
    p.push_back (std::make_unique<AudioParameterChoice>("SYNC_DIVISION", "SYNC DIVISION",
        StringArray {"1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4D", "1/8D", "1/16D", "1/4T", "1/8T", "1/16T"}, 3));
    return { p.begin(), p.end() };
}

void DualDissonanceAudioProcessor::prepareToPlay (double, int) {}
void DualDissonanceAudioProcessor::releaseResources() {}

void DualDissonanceAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // ETAPA INICIAL: audio passthrough intencional.
    // No se ha implementado pitch shifting ni mezcla DSP todavía.
    juce::ScopedNoDenormals noDenormals;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* DualDissonanceAudioProcessor::createEditor()
{
    return new DualDissonanceAudioProcessorEditor (*this);
}

void DualDissonanceAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void DualDissonanceAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DualDissonanceAudioProcessor();
}
