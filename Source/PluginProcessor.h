#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>

class MiPrimerEQAudioProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numBands = 9;
    static constexpr int fftSize = 2048;
    static constexpr int spectrumFifoSize = 8192;

    MiPrimerEQAudioProcessor();
    ~MiPrimerEQAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState parameters;

    static constexpr std::array<float, numBands> bandFrequencies
    {
        20.0f, 50.0f, 100.0f, 200.0f, 400.0f,
        800.0f, 1600.0f, 3200.0f, 6400.0f
    };

    float getOutputPeak() const noexcept { return outputPeak.load(std::memory_order_relaxed); }

    // Called by the editor timer. Lock-free single-producer/single-consumer FIFO.
    int getSpectrumData(float* destination, int maximumSamples) noexcept;

private:
    using Filter = juce::dsp::IIR::Filter<float>;
    std::array<std::array<Filter, numBands>, 2> filters;

    std::array<std::atomic<float>*, numBands> bandParams {};
    std::atomic<float>* levelParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* monoParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    std::array<float, numBands> lastGains {};
    double currentSampleRate = 44100.0;

    juce::LinearSmoothedValue<float> inputGain;
    juce::LinearSmoothedValue<float> outputGain;
    std::atomic<float> outputPeak { 0.0f };

    juce::AbstractFifo spectrumFifo { spectrumFifoSize };
    std::array<float, spectrumFifoSize> spectrumBuffer {};

    void updateFilters();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MiPrimerEQAudioProcessor)
};
