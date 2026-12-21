#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MiPrimerEQAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit MiPrimerEQAudioProcessorEditor(MiPrimerEQAudioProcessor&);
    ~MiPrimerEQAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Spectrum : public juce::Component
    {
        explicit Spectrum(MiPrimerEQAudioProcessor& p) : proc(p) {}
        void paint(juce::Graphics&) override;
        void update();
        MiPrimerEQAudioProcessor& proc;
        juce::dsp::FFT fft { MiPrimerEQAudioProcessor::fftOrder };
        juce::dsp::WindowingFunction<float> window {
            (size_t)MiPrimerEQAudioProcessor::fftSize,
            juce::dsp::WindowingFunction<float>::hann };
        std::array<float, 256> smooth {};
    };

    struct FaderLook : public juce::LookAndFeel_V4
    {
        void drawLinearSlider(juce::Graphics&, int, int, int, int,
                              float, float, float,
                              juce::Slider::SliderStyle, juce::Slider&) override;
        void drawRotarySlider(juce::Graphics&, int, int, int, int,
                              float, float, float, juce::Slider&) override;
    };

    MiPrimerEQAudioProcessor& proc;
    FaderLook look;
    Spectrum spectrum;

    std::array<juce::Slider, 9> bands;
    std::array<juce::Label, 9> freqLabels;
    std::array<juce::Label, 9> gainLabels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 9> bandAtt;

    juce::Slider levelKnob, outKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAtt, outAtt;
    juce::TextButton monoBtn { "Mono" }, undoBtn { "Undo" },
                     abBtn { "A/B" }, bypassBtn { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAtt, bypassAtt;
    float meterDb = -60.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MiPrimerEQAudioProcessorEditor)
};
