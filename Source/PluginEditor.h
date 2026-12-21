#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MiPrimerEQAudioProcessorEditor
    : public juce::AudioProcessorEditor
{
public:
    explicit MiPrimerEQAudioProcessorEditor(
        MiPrimerEQAudioProcessor&);
    ~MiPrimerEQAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    MiPrimerEQAudioProcessor& processor;

    juce::Slider lowSlider, midSlider, highSlider, outputSlider;
    juce::Label lowLabel, midLabel, highLabel, outputLabel;

    using Attachment =
        juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> lowAtt, midAtt, highAtt, outputAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(
        MiPrimerEQAudioProcessorEditor)
};
