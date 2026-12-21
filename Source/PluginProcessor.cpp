#include "PluginProcessor.h"
#include "PluginEditor.h"

MiPrimerEQAudioProcessor::MiPrimerEQAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
MiPrimerEQAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < numBands; ++i)
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"band" + juce::String(i), 1},
            "Band " + juce::String(i + 1),
            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"output", 1}, "Out",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    return layout;
}

void MiPrimerEQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec{ sampleRate,
        static_cast<juce::uint32>(samplesPerBlock), 2 };
    for (auto& f : filters) f.prepare(spec);
    updateFilters();
}

bool MiPrimerEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void MiPrimerEQAudioProcessor::updateFilters()
{
    for (int i = 0; i < numBands; ++i)
    {
        auto gain = juce::Decibels::decibelsToGain(
            apvts.getRawParameterValue("band" + juce::String(i))->load());
        *filters[(size_t)i].state = *Coeffs::makePeakFilter(
            currentSampleRate, frequencies[i], 1.4f, gain);
    }
}

void MiPrimerEQAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    updateFilters();

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    for (auto& f : filters) f.process(context);

    auto outGain = juce::Decibels::decibelsToGain(
        apvts.getRawParameterValue("output")->load());
    buffer.applyGain(outGain);
}

juce::AudioProcessorEditor* MiPrimerEQAudioProcessor::createEditor()
{
    return new MiPrimerEQAudioProcessorEditor(*this);
}

void MiPrimerEQAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MiPrimerEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MiPrimerEQAudioProcessor();
}
