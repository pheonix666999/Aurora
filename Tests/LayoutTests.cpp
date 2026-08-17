#include "PluginEditor.h"
#include "Config/ProductConfig.h"

class LayoutTests final : public juce::UnitTest
{
public:
    LayoutTests() : UnitTest("Responsive editor layout", "UI") {}

    void runTest() override
    {
        beginTest("Detailed controls never overlap at supported sizes");
        aurora::AuroraBroadcastProcessor processor;
        processor.parameters.state.setProperty("advancedView", true, nullptr);
        aurora::AuroraBroadcastProcessorEditor editor(processor);
        const juce::Point<int> sizes[] {
            {aurora::config::minimumWidth, aurora::config::minimumHeight},
            {aurora::config::defaultWidth, aurora::config::defaultHeight},
            {aurora::config::maximumWidth, aurora::config::minimumHeight},
            {aurora::config::minimumWidth, aurora::config::maximumHeight},
            {aurora::config::maximumWidth, aurora::config::maximumHeight}
        };
        for (const auto size : sizes)
        {
            editor.setSize(size.x, size.y);
            expect(editor.isLayoutValidForTesting(),
                   "Invalid layout at " + juce::String(size.x) + " x " + juce::String(size.y));
        }
        beginTest("Maximize button expands and restores the editor");
        auto windowProcessor = std::make_unique<aurora::AuroraBroadcastProcessor>();
        auto windowEditor = std::make_unique<aurora::AuroraBroadcastProcessorEditor>(*windowProcessor);
        auto* windowSizeButton = dynamic_cast<juce::TextButton*>(
            windowEditor->findChildWithID("windowSizeButton"));
        expect(windowSizeButton != nullptr);
        if (windowSizeButton != nullptr)
        {
            const auto originalSize = juce::Point<int>{windowEditor->getWidth(), windowEditor->getHeight()};
            expectEquals(windowSizeButton->getButtonText(), juce::String{"Maximize"});
            windowSizeButton->onClick();
            expectEquals(windowSizeButton->getButtonText(), juce::String{"Restore Size"});
            expect(windowEditor->getWidth() >= originalSize.x || windowEditor->getHeight() >= originalSize.y);
            expect(windowEditor->isLayoutValidForTesting());
            windowSizeButton->onClick();
            expectEquals(windowSizeButton->getButtonText(), juce::String{"Maximize"});
            expectEquals(windowEditor->getWidth(), originalSize.x);
            expectEquals(windowEditor->getHeight(), originalSize.y);
            expect(windowEditor->isLayoutValidForTesting());
        }
        beginTest("Spectrum-only view remains valid at minimum size");
        aurora::AuroraBroadcastProcessor compactProcessor;
        compactProcessor.parameters.state.setProperty("advancedView", false, nullptr);
        aurora::AuroraBroadcastProcessorEditor compactEditor(compactProcessor);
        compactEditor.setSize(aurora::config::minimumWidth, aurora::config::minimumHeight);
        expect(compactEditor.isLayoutValidForTesting());

        beginTest("Live control-strip display renders at responsive sizes");
        aurora::ControlStripDisplay display(processor.parameters, processor.engine().meters());
        for (const auto size : {juce::Point<int>{300, 240}, juce::Point<int>{370, 380}})
        {
            display.setSize(size.x, size.y);
            const auto snapshot = display.createComponentSnapshot(display.getLocalBounds());
            expect(snapshot.isValid());
            expect(snapshot.getWidth() == size.x && snapshot.getHeight() == size.y);
            expect(snapshot.getPixelAt(size.x / 2, size.y / 2).getAlpha() > 0);
        }

        beginTest("Arduino-style LED spectrum renders responsively");
        auto ledSpectrum = std::make_unique<aurora::SpectrumEQComponent>(
            processor.parameters,
            processor.engine().inputAnalyzer(),
            processor.engine().outputAnalyzer(),
            [] { return 48000.0; });
        for (const auto size : {juce::Point<int>{360, 220}, juce::Point<int>{760, 360}})
        {
            ledSpectrum->setSize(size.x, size.y);
            const auto snapshot = ledSpectrum->createComponentSnapshot(ledSpectrum->getLocalBounds());
            expect(snapshot.isValid());
            expectEquals(snapshot.getWidth(), size.x);
            expectEquals(snapshot.getHeight(), size.y);
            expect(snapshot.getPixelAt(size.x / 2, size.y / 2).getAlpha() > 0);
        }
    }
};

static LayoutTests layoutTests;
