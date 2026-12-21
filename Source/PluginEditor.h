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
    using APVTS = juce::AudioProcessorValueTreeState;

    class EQLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        EQLookAndFeel();
        void drawLinearSlider(juce::Graphics&, int, int, int, int,
                              float, float, float,
                              juce::Slider::SliderStyle, juce::Slider&) override;
        void drawRotarySlider(juce::Graphics&, int, int, int, int, float,
                              float, float, juce::Slider&) override;
        void drawButtonBackground(juce::Graphics&, juce::Button&,
                                 const juce::Colour&, bool, bool) override;
    };

    MiPrimerEQAudioProcessor& audioProcessor;
    EQLookAndFeel lookAndFeel;

    std::array<juce::Slider, MiPrimerEQAudioProcessor::numBands> bandSliders;
    std::array<std::unique_ptr<APVTS::SliderAttachment>,
               MiPrimerEQAudioProcessor::numBands> bandAttachments;
    std::array<juce::Label, MiPrimerEQAudioProcessor::numBands> bandLabels;
    std::array<juce::Label, MiPrimerEQAudioProcessor::numBands> bandValues;

    juce::Slider levelSlider, outputSlider;
    juce::Label levelLabel, outputLabel, levelValue, outputValue;
    std::unique_ptr<APVTS::SliderAttachment> levelAttachment, outputAttachment;

    juce::ToggleButton monoButton, bypassButton;
    juce::TextButton undoButton { "↶ Undo" };
    juce::TextButton buttonA { "A" }, buttonB { "B" };
    std::unique_ptr<APVTS::ButtonAttachment> monoAttachment, bypassAttachment;

    juce::Rectangle<int> graphArea;
    std::array<float, MiPrimerEQAudioProcessor::fftSize> fftData {};
    std::array<float, MiPrimerEQAudioProcessor::fftSize * 2> fftWork {};
    juce::dsp::FFT fft { 11 };
    juce::dsp::WindowingFunction<float> window {
        MiPrimerEQAudioProcessor::fftSize,
        juce::dsp::WindowingFunction<float>::hann
    };

    std::vector<float> history;
    juce::ValueTree stateA, stateB, lastObservedState;
    std::vector<juce::ValueTree> undoHistory;
    bool showingB = false;
    float meterHold = 0.0f;
    float smoothedSpectrum[MiPrimerEQAudioProcessor::fftSize / 2] {};

    void timerCallback() override;
    void drawGraph(juce::Graphics&);
    void drawOutputMeter(juce::Graphics&, juce::Rectangle<float>);
    void updateHistory();
    void restoreState(const juce::ValueTree&);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MiPrimerEQAudioProcessorEditor)
};
