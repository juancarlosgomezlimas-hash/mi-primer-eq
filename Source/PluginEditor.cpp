#include "PluginEditor.h"

namespace
{
    const juce::Colour panel = juce::Colour(0xffe9dfc9);
    const juce::Colour panelLight = juce::Colour(0xfff5ecd9);
    const juce::Colour panelDark = juce::Colour(0xffb5a88f);
    const juce::Colour ink = juce::Colour(0xff302b23);
    const juce::Colour red = juce::Colour(0xffdf7067);
    const juce::Colour teal = juce::Colour(0xff65b9a8);
    const juce::Colour screen = juce::Colour(0xff142d2e);

    juce::String dbText(float value)
    {
        return juce::String(value, 1) + " dB";
    }
}

MiPrimerEQAudioProcessorEditor::EQLookAndFeel::EQLookAndFeel()
{
    setColour(juce::Slider::thumbColourId, juce::Colour(0xfff7eedc));
    setColour(juce::Slider::trackColourId, juce::Colour(0xff746c5d));
    setColour(juce::Slider::backgroundColourId, juce::Colour(0xffb8ad98));
    setColour(juce::Label::textColourId, ink);
    setColour(juce::TextButton::textColourOffId, ink);
    setColour(juce::TextButton::textColourOnId, ink);
}

void MiPrimerEQAudioProcessorEditor::EQLookAndFeel::drawLinearSlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float minPos, float maxPos,
    juce::Slider::SliderStyle style, juce::Slider& slider)
{
    juce::ignoreUnused(minPos, maxPos, style, slider);
    const auto track = juce::Rectangle<float>(
        (float)x + (float)width * 0.5f - 5.0f, (float)y + 5.0f,
        10.0f, (float)height - 10.0f);

    g.setColour(juce::Colour(0xff8c826f));
    g.fillRoundedRectangle(track.expanded(2.0f), 6.0f);
    g.setColour(juce::Colour(0xff302e29));
    g.fillRoundedRectangle(track, 5.0f);
    g.setColour(juce::Colour(0xffb8ad98));
    g.drawLine(track.getCentreX() - 1.0f, track.getY() + 4.0f,
               track.getCentreX() - 1.0f, track.getBottom() - 4.0f, 1.0f);

    const float thumbY = juce::jlimit((float)y + 9.0f,
                                      (float)y + (float)height - 9.0f,
                                      sliderPos);
    juce::Rectangle<float> thumb((float)x + 2.0f, thumbY - 12.0f,
                                 (float)width - 4.0f, 24.0f);

    g.setColour(juce::Colour(0x55000000));
    g.fillRoundedRectangle(thumb.translated(1.0f, 2.0f), 4.0f);
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xfffff8e8), thumb.getX(), thumb.getY(),
        juce::Colour(0xffc9bea8), thumb.getX(), thumb.getBottom(), false));
    g.fillRoundedRectangle(thumb, 4.0f);
    g.setColour(juce::Colour(0xff8f846f));
    g.drawRoundedRectangle(thumb, 4.0f, 1.0f);
    g.setColour(juce::Colour(0xff514a3e));
    g.fillRect(thumb.getX() + 4.0f, thumb.getCentreY() - 1.0f,
               thumb.getWidth() - 8.0f, 2.0f);
}

void MiPrimerEQAudioProcessorEditor::EQLookAndFeel::drawRotarySlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float rotaryStart, float rotaryEnd, juce::Slider& slider)
{
    juce::ignoreUnused(slider);
    const float diameter = (float)juce::jmin(width, height) - 12.0f;
    const float cx = (float)x + (float)width * 0.5f;
    const float cy = (float)y + (float)height * 0.5f;
    const float radius = diameter * 0.5f;
    const float angle = rotaryStart + sliderPos * (rotaryEnd - rotaryStart);

    g.setColour(juce::Colour(0x44000000));
    g.fillEllipse(cx - radius + 2.0f, cy - radius + 4.0f, diameter, diameter);
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xfffff8e9), cx - radius, cy - radius,
        juce::Colour(0xffb9ad94), cx + radius, cy + radius, true));
    g.fillEllipse(cx - radius, cy - radius, diameter, diameter);
    g.setColour(juce::Colour(0xff8d806a));
    g.drawEllipse(cx - radius, cy - radius, diameter, diameter, 1.2f);

    juce::Path pointer;
    pointer.addRoundedRectangle(-1.8f, -radius + 7.0f, 3.6f, radius * 0.43f, 1.5f);
    g.setColour(ink);
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
}

