#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MiPrimerEQAudioProcessorEditor
    : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MiPrimerEQAudioProcessorEditor(MiPrimerEQAudioProcessor&);
    ~MiPrimerEQAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(); }

    MiPrimerEQAudioProcessor& processor;

    std::array<juce::Slider, MiPrimerEQAudioProcessor::numBands> bandSliders;
    std::array<juce::Label, MiPrimerEQAudioProcessor::numBands> bandLabels;
    juce::Slider outputSlider;
    juce::Label outputLabel;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::array<std::unique_ptr<Attachment>,
               MiPrimerEQAudioProcessor::numBands> bandAtts;
    std::unique_ptr<Attachment> outputAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MiPrimerEQAudioProcessorEditor)
};
