#include "SpectrumEQComponent.h"

#include "Config/ColourPalette.h"
#include "Config/ParameterIDs.h"

#include <cmath>

namespace aurora
{
namespace
{
constexpr float analyzerMinimumDb = -72.0f;
constexpr float analyzerMaximumDb = 0.0f;
constexpr float displayMinimumHz = 30.0f;
constexpr float displayMaximumHz = 18000.0f;

juce::Colour ledColour(float normalisedHeight)
{
    if (normalisedHeight > 0.84f) return colours::red;
    if (normalisedHeight > 0.66f) return colours::amber;
    return colours::green;
}
}

SpectrumEQComponent::SpectrumEQComponent(juce::AudioProcessorValueTreeState& parameters,
                                         AnalyzerFIFO& input,
                                         AnalyzerFIFO& output,
                                         std::function<double()> currentSampleRate)
    : state(parameters),
      inputAnalyzer(input),
      outputAnalyzer(output),
      sampleRate(std::move(currentSampleRate))
{
    setOpaque(true);
    setTooltip("Arduino-style LED graphic equalizer with live input/output spectrum and draggable six-band parametric EQ. Drag a node for frequency and gain, use the wheel for Q, or double-click to reset.");
    startTimerHz(30);
}

juce::Rectangle<float> SpectrumEQComponent::plotBounds() const
{
    return getLocalBounds().toFloat().reduced(1.0f)
        .withTrimmedTop(48.0f)
        .withTrimmedBottom(28.0f)
        .withTrimmedLeft(44.0f)
        .withTrimmedRight(12.0f);
}

float SpectrumEQComponent::frequencyToX(float frequency) const
{
    const auto plot = plotBounds();
    return juce::jmap(std::log10(juce::jlimit(20.0f, 20000.0f, frequency)),
                      std::log10(20.0f), std::log10(20000.0f), plot.getX(), plot.getRight());
}

float SpectrumEQComponent::xToFrequency(float x) const
{
    const auto plot = plotBounds();
    return std::pow(10.0f, juce::jmap(juce::jlimit(plot.getX(), plot.getRight(), x),
                                     plot.getX(), plot.getRight(),
                                     std::log10(20.0f), std::log10(20000.0f)));
}

float SpectrumEQComponent::gainToY(float gain) const
{
    const auto plot = plotBounds();
    return juce::jmap(gain, 12.0f, -12.0f, plot.getY(), plot.getBottom());
}

float SpectrumEQComponent::yToGain(float y) const
{
    const auto plot = plotBounds();
    return juce::jmap(juce::jlimit(plot.getY(), plot.getBottom(), y),
                      plot.getY(), plot.getBottom(), 12.0f, -12.0f);
}

juce::Point<float> SpectrumEQComponent::nodePosition(int band) const
{
    return {frequencyToX(state.getRawParameterValue(
                             params::eqBandFrequency[static_cast<size_t>(band)])->load()),
            gainToY(state.getRawParameterValue(
                        params::eqBandGain[static_cast<size_t>(band)])->load())};
}

float SpectrumEQComponent::analyzerBandLevel(
    const std::array<float, FFTAnalyzer::bins>& values, int band) const
{
    const auto sr = juce::jmax(1.0, sampleRate());
    const auto bandStart = static_cast<float>(band) / static_cast<float>(displayBands);
    const auto bandEnd = static_cast<float>(band + 1) / static_cast<float>(displayBands);
    const auto low = std::pow(10.0f, juce::jmap(bandStart,
                                               std::log10(displayMinimumHz),
                                               std::log10(displayMaximumHz)));
    const auto high = std::pow(10.0f, juce::jmap(bandEnd,
                                                std::log10(displayMinimumHz),
                                                std::log10(displayMaximumHz)));
    const auto first = juce::jlimit(1, FFTAnalyzer::bins - 1,
                                    static_cast<int>(std::floor(low * FFTAnalyzer::fftSize / sr)));
    const auto last = juce::jlimit(first, FFTAnalyzer::bins - 1,
                                   static_cast<int>(std::ceil(high * FFTAnalyzer::fftSize / sr)));
    auto level = analyzerMinimumDb;
    for (auto bin = first; bin <= last; ++bin)
        level = juce::jmax(level, values[static_cast<size_t>(bin)]);
    return juce::jlimit(0.0f, 1.0f,
                        juce::jmap(level, analyzerMinimumDb, analyzerMaximumDb, 0.0f, 1.0f));
}

void SpectrumEQComponent::updatePeakHold(
    const std::array<float, FFTAnalyzer::bins>& values,
    std::array<float, displayBands>& peaks,
    std::array<int, displayBands>& ages)
{
    for (auto band = 0; band < displayBands; ++band)
    {
        const auto level = analyzerBandLevel(values, band);
        const auto index = static_cast<size_t>(band);
        if (level >= peaks[index])
        {
            peaks[index] = level;
            ages[index] = 0;
        }
        else if (++ages[index] > peakHoldFrames)
        {
            peaks[index] = juce::jmax(level, peaks[index] - 0.018f);
        }
    }
}

void SpectrumEQComponent::timerCallback()
{
    if (state.getRawParameterValue(params::analyzerEnabled)->load() < 0.5f
        || state.getRawParameterValue(params::analyzerFreeze)->load() > 0.5f)
        return;

    const auto smoothing = state.getRawParameterValue(params::analyzerSmoothing)->load() * 0.0098f;
    const auto inputUpdated = inputAnalyzer.update(smoothing);
    const auto outputUpdated = outputAnalyzer.update(smoothing);
    if (inputUpdated) updatePeakHold(inputAnalyzer.magnitudes(), inputPeakHold, inputPeakAge);
    if (outputUpdated) updatePeakHold(outputAnalyzer.magnitudes(), outputPeakHold, outputPeakAge);
    if (inputUpdated || outputUpdated) repaint();
}

void SpectrumEQComponent::drawLedSpectrum(
    juce::Graphics& g,
    juce::Rectangle<float> plot,
    const std::array<float, FFTAnalyzer::bins>& values,
    const std::array<float, displayBands>& peaks,
    bool secondary,
    bool splitBars)
{
    const auto segments = juce::jlimit(10, 20, static_cast<int>(plot.getHeight() / 11.0f));
    const auto slotWidth = plot.getWidth() / static_cast<float>(displayBands);
    const auto segmentGap = juce::jlimit(1.0f, 2.6f, plot.getHeight() * 0.008f);
    const auto segmentHeight = (plot.getHeight() - segmentGap * static_cast<float>(segments - 1))
                             / static_cast<float>(segments);

    for (auto band = 0; band < displayBands; ++band)
    {
        const auto level = analyzerBandLevel(values, band);
        const auto litSegments = juce::roundToInt(level * static_cast<float>(segments));
        auto bar = juce::Rectangle<float>(plot.getX() + static_cast<float>(band) * slotWidth,
                                          plot.getY(), slotWidth, plot.getHeight())
                       .reduced(juce::jmax(1.0f, slotWidth * 0.13f), 0.0f);
        if (splitBars)
        {
            const auto halfWidth = (bar.getWidth() - 1.0f) * 0.5f;
            bar = secondary ? bar.removeFromLeft(halfWidth) : bar.removeFromRight(halfWidth);
        }

        for (auto segment = 0; segment < segments; ++segment)
        {
            const auto heightPosition = static_cast<float>(segment + 1) / static_cast<float>(segments);
            const auto colour = ledColour(heightPosition);
            const auto y = plot.getBottom()
                         - static_cast<float>(segment + 1) * segmentHeight
                         - static_cast<float>(segment) * segmentGap;
            const auto cell = juce::Rectangle<float>(bar.getX(), y, bar.getWidth(), segmentHeight);
            const auto active = segment < litSegments;
            g.setColour(colour.withAlpha(active ? (secondary ? 0.48f : 0.98f)
                                                : (secondary ? 0.035f : 0.075f)));
            g.fillRoundedRectangle(cell, juce::jmin(2.2f, cell.getHeight() * 0.35f));
            if (active && !secondary)
            {
                g.setColour(colour.withAlpha(0.20f));
                g.drawRoundedRectangle(cell.expanded(0.7f), 2.4f, 1.0f);
            }
        }

        if (peaks[static_cast<size_t>(band)] > 0.015f)
        {
            const auto peakSegment = juce::jlimit(0, segments - 1,
                juce::roundToInt(peaks[static_cast<size_t>(band)] * static_cast<float>(segments - 1)));
            const auto peakY = plot.getBottom()
                             - static_cast<float>(peakSegment + 1) * segmentHeight
                             - static_cast<float>(peakSegment) * segmentGap;
            g.setColour((secondary ? colours::muted : colours::cyan)
                            .withAlpha(secondary ? 0.50f : 0.92f));
            g.fillRoundedRectangle(
                {bar.getX(), peakY, bar.getWidth(), juce::jmax(1.3f, segmentHeight * 0.22f)}, 1.0f);
        }
    }
}

void SpectrumEQComponent::drawEqResponse(juce::Graphics& g, juce::Rectangle<float> plot)
{
    const auto currentSampleRate = juce::jmax(1.0, sampleRate());
    juce::Path response;
    for (auto x = static_cast<int>(plot.getX()); x <= static_cast<int>(plot.getRight()); x += 2)
    {
        const auto frequency = xToFrequency(static_cast<float>(x));
        double responseDb = 0.0;
        for (auto band = 0; band < 6; ++band)
        {
            const auto index = static_cast<size_t>(band);
            if (state.getRawParameterValue(params::eqBandEnabled[index])->load() < 0.5f) continue;
            const auto centre = state.getRawParameterValue(params::eqBandFrequency[index])->load();
            const auto gain = state.getRawParameterValue(params::eqBandGain[index])->load();
            const auto q = state.getRawParameterValue(params::eqBandQ[index])->load();
            using Coefficients = juce::dsp::IIR::Coefficients<float>;
            Coefficients::Ptr coefficients;
            if (band == 0)
                coefficients = Coefficients::makeLowShelf(currentSampleRate, centre, 0.707f,
                    juce::Decibels::decibelsToGain(gain));
            else if (band == 5)
                coefficients = Coefficients::makeHighShelf(currentSampleRate, centre, 0.707f,
                    juce::Decibels::decibelsToGain(gain));
            else
                coefficients = Coefficients::makePeakFilter(currentSampleRate, centre, q,
                    juce::Decibels::decibelsToGain(gain));
            responseDb += juce::Decibels::gainToDecibels(
                static_cast<float>(coefficients->getMagnitudeForFrequency(frequency, currentSampleRate)));
        }
        const auto y = gainToY(juce::jlimit(-12.0f, 12.0f, static_cast<float>(responseDb)));
        if (x == static_cast<int>(plot.getX())) response.startNewSubPath(static_cast<float>(x), y);
        else response.lineTo(static_cast<float>(x), y);
    }

    g.setColour(colours::background.withAlpha(0.82f));
    g.strokePath(response, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    g.setColour(colours::green.withAlpha(
        state.getRawParameterValue(params::eqEnabled)->load() > 0.5f ? 0.98f : 0.30f));
    g.strokePath(response, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
}

void SpectrumEQComponent::paint(juce::Graphics& g)
{
    juce::ColourGradient background(colours::panelElevated, 0.0f, 0.0f,
                                    colours::background, 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(background);
    g.fillAll();

    const auto card = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(colours::border);
    g.drawRoundedRectangle(card, 10.0f, 1.0f);

    g.setColour(colours::cyan);
    g.fillRoundedRectangle({15.0f, 12.0f, 4.0f, 24.0f}, 2.0f);
    g.setColour(colours::text);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawFittedText("ARDUINO-STYLE 24-BAND SPECTRUM + EQ", 27, 7,
                     juce::jmax(170, getWidth() - 300), 20,
                     juce::Justification::centredLeft, 1, 0.72f);
    g.setColour(colours::textSecondary);
    g.setFont(juce::FontOptions(9.5f));
    g.drawText("SEGMENTED FFT / PEAK HOLD", 27, 25, 220, 15, juce::Justification::centredLeft);

    const auto mode = static_cast<int>(state.getRawParameterValue(params::analyzerMode)->load());
    if (getWidth() > 560)
    {
        auto legend = juce::Rectangle<int>(getWidth() - 285, 9, 270, 30);
        const auto legendItem = [&g](juce::Rectangle<int> area, juce::Colour colour,
                                     const juce::String& text, bool active)
        {
            g.setColour(colour.withAlpha(active ? 0.95f : 0.22f));
            g.fillRoundedRectangle(area.removeFromLeft(8).toFloat().reduced(0.0f, 9.0f), 2.0f);
            area.removeFromLeft(5);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(text, area, juce::Justification::centredLeft);
        };
        legendItem(legend.removeFromLeft(76), colours::muted, "INPUT", mode == 0 || mode == 2);
        legendItem(legend.removeFromLeft(82), colours::cyan, "OUTPUT", mode == 1 || mode == 2);
        g.setColour(colours::textSecondary);
        g.setFont(juce::FontOptions(9.0f));
        g.drawText("DRAG NODES / WHEEL Q", legend, juce::Justification::centredRight);
    }

    const auto plot = plotBounds();
    g.setColour(juce::Colour{0xff050b10});
    g.fillRoundedRectangle(plot, 5.0f);
    g.setColour(colours::grid.withAlpha(0.75f));
    g.drawRoundedRectangle(plot, 5.0f, 1.0f);

    for (const auto db : {-60, -40, -20, 0})
    {
        const auto y = juce::jmap(static_cast<float>(db), analyzerMinimumDb, analyzerMaximumDb,
                                  plot.getBottom(), plot.getY());
        g.setColour(colours::grid.withAlpha(db == 0 ? 0.65f : 0.34f));
        g.drawHorizontalLine(static_cast<int>(y), plot.getX(), plot.getRight());
        g.setColour(colours::textSecondary);
        g.setFont(juce::FontOptions(8.5f));
        g.drawText(juce::String(db), 3, static_cast<int>(y) - 7, 36, 14,
                   juce::Justification::centredRight);
    }

    const auto zeroY = gainToY(0.0f);
    g.setColour(colours::green.withAlpha(0.20f));
    g.drawHorizontalLine(static_cast<int>(zeroY), plot.getX(), plot.getRight());

    const auto analyzerEnabled = state.getRawParameterValue(params::analyzerEnabled)->load() > 0.5f;
    if (analyzerEnabled)
    {
        if (mode == 0)
            drawLedSpectrum(g, plot, inputAnalyzer.magnitudes(), inputPeakHold, false, false);
        else if (mode == 1)
            drawLedSpectrum(g, plot, outputAnalyzer.magnitudes(), outputPeakHold, false, false);
        else
        {
            drawLedSpectrum(g, plot, inputAnalyzer.magnitudes(), inputPeakHold, true, true);
            drawLedSpectrum(g, plot, outputAnalyzer.magnitudes(), outputPeakHold, false, true);
        }
    }
    else
    {
        std::array<float, FFTAnalyzer::bins> silence;
        silence.fill(analyzerMinimumDb);
        const std::array<float, displayBands> noPeaks{};
        drawLedSpectrum(g, plot, silence, noPeaks, true, false);
    }

    drawEqResponse(g, plot);

    for (auto band = 0; band < 6; ++band)
    {
        const auto position = nodePosition(band);
        const auto enabled = state.getRawParameterValue(
                                 params::eqBandEnabled[static_cast<size_t>(band)])->load() > 0.5f;
        g.setColour(colours::background.withAlpha(0.92f));
        g.fillEllipse(juce::Rectangle<float>(24.0f, 24.0f).withCentre(position));
        g.setColour(band == selected ? colours::amber : (enabled ? colours::cyan : colours::muted));
        g.drawEllipse(juce::Rectangle<float>(19.0f, 19.0f).withCentre(position), 2.0f);
        g.setColour((band == selected ? colours::amber : colours::cyan).withAlpha(enabled ? 0.92f : 0.42f));
        g.fillEllipse(juce::Rectangle<float>(15.0f, 15.0f).withCentre(position));
        g.setColour(colours::background);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawText(juce::String(band + 1),
                   juce::Rectangle<int>(15, 15).withCentre(position.toInt()),
                   juce::Justification::centred);
    }

    const int frequencyLabels[] {31, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000};
    for (const auto frequency : frequencyLabels)
    {
        const auto x = frequencyToX(static_cast<float>(frequency));
        const auto label = frequency >= 1000 ? juce::String(frequency / 1000) + "k"
                                             : juce::String(frequency);
        g.setColour(colours::textSecondary);
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText(label, static_cast<int>(x) - 16, static_cast<int>(plot.getBottom()) + 4,
                   32, 15, juce::Justification::centred);
    }
}

void SpectrumEQComponent::mouseDown(const juce::MouseEvent& event)
{
    auto closestDistance = 25.0f;
    selected = -1;
    for (auto band = 0; band < 6; ++band)
    {
        const auto distance = nodePosition(band).getDistanceFrom(event.position);
        if (distance < closestDistance)
        {
            closestDistance = distance;
            selected = band;
        }
    }
    if (selected >= 0)
    {
        state.getParameter(params::eqBandFrequency[static_cast<size_t>(selected)])->beginChangeGesture();
        state.getParameter(params::eqBandGain[static_cast<size_t>(selected)])->beginChangeGesture();
        repaint();
    }
}

void SpectrumEQComponent::setBandValue(const char* id, float value)
{
    if (auto* parameter = state.getParameter(id))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}

void SpectrumEQComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (selected < 0) return;
    const auto index = static_cast<size_t>(selected);
    setBandValue(params::eqBandFrequency[index], xToFrequency(event.position.x));
    setBandValue(params::eqBandGain[index], yToGain(event.position.y));
    repaint();
}

void SpectrumEQComponent::mouseUp(const juce::MouseEvent&)
{
    if (selected < 0) return;
    const auto index = static_cast<size_t>(selected);
    state.getParameter(params::eqBandFrequency[index])->endChangeGesture();
    state.getParameter(params::eqBandGain[index])->endChangeGesture();
}

void SpectrumEQComponent::mouseDoubleClick(const juce::MouseEvent& event)
{
    mouseDown(event);
    if (selected < 0) return;
    const auto index = static_cast<size_t>(selected);
    auto* frequency = state.getParameter(params::eqBandFrequency[index]);
    auto* gain = state.getParameter(params::eqBandGain[index]);
    frequency->setValueNotifyingHost(frequency->getDefaultValue());
    gain->setValueNotifyingHost(gain->getDefaultValue());
    frequency->endChangeGesture();
    gain->endChangeGesture();
    repaint();
}

void SpectrumEQComponent::mouseWheelMove(const juce::MouseEvent&,
                                         const juce::MouseWheelDetails& wheel)
{
    if (selected < 0) return;
    auto* q = state.getParameter(params::eqBandQ[static_cast<size_t>(selected)]);
    const auto current = q->convertFrom0to1(q->getValue());
    setBandValue(params::eqBandQ[static_cast<size_t>(selected)], current + wheel.deltaY * 0.5f);
    repaint();
}
}