void MiPrimerEQAudioProcessorEditor::EQLookAndFeel::drawButtonBackground(
    juce::Graphics& g, juce::Button& button, const juce::Colour&,
    bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced(1.0f);
    const bool on = button.getToggleState();
    auto base = on ? juce::Colour(0xff397d75) : panelLight;
    if (down) base = base.darker(0.12f);
    else if (highlighted) base = base.brighter(0.05f);

    g.setColour(juce::Colour(0x44000000));
    g.fillRoundedRectangle(r.translated(1.0f, 2.0f), 7.0f);
    g.setColour(base);
    g.fillRoundedRectangle(r, 7.0f);
    g.setColour(on ? juce::Colour(0xff245d58) : panelDark);
    g.drawRoundedRectangle(r, 7.0f, 1.2f);
}

MiPrimerEQAudioProcessorEditor::MiPrimerEQAudioProcessorEditor(
    MiPrimerEQAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);
    setSize(1050, 820);
    setResizable(true, true);
    setResizeLimits(760, 620, 1500, 1100);

    for (int i = 0; i < MiPrimerEQAudioProcessor::numBands; ++i)
    {
        auto& slider = bandSliders[(size_t)i];
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setRange(-15.0, 15.0, 0.1);
        slider.setValue(0.0);
        slider.setDoubleClickReturnValue(true, 0.0);
        slider.setLookAndFeel(&lookAndFeel);
        addAndMakeVisible(slider);

        bandAttachments[(size_t)i] = std::make_unique<APVTS::SliderAttachment>(
            audioProcessor.parameters, "BAND" + juce::String(i + 1), slider);

        bandLabels[(size_t)i].setText(
            juce::String(MiPrimerEQAudioProcessor::bandFrequencies[(size_t)i] >= 1000.0f
                ? MiPrimerEQAudioProcessor::bandFrequencies[(size_t)i] / 1000.0f
                : MiPrimerEQAudioProcessor::bandFrequencies[(size_t)i], 1)
            + (MiPrimerEQAudioProcessor::bandFrequencies[(size_t)i] >= 1000.0f ? "k" : ""),
            juce::dontSendNotification);
        bandLabels[(size_t)i].setJustificationType(juce::Justification::centred);
        bandLabels[(size_t)i].setFont(juce::Font(15.0f, juce::Font::bold));
        addAndMakeVisible(bandLabels[(size_t)i]);

        bandValues[(size_t)i].setJustificationType(juce::Justification::centred);
        bandValues[(size_t)i].setFont(juce::Font(12.0f));
        addAndMakeVisible(bandValues[(size_t)i]);
        slider.onValueChange = [this, i]
        {
            bandValues[(size_t)i].setText(dbText((float)bandSliders[(size_t)i].getValue()),
                                          juce::dontSendNotification);
            repaint();
        };
    }

    auto setupKnob = [this](juce::Slider& s, juce::Label& label,
                            juce::Label& value, const juce::String& title,
                            double min, double max)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.setRange(min, max, 0.1);
        s.setLookAndFeel(&lookAndFeel);
        addAndMakeVisible(s);
        label.setText(title, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::Font(17.0f, juce::Font::bold));
        addAndMakeVisible(label);
        value.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(value);
        s.onValueChange = [&s, &value] {
            value.setText(dbText((float)s.getValue()), juce::dontSendNotification);
        };
    };

    setupKnob(levelSlider, levelLabel, levelValue, "Level", -18.0, 18.0);
    setupKnob(outputSlider, outputLabel, outputValue, "Out", -24.0, 12.0);
    levelAttachment = std::make_unique<APVTS::SliderAttachment>(
        audioProcessor.parameters, "LEVEL", levelSlider);
    outputAttachment = std::make_unique<APVTS::SliderAttachment>(
        audioProcessor.parameters, "OUTPUT", outputSlider);

    monoButton.setButtonText("Mono");
    monoButton.setClickingTogglesState(true);
    monoAttachment = std::make_unique<APVTS::ButtonAttachment>(
        audioProcessor.parameters, "MONO", monoButton);
    addAndMakeVisible(monoButton);

    bypassButton.setButtonText("I");
    bypassButton.setClickingTogglesState(true);
    bypassAttachment = std::make_unique<APVTS::ButtonAttachment>(
        audioProcessor.parameters, "BYPASS", bypassButton);
    addAndMakeVisible(bypassButton);

    undoButton.onClick = [this]
    {
        if (!undoHistory.empty())
        {
            restoreState(undoHistory.back());
            undoHistory.pop_back();
            lastObservedState = audioProcessor.parameters.copyState();
        }
    };
    addAndMakeVisible(undoButton);

    buttonA.onClick = [this]
    {
        if (showingB)
        {
            stateB = audioProcessor.parameters.copyState();
            restoreState(stateA);
            showingB = false;
        }
        else
        {
            stateA = audioProcessor.parameters.copyState();
            restoreState(stateB);
            showingB = true;
        }
        lastObservedState = audioProcessor.parameters.copyState();
        repaint();
    };
    buttonB.onClick = [this]
    {
        if (!showingB)
        {
            stateA = audioProcessor.parameters.copyState();
            restoreState(stateB);
            showingB = true;
        }
        lastObservedState = audioProcessor.parameters.copyState();
        repaint();
    };
    addAndMakeVisible(buttonA);
    addAndMakeVisible(buttonB);

    stateA = audioProcessor.parameters.copyState();
    stateB = stateA.createCopy();
    lastObservedState = stateA.createCopy();

    startTimerHz(30);
}

