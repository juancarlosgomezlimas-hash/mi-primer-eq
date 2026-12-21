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
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"low", 1}, "Graves",
        juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mid", 1}, "Medios",
        juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"high", 1}, "Agudos",
        juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"output", 1}, "Volumen",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    return layout;
}

void MiPrimerEQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec{ sampleRate,
        static_cast<juce::uint32>(samplesPerBlock), 2 };
    lowShelf.prepare(spec);
    midPeak.prepare(spec);
    highShelf.prepare(spec);
    updateFilters();
}

bool MiPrimerEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void MiPrimerEQAudioProcessor::updateFilters()
{
    auto lowGain = juce::Decibels::decibelsToGain(
        apvts.getRawParameterValue("low")->load());
    auto midGain = juce::Decibels::decibelsToGain(
        apvts.getRawParameterValue("mid")->load());
    auto highGain = juce::Decibels::decibelsToGain(
        apvts.getRawParameterValue("high")->load());

    *lowShelf.state = *Coeffs::makeLowShelf(
        currentSampleRate, 200.0f, 0.707f, lowGain);
    *midPeak.state = *Coeffs::makePeakFilter(
        currentSampleRate, 1000.0f, 1.0f, midGain);
    *highShelf.state = *Coeffs::makeHighShelf(
        currentSampleRate, 4000.0f, 0.707f, highGain);
}

void MiPrimerEQAudioProcessor::processBlock(
    juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    updateFilters();

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    lowShelf.process(context);
    midPeak.process(context);
    highShelf.process(context);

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
