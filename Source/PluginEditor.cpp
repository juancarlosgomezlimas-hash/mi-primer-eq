#include "PluginEditor.h"

MiPrimerEQAudioProcessorEditor::MiPrimerEQAudioProcessorEditor(
    MiPrimerEQAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    const char* names[9] = { "20", "50", "100", "200", "400",
                             "800", "1.6k", "3.2k", "6.4k" };

    for (int i = 0; i < MiPrimerEQAudioProcessor::numBands; ++i)
    {
        auto& s = bandSliders[(size_t)i];
        s.setSliderStyle(juce::Slider::LinearVertical);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.setColour(juce::Slider::thumbColourId, juce::Colour(0xff222222));
        s.setColour(juce::Slider::trackColourId, juce::Colour(0xffbbbbbb));
        addAndMakeVisible(s);

        auto& l = bandLabels[(size_t)i];
        l.setText(names[i], juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, juce::Colour(0xff222222));
        addAndMakeVisible(l);

        bandAtts[(size_t)i] = std::make_unique<Attachment>(
            processor.apvts, "band" + juce::String(i), s);
    }

    outputSlider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    outputSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    addAndMakeVisible(outputSlider);
    outputLabel.setText("Out", juce::dontSendNotification);
    outputLabel.setJustificationType(juce::Justification::centred);
    outputLabel.setColour(juce::Label::textColourId, juce::Colour(0xff222222));
    addAndMakeVisible(outputLabel);
    outputAtt = std::make_unique<Attachment>(
        processor.apvts, "output", outputSlider);

    setSize(900, 560);
    startTimerHz(30);
}

void MiPrimerEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xfff2ead8));
    g.setColour(juce::Colour(0xff222222));
    g.setFont(juce::FontOptions(26.0f).withStyle("Bold"));
    g.drawText("Graphic EQ", 30, 10, 300, 40,
               juce::Justification::centredLeft);

    auto curve = juce::Rectangle<int>(30, 400, 720, 130);
    g.setColour(juce::Colour(0xff101418));
    g.fillRoundedRectangle(curve.toFloat(), 8.0f);

    g.setColour(juce::Colours::white.withAlpha(0.25f));
    for (int i = 1; i < 4; ++i)
        g.drawHorizontalLine(curve.getY() + curve.getHeight() * i / 4,
                             (float)curve.getX(), (float)curve.getRight());

    juce::Path path;
    for (int i = 0; i < MiPrimerEQAudioProcessor::numBands; ++i)
    {
        float gain = processor.apvts.getRawParameterValue(
            "band" + juce::String(i))->load();
        float x = curve.getX() + curve.getWidth()
            * (float)i / (MiPrimerEQAudioProcessor::numBands - 1);
        float y = curve.getCentreY() - (gain / 12.0f) * 55.0f;
        if (i == 0) path.startNewSubPath(x, y);
        else path.lineTo(x, y);
    }
    g.setColour(juce::Colours::red);
    g.strokePath(path, juce::PathStrokeType(3.0f));
}

void MiPrimerEQAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(30);
    area.removeFromTop(50);
    auto faders = area.removeFromTop(300);
    int w = faders.getWidth() / MiPrimerEQAudioProcessor::numBands;

    for (int i = 0; i < MiPrimerEQAudioProcessor::numBands; ++i)
    {
        auto col = faders.removeFromLeft(w);
        bandLabels[(size_t)i].setBounds(col.removeFromBottom(25));
        bandSliders[(size_t)i].setBounds(col.reduced(18, 0));
    }

    outputLabel.setBounds(780, 400, 90, 25);
    outputSlider.setBounds(780, 425, 90, 105);
}