MiPrimerEQAudioProcessorEditor::~MiPrimerEQAudioProcessorEditor()
{
    stopTimer();
    for (auto& s : bandSliders) s.setLookAndFeel(nullptr);
    levelSlider.setLookAndFeel(nullptr);
    outputSlider.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void MiPrimerEQAudioProcessorEditor::restoreState(const juce::ValueTree& state)
{
    if (state.isValid())
        audioProcessor.parameters.replaceState(state.createCopy());
}

void MiPrimerEQAudioProcessorEditor::updateHistory()
{
    auto current = audioProcessor.parameters.copyState();
    if (!current.isEquivalentTo(lastObservedState))
    {
        undoHistory.push_back(lastObservedState.createCopy());
        if (undoHistory.size() > 40)
            undoHistory.erase(undoHistory.begin());
        lastObservedState = current.createCopy();
    }
}

void MiPrimerEQAudioProcessorEditor::timerCallback()
{
    updateHistory();

    const int received = audioProcessor.getSpectrumData(fftData.data(),
                                                         (int)fftData.size());
    if (received > 0)
    {
        // Keep the newest FFT-sized window in the analyzer buffer.
        if (received >= MiPrimerEQAudioProcessor::fftSize)
            juce::FloatVectorOperations::copy(fftWork.data(),
                fftData.data() + received - MiPrimerEQAudioProcessor::fftSize,
                MiPrimerEQAudioProcessor::fftSize);
        else
        {
            const int n = MiPrimerEQAudioProcessor::fftSize - received;
            std::memmove(fftWork.data(), fftWork.data() + received,
                         (size_t)n * sizeof(float));
            juce::FloatVectorOperations::copy(fftWork.data() + n,
                fftData.data(), received);
        }

        window.multiplyWithWindowingTable(fftWork.data(),
                                           MiPrimerEQAudioProcessor::fftSize);
        fft.performFrequencyOnlyForwardTransform(fftWork.data());

        for (int i = 0; i < MiPrimerEQAudioProcessor::fftSize / 2; ++i)
        {
            const float magnitude = juce::jlimit(0.0f, 1.0f,
                fftWork[(size_t)i] / 500.0f);
            smoothedSpectrum[i] = 0.78f * smoothedSpectrum[i] + 0.22f * magnitude;
        }
    }

    const float currentPeak = audioProcessor.getOutputPeak();
    meterHold = juce::jmax(currentPeak, meterHold * 0.94f);
    repaint();
}

void MiPrimerEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.fillAll(panel);

    // Outer cabinet and subtle inset border.
    g.setColour(juce::Colour(0xffc8bba2));
    g.fillRoundedRectangle(bounds.reduced(2.0f), 18.0f);
    g.setColour(panelLight);
    g.fillRoundedRectangle(bounds.reduced(6.0f), 15.0f);
    g.setColour(panelDark);
    g.drawRoundedRectangle(bounds.reduced(3.0f), 16.0f, 2.0f);

    // Header.
    g.setColour(juce::Colour(0xffd9ceb8));
    g.fillRect(6.0f, 6.0f, bounds.getWidth() - 12.0f, 100.0f);
    g.setColour(panelDark);
    g.drawLine(7.0f, 107.0f, bounds.getWidth() - 7.0f, 107.0f, 1.2f);
    g.setColour(ink);
    g.setFont(juce::Font(juce::jmin(43.0f, getWidth() * 0.043f), juce::Font::bold));
    g.drawFittedText("Graphic EQ", 0, 17, getWidth(), 65, juce::Justification::centred, 1);

    // Small decorative screws.
    for (auto p : { juce::Point<float>(36, 34),
                    juce::Point<float>((float)getWidth() - 36, 34),
                    juce::Point<float>(36, (float)getHeight() - 35),
                    juce::Point<float>((float)getWidth() - 36, (float)getHeight() - 35) })
    {
        g.setColour(juce::Colour(0xffb9ad96));
        g.fillEllipse(p.x - 12, p.y - 12, 24, 24);
        g.setColour(juce::Colour(0xff817660));
        g.drawEllipse(p.x - 12, p.y - 12, 24, 24, 1.5f);
        g.drawLine(p.x - 5, p.y, p.x + 5, p.y, 1.4f);
        g.drawLine(p.x, p.y - 5, p.x, p.y + 5, 1.4f);
    }

    // EQ scale behind the faders.
    const float top = 145.0f;
    const float bottom = (float)getHeight() * 0.49f;
    const float zeroY = (top + bottom) * 0.5f;
    const float left = 78.0f;
    const float right = (float)getWidth() - 155.0f;
    for (int db : { 15, 7, 0, -7, -15 })
    {
        const float y = juce::jmap((float)db, 15.0f, -15.0f, top, bottom);
        g.setColour(db == 0 ? juce::Colour(0xff766e5f) : juce::Colour(0xffb8ad98));
        g.drawLine(left, y, right, y, db == 0 ? 1.5f : 1.0f);
    }
    g.setColour(ink);
    g.setFont(18.0f);
    g.drawText("+15", 20, (int)top - 13, 48, 24, juce::Justification::centredRight);
    g.drawText("0", 20, (int)zeroY - 13, 48, 24, juce::Justification::centredRight);
    g.drawText("-15", 20, (int)bottom - 13, 48, 24, juce::Justification::centredRight);

    drawGraph(g);

    // Meter frame and OUT label.
    auto meter = juce::Rectangle<float>((float)getWidth() - 105.0f,
        155.0f, 42.0f, (float)getHeight() * 0.27f);
    g.setColour(ink);
    g.setFont(18.0f);
    g.drawText("OUT", meter.getX() - 5.0f, meter.getY() - 30.0f,
               meter.getWidth() + 10.0f, 25.0f, juce::Justification::centred);
    drawOutputMeter(g, meter);

    // Panel divisions and lower section.
    const float lowerY = (float)getHeight() * 0.84f;
    g.setColour(panelDark);
    g.drawLine(7.0f, lowerY, (float)getWidth() - 7.0f, lowerY, 1.3f);
    g.setColour(juce::Colour(0xffd5c9b2));
    g.drawLine((float)getWidth() * 0.34f, lowerY + 4.0f,
               (float)getWidth() * 0.47f, (float)getHeight() - 5.0f, 1.0f);
    g.drawLine((float)getWidth() * 0.66f, lowerY + 4.0f,
               (float)getWidth() * 0.53f, (float)getHeight() - 5.0f, 1.0f);
}

