#include "PluginEditor.h"
#include "PluginProcessor.h"

namespace
{
juce::Rectangle<int> genericEditorBounds (juce::Rectangle<int> bounds) noexcept
{
    return bounds.withTrimmedTop (ehl::juce_design::Metrics::headerHeight + 8)
                 .reduced (ehl::juce_design::Metrics::margin, 8);
}
} // namespace

BinaryGlitchAudioProcessorEditor::BinaryGlitchAudioProcessorEditor (BinaryGlitchAudioProcessor& p)
    : juce::AudioProcessorEditor (&p)
    , owner (p)
    , generic (p)
{
    setLookAndFeel (&lookAndFeel);
    generic.setLookAndFeel (&lookAndFeel);
    generic.setComponentID ("binaryglitch-generic-controls");
    controlsViewport.setComponentID ("binaryglitch-control-viewport");
    controlsViewport.setViewedComponent (&generic, false);
    controlsViewport.setScrollBarsShown (true, false);
    addAndMakeVisible (controlsViewport);

    loadFileButton.setComponentID ("binaryglitch-load-file");
    loadFileButton.onClick = [this] { chooseBinaryFile(); };
    addAndMakeVisible (loadFileButton);
    clearFileButton.setComponentID ("binaryglitch-clear-file");
    clearFileButton.onClick = [this]
    {
        owner.clearLoadedFile();
        setFileMode (false);
        timerCallback();
    };
    addAndMakeVisible (clearFileButton);
    fileStatus.setComponentID ("binaryglitch-file-status");
    fileStatus.setJustificationType (juce::Justification::centredLeft);
    fileStatus.setColour (juce::Label::textColourId, ehl::juce_design::Palette::paper());
    addAndMakeVisible (fileStatus);

    setResizeLimits (minimumWidth, minimumHeight,
                     ehl::juce_design::Metrics::maximumWidth,
                     ehl::juce_design::Metrics::maximumHeight);
    setResizable (true, true);
    setName ("BinaryGlitch editor");
    setComponentID ("binaryglitch-editor");
    setTitle ("BinaryGlitch");
    setDescription ("BinaryGlitch monochrome 8-bit branded editor");
    setWantsKeyboardFocus (true);
    setSize (defaultWidth, defaultHeight);
    timerCallback();
    startTimerHz (5);
}

BinaryGlitchAudioProcessorEditor::~BinaryGlitchAudioProcessorEditor()
{
    stopTimer();
    chooser.reset();
    generic.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void BinaryGlitchAudioProcessorEditor::paint (juce::Graphics& g)
{
    ehl::juce_design::paintEditorChrome (g, getLocalBounds(), "Binary source", {});
}

void BinaryGlitchAudioProcessorEditor::resized()
{
    auto controls = genericEditorBounds (getLocalBounds());
    auto fileRow = controls.removeFromTop (28);
    loadFileButton.setBounds (fileRow.removeFromLeft (96));
    fileRow.removeFromLeft (8);
    clearFileButton.setBounds (fileRow.removeFromLeft (88));
    fileRow.removeFromLeft (8);
    fileStatus.setBounds (fileRow);
    controls.removeFromTop (8);
    controlsViewport.setBounds (controls);
    generic.setBounds (0, 0, controls.getWidth(), juce::jmax (controls.getHeight(), generic.getHeight()));
}

void BinaryGlitchAudioProcessorEditor::chooseBinaryFile()
{
    loadFileButton.setEnabled (false);
    chooser = std::make_unique<juce::FileChooser> ("Load binary file", owner.getLastLoadedFile(), "*");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer<BinaryGlitchAudioProcessorEditor> (this)]
                          (const juce::FileChooser& completedChooser)
    {
        if (safe == nullptr)
            return;

        safe->loadFileButton.setEnabled (true);
        const auto file = completedChooser.getResult();
        if (file == juce::File{})
            return;

        juce::String error;
        if (safe->owner.loadBinaryFile (file, &error))
        {
            safe->setFileMode (true);
            safe->timerCallback();
        }
        else
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                    "Could not load file", error, "OK", safe.getComponent());
        }
    });
}

void BinaryGlitchAudioProcessorEditor::setFileMode (bool enabled)
{
    if (auto* source = owner.getAPVTS().getParameter ("sourceMode"))
    {
        source->beginChangeGesture();
        source->setValueNotifyingHost (enabled ? 1.0f : 0.0f);
        source->endChangeGesture();
    }
}

void BinaryGlitchAudioProcessorEditor::timerCallback()
{
    const auto state = owner.getSourceFileState();
    const auto hasPath = state.file != juce::File{};
    auto text = juce::String { "No file loaded" };
    if (hasPath)
        text = state.loaded ? state.file.getFileName() : "Reload " + state.file.getFileName();

    clearFileButton.setEnabled (hasPath);
    fileStatus.setText (text, juce::dontSendNotification);
    fileStatus.setTooltip (state.file.getFullPathName());
}
