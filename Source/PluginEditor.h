#pragma once

#include <JuceHeader.h>
#include <ehl/juce_design/EhlDesign.h>

class BinaryGlitchAudioProcessor;

class BinaryGlitchAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                              private juce::Timer
{
public:
    explicit BinaryGlitchAudioProcessorEditor (BinaryGlitchAudioProcessor&);
    ~BinaryGlitchAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int defaultWidth = ehl::juce_design::Metrics::defaultWidth;
    static constexpr int defaultHeight = ehl::juce_design::Metrics::defaultHeight;
    static constexpr int minimumWidth = ehl::juce_design::Metrics::minimumWidth;
    static constexpr int minimumHeight = ehl::juce_design::Metrics::minimumHeight;

private:
    void chooseBinaryFile();
    void setFileMode (bool enabled);
    void timerCallback() override;

    BinaryGlitchAudioProcessor& owner;
    ehl::juce_design::LookAndFeel lookAndFeel;
    juce::TextButton loadFileButton { "Load file…" };
    juce::TextButton clearFileButton { "Clear file" };
    juce::Label fileStatus;
    juce::Viewport controlsViewport;
    juce::GenericAudioProcessorEditor generic;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BinaryGlitchAudioProcessorEditor)
};