void MiPrimerEQAudioProcessorEditor::drawGraph(juce::Graphics& g)
{
    auto r = graphArea.toFloat();
    if (r.isEmpty()) return;

    g.setColour(juce::Colour(0xffb8ad98));
    g.fillRoundedRectangle(r.expanded(5.0f), 11.0f);
    g.setColour(screen);
    g.fillRoundedRectangle(r, 8.0f);
    g.setColour(juce::Colour(0xff657875));
    g.drawRoundedRectangle(r, 8.0f, 1.0f);

    auto plot = r.reduced(30.0f, 22.0f);
    for (int i = 0; i <= 8; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float)i / 8.0f;
        g.setColour(juce::Colour(0xff38504e));
        g.drawVerticalLine((int)x, plot.getY(), plot.getBottom());
    }
    for (int i = 0; i <= 4; ++i)
    {
        const float y = plot.getY() + plot.getHeight() * (float)i / 4.0f;
        g.setColour(juce::Colour(0xff38504e));
        g.drawHorizontalLine((int)y, plot.getX(), plot.getRight());
    }

    // Live FFT trace, logarithmic frequency axis.
    juce::Path spectrum;
    const float sampleRate = (float)audioProcessor.getSampleRate();
    const int fftBins = MiPrimerEQAudioProcessor::fftSize / 2;
    for (int px = 0; px < (int)plot.getWidth(); ++px)
    {
        const float norm = (float)px / juce::jmax(1.0f, plot.getWidth() - 1.0f);
        const float freq = 20.0f * std::pow(1000.0f, norm);
        const int bin = juce::jlimit(1, fftBins - 1,
            (int)(freq * MiPrimerEQAudioProcessor::fftSize / juce::jmax(1.0f, sampleRate)));
        const float mag = smoothedSpectrum[bin];
        const float y = juce::jmap(juce::jlimit(0.0f, 1.0f, mag),
                                   0.0f, 1.0f, plot.getBottom(), plot.getY());
        if (px == 0) spectrum.startNewSubPath(plot.getX(), y);
        else spectrum.lineTo(plot.getX() + (float)px, y);
    }
    g.setColour(teal.withAlpha(0.85f));
    g.strokePath(spectrum, juce::PathStrokeType(1.7f));

    // Red EQ response, calculated from the nine peaking filters.
    juce::Path response;
    for (int px = 0; px < (int)plot.getWidth(); ++px)
    {
        const float norm = (float)px / juce::jmax(1.0f, plot.getWidth() - 1.0f);
        const float freq = 20.0f * std::pow(1000.0f, norm);
        float totalDb = 0.0f;

        for (int b = 0; b < MiPrimerEQAudioProcessor::numBands; ++b)
        {
            const float gain = bandSliders[(size_t)b].getValue();
            const float centre = MiPrimerEQAudioProcessor::bandFrequencies[(size_t)b];
            const float octaves = std::log2(freq / centre);
            const float shape = std::exp(-0.5f * (octaves / 0.85f) * (octaves / 0.85f));
            totalDb += gain * shape;
        }

        const float y = juce::jmap(juce::jlimit(-15.0f, 15.0f, totalDb),
                                   15.0f, -15.0f, plot.getY(), plot.getBottom());
        if (px == 0) response.startNewSubPath(plot.getX(), y);
        else response.lineTo(plot.getX() + (float)px, y);
    }

    juce::Path fill = response;
    fill.lineTo(plot.getRight(), plot.getCentreY());
    fill.lineTo(plot.getX(), plot.getCentreY());
    fill.closeSubPath();
    g.setColour(red.withAlpha(0.10f));
    g.fillPath(fill);
    g.setColour(red);
    g.strokePath(response, juce::PathStrokeType(2.5f));

    g.setColour(teal);
    g.setFont(17.0f);
    g.drawText("Espectro", (int)(r.getCentreX() - 80), (int)r.getY() + 6, 80, 22,
               juce::Justification::centred);
    g.setColour(red);
    g.drawText("Curva EQ", (int)(r.getCentreX() + 5), (int)r.getY() + 6, 90, 22,
               juce::Justification::centred);
}

