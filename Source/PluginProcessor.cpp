#include "PluginProcessor.h"
#include "PluginEditor.h"

MiPrimerEQAudioProcessor::MiPrimerEQAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (int i = 0; i < numBands; ++i)
        bandParams[(size_t)i] = parameters.getRawParameterValue("BAND" + juce::String(i + 1));

    levelParam = parameters.getRawParameterValue("LEVEL");
    outputParam = parameters.getRawParameterValue("OUTPUT");
    monoParam = parameters.getRawParameterValue("MONO");
    bypassParam = parameters.getRawParameterValue("BYPASS");
    lastGains.fill(999.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout
MiPrimerEQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < numBands; ++i)
    {
        const auto id = "BAND" + juce::String(i + 1);
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID { id, 1 },
            "Band " + juce::String(i + 1),
            juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f),
            0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));
    }

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "LEVEL", 1 }, "Level",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "OUTPUT", 1 }, "Out",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "MONO", 1 }, "Mono", false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "BYPASS", 1 }, "Bypass", false));

    return layout;
}

bool MiPrimerEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono()
                      || in == juce::AudioChannelSet::stereo());
}

void MiPrimerEQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    currentSampleRate = sampleRate;

    inputGain.reset(sampleRate, 0.025);
    outputGain.reset(sampleRate, 0.025);
    inputGain.setCurrentAndTargetValue(1.0f);
    outputGain.setCurrentAndTargetValue(1.0f);

    for (auto& channel : filters)
        for (auto& filter : channel)
            filter.reset();

    lastGains.fill(999.0f);
    updateFilters();
    outputPeak.store(0.0f);
    spectrumFifo.reset();
}

void MiPrimerEQAudioProcessor::releaseResources()
{
}

void MiPrimerEQAudioProcessor::updateFilters()
{
    const auto nyquistLimit = static_cast<float>(currentSampleRate * 0.45);

    for (int band = 0; band < numBands; ++band)
    {
        const float gain = bandParams[(size_t)band]->load(std::memory_order_relaxed);
        if (std::abs(gain - lastGains[(size_t)band]) < 0.0001f)
            continue;

        const float frequency = juce::jlimit(20.0f, nyquistLimit, bandFrequencies[(size_t)band]);
        auto coeff = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            currentSampleRate, frequency, 1.0,
            juce::Decibels::decibelsToGain(gain));

        for (int channel = 0; channel < 2; ++channel)
            filters[(size_t)channel][(size_t)band].coefficients = coeff;

        lastGains[(size_t)band] = gain;
    }
}

void MiPrimerEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();

    updateFilters();

    inputGain.setTargetValue(juce::Decibels::decibelsToGain(
        levelParam->load(std::memory_order_relaxed)));
    outputGain.setTargetValue(juce::Decibels::decibelsToGain(
        outputParam->load(std::memory_order_relaxed)));

    const bool mono = monoParam->load(std::memory_order_relaxed) > 0.5f;
    const bool bypass = bypassParam->load(std::memory_order_relaxed) > 0.5f;

    auto* left = buffer.getWritePointer(0);
    auto* right = channels > 1 ? buffer.getWritePointer(1) : nullptr;

    float peak = 0.0f;

    // Reserve one contiguous FIFO write region for this block.
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    spectrumFifo.prepareToWrite(samples, start1, size1, start2, size2);

    auto processSample = [&](float x, int channel)
    {
        if (!bypass)
            for (int band = 0; band < numBands; ++band)
                x = filters[(size_t)channel][(size_t)band].processSample(x);
        return x;
    };

    for (int i = 0; i < samples; ++i)
    {
        const float in = inputGain.getNextValue();
        float l = left[i] * in;
        float r = right != nullptr ? right[i] * in : l;

        l = processSample(l, 0);
        if (right != nullptr)
            r = processSample(r, 1);

        if (mono)
        {
            const float m = 0.5f * (l + r);
            l = m;
            r = m;
        }

        const float out = outputGain.getNextValue();
        l *= out;
        r *= out;

        left[i] = l;
        if (right != nullptr)
            right[i] = r;

        peak = juce::jmax(peak, juce::jmax(std::abs(l), std::abs(r)));

        const float spectrumSample = 0.5f * (l + r);
        if (i < size1) spectrumBuffer[(size_t)(start1 + i)] = spectrumSample;
        else if (i < size1 + size2) spectrumBuffer[(size_t)(start2 + i - size1)] = spectrumSample;
    }

    spectrumFifo.finishedWrite(size1 + size2);
    outputPeak.store(peak, std::memory_order_relaxed);
}

int MiPrimerEQAudioProcessor::getSpectrumData(float* destination, int maximumSamples) noexcept
{
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    spectrumFifo.prepareToRead(maximumSamples, start1, size1, start2, size2);

    if (size1 > 0)
        juce::FloatVectorOperations::copy(destination, spectrumBuffer.data() + start1, size1);
    if (size2 > 0)
        juce::FloatVectorOperations::copy(destination + size1, spectrumBuffer.data() + start2, size2);

    spectrumFifo.finishedRead(size1 + size2);
    return size1 + size2;
}

void MiPrimerEQAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MiPrimerEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* MiPrimerEQAudioProcessor::createEditor()
{
    return new MiPrimerEQAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MiPrimerEQAudioProcessor();
}
