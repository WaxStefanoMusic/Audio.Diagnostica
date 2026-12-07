#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace ad
{
PluginProcessor::PluginProcessor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    capture.prepare (sampleRate, getTotalNumInputChannels());
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && out == layouts.getMainInputChannelSet();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    auto hostIsPlaying = false;
    auto songSeconds = -1.0;

    if (auto* playHead = getPlayHead())
    {
        if (const auto position = playHead->getPosition())
        {
            hostIsPlaying = position->getIsPlaying();

            if (const auto seconds = position->getTimeInSeconds())
                songSeconds = *seconds;
        }
    }

    // Il plugin ascolta soltanto: l'audio passa invariato.
    capture.process (buffer, juce::jmin (getTotalNumInputChannels(), buffer.getNumChannels()),
                     hostIsPlaying, songSeconds);

    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement xml ("AudioDiagnostica");
    xml.setAttribute ("width", editorWidth.load());
    xml.setAttribute ("height", editorHeight.load());
    copyXmlToBinary (xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName ("AudioDiagnostica"))
        {
            editorWidth = xml->getIntAttribute ("width", 1100);
            editorHeight = xml->getIntAttribute ("height", 760);
        }
    }
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ad::PluginProcessor();
}
