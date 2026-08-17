#pragma once

#include "Analysis/FFTAnalyzer.h"

#include <array>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace aurora
{
class SpectrumEQComponent final : public juce::Component,
                                  public juce::SettableTooltipClient,
                                  private juce::Timer
{
public:
    SpectrumEQComponent(juce::AudioProcessorValueTreeState&, AnalyzerFIFO&, AnalyzerFIFO&,
                        std::function<double()>);

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    static constexpr int displayBands = 24;
    static constexpr int peakHoldFrames = 18;

    void timerCallback() override;
    juce::Rectangle<float> plotBounds() const;
    float frequencyToX(float) const;
    float xToFrequency(float) const;
    float gainToY(float) const;
    float yToGain(float) const;
    juce::Point<float> nodePosition(int) const;
    void setBandValue(const char*, float);
    float analyzerBandLevel(const std::array<float, FFTAnalyzer::bins>&, int) const;
    void updatePeakHold(const std::array<float, FFTAnalyzer::bins>&,
                        std::array<float, displayBands>&,
                        std::array<int, displayBands>&);
    void drawLedSpectrum(juce::Graphics&, juce::Rectangle<float>,
                         const std::array<float, FFTAnalyzer::bins>&,
                         const std::array<float, displayBands>&,
                         bool, bool);
    void drawEqResponse(juce::Graphics&, juce::Rectangle<float>);

    juce::AudioProcessorValueTreeState& state;
    FFTAnalyzer inputAnalyzer;
    FFTAnalyzer outputAnalyzer;
    std::function<double()> sampleRate;
    std::array<float, displayBands> inputPeakHold{};
    std::array<float, displayBands> outputPeakHold{};
    std::array<int, displayBands> inputPeakAge{};
    std::array<int, displayBands> outputPeakAge{};
    int selected{-1};
};
}