void MiPrimerEQAudioProcessorEditor::drawOutputMeter(juce::Graphics& g,
                                                       juce::Rectangle<float> r)
{
    g.setColour(juce::Colour(0xff302e29));
    g.fillRoundedRectangle(r, 5.0f);
    const int segments = 24;
    const float gap = 2.0f;
    const float segmentH = (r.getHeight() - 12.0f - gap * (segments - 1)) / segments;
    const float db = juce::Decibels::gainToDecibels(juce::jmax(0.00001f, meterHold));
    const int lit = juce::jlimit(0, segments,
        (int)juce::jmap(juce::jlimit(-48.0f, 0.0f, db), -48.0f, 0.0f,
                        0.0f, (float)segments));

    for (int i = 0; i < segments; ++i)
    {
        const float y = r.getBottom() - 6.0f - segmentH - (float)i * (segmentH + gap);
        juce::Colour c = i > 19 ? juce::Colour(0xffd45d4e)
                         : i > 14 ? juce::Colour(0xffe4b64e)
                                  : juce::Colour(0xff65b86b);
        g.setColour(i < lit ? c : c.withAlpha(0.16f));
        g.fillRoundedRectangle(r.getX() + 7.0f, y, r.getWidth() - 14.0f,
                               segmentH, 1.0f);
    }
    g.setColour(panelDark);
    g.drawRoundedRectangle(r, 5.0f, 1.0f);
}

void MiPrimerEQAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    const int w = area.getWidth();
    const int h = area.getHeight();

    const int faderTop = 140;
    const int faderBottom = (int)(h * 0.49f);
    const int faderHeight = faderBottom - faderTop - 35;
    const int left = 105;
    const int meterSpace = 125;
    const int usable = w - left - meterSpace - 25;
    const int column = usable / MiPrimerEQAudioProcessor::numBands;
    const int sliderWidth = juce::jmin(48, column - 8);

    for (int i = 0; i < MiPrimerEQAudioProcessor::numBands; ++i)
    {
        const int x = left + i * column + (column - sliderWidth) / 2;
        bandSliders[(size_t)i].setBounds(x, faderTop, sliderWidth, faderHeight);
        bandLabels[(size_t)i].setBounds(x - 7, faderBottom - 29, sliderWidth + 14, 22);
        bandValues[(size_t)i].setBounds(x - 9, faderBottom - 7, sliderWidth + 18, 20);
        bandValues[(size_t)i].setText(dbText((float)bandSliders[(size_t)i].getValue()),
                                      juce::dontSendNotification);
    }

    graphArea = { 65, (int)(h * 0.60f), w - 130, (int)(h * 0.19f) };

    const int bottomY = (int)(h * 0.85f);
    monoButton.setBounds(75, bottomY + 8, 112, 48);
    undoButton.setBounds(200, bottomY + 8, 115, 48);
    buttonA.setBounds(w - 250, 22, 58, 42);
    buttonB.setBounds(w - 180, 22, 58, 42);
    bypassButton.setBounds(80, 22, 68, 42);

    const int knobY = bottomY - 5;
    levelLabel.setBounds(w / 2 - 165, knobY + 12, 75, 28);
    levelSlider.setBounds(w / 2 - 95, knobY - 4, 82, 82);
    levelValue.setBounds(w / 2 - 105, knobY + 76, 100, 22);

    outputLabel.setBounds(w - 245, knobY + 12, 65, 28);
    outputSlider.setBounds(w - 190, knobY - 4, 82, 82);
    outputValue.setBounds(w - 200, knobY + 76, 100, 22);
}

