#include "PluginProcessor.h"
#include "PluginEditor.h"

MiPrimerEQAudioProcessor::MiPrimerEQAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createLayout())
{
    lastGains.fill(999.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout
MiPrimerEQAudioProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    for (int i = 0; i < 9; ++i)
        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"band" + juce::String(i), 1},
            "Band " + juce::String(i),
            juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"level", 1}, "Level",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"out", 1}, "Out",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"mono", 1}, "Mono", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"bypass", 1}, "Bypass", false));
    return { p.begin(), p.end() };
}

bool MiPrimerEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MiPrimerEQAudioProcessor::prepareToPlay(double sr, int)
{
    sampleRate = sr;
    juce::dsp::ProcessSpec spec{sr, 512, 2};
    for (auto& ch : filters)
        for (auto& f : ch) { f.prepare(spec); f.reset(); }
    lastGains.fill(999.0f);
    fifoIndex = 0;
}

void MiPrimerEQAudioProcessor::updateFilters()
{
    for (int i = 0; i < 9; ++i)
    {
        float g = apvts.getRawParameterValue("band" + juce::String(i))->load();
        if (std::abs(g - lastGains[(size_t)i]) < 0.01f) continue;
        lastGains[(size_t)i] = g;
        auto c = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            sampleRate, freqs[(size_t)i], 1.1f,
            juce::Decibels::decibelsToGain(g));
        for (auto& ch : filters)
            *ch[(size_t)i].coefficients = *c;
    }
}

void MiPrimerEQAudioProcessor::pushSample(float s)
{
    if (fifoIndex == fftSize)
    {
        if (!fftReady.load())
        {
            std::copy(fifo, fifo + fftSize, fftData);
            std::fill(fftData + fftSize, fftData + fftSize * 2, 0.0f);
            fftReady.store(true);
        }
        fifoIndex = 0;
    }
    fifo[fifoIndex++] = s;
}

void MiPrimerEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                             juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int chans = juce::jmin(2, buffer.getNumChannels());
    const bool bypass = apvts.getRawParameterValue("bypass")->load() > 0.5f;

    if (!bypass)
    {
        updateFilters();
        float level = juce::Decibels::decibelsToGain(
            apvts.getRawParameterValue("level")->load());
        for (int ch = 0; ch < chans; ++ch)
        {
            auto* d = buffer.getWritePointer(ch);
            for (int i = 0; i < n; ++i)
            {
                float s = d[i] * level;
                for (int b = 0; b < 9; ++b)
                    s = filters[(size_t)ch][(size_t)b].processSample(s);
                d[i] = s;
            }
        }
        if (apvts.getRawParameterValue("mono")->load() > 0.5f && chans == 2)
        {
            auto* l = buffer.getWritePointer(0);
            auto* r = buffer.getWritePointer(1);
            for (int i = 0; i < n; ++i) { float m = (l[i] + r[i]) * 0.5f; l[i] = r[i] = m; }
        }
        buffer.applyGain(juce::Decibels::decibelsToGain(
            apvts.getRawParameterValue("out")->load()));
    }

    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        float s = buffer.getSample(0, i);
        if (chans == 2) s = (s + buffer.getSample(1, i)) * 0.5f;
        peak = juce::jmax(peak, std::abs(s));
        pushSample(s);
    }
    float prev = outLevel.load();
    outLevel.store(juce::jmax(peak, prev * 0.92f));
}

juce::AudioProcessorEditor* MiPrimerEQAudioProcessor::createEditor()
{
    return new MiPrimerEQAudioProcessorEditor(*this);
}

void MiPrimerEQAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, dest);
}

void MiPrimerEQAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MiPrimerEQAudioProcessor();
}
