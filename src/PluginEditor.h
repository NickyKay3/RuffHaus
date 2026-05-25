#pragma once

#include "PedalLookAndFeel.h"
#include "PluginProcessor.h"

class PopupSliderBase
{
public:
    using ValueFormatter = std::function<juce::String()>;

    explicit PopupSliderBase (ValueFormatter formatterToUse);

protected:
    void drawPopup (juce::Graphics& g, juce::Rectangle<float> localBounds) const;
    void updateMousePosition (const juce::MouseEvent& event);

    ValueFormatter valueFormatter;
    juce::Point<float> lastMousePosition;
    bool popupVisible = false;
};

class PedalKnob final : public juce::Slider, private PopupSliderBase
{
public:
    PedalKnob (juce::String labelText, ValueFormatter formatterToUse);

    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void mouseMove (const juce::MouseEvent& event) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

private:
    juce::String label;
};

class ExpressionPedal final : public juce::Slider, private PopupSliderBase
{
public:
    ExpressionPedal (juce::String labelText, ValueFormatter formatterToUse, ValueFormatter sweepFormatterToUse);

    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;
    void mouseMove (const juce::MouseEvent& event) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

private:
    juce::String label;
    ValueFormatter sweepFormatter;
};

class RuffHausPedalAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit RuffHausPedalAudioProcessorEditor (RuffHausPedalAudioProcessor&);
    ~RuffHausPedalAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    RuffHausPedalAudioProcessor& audioProcessor;
    PedalLookAndFeel lookAndFeel;

    ExpressionPedal expressionPedal;
    PedalKnob mixKnob;
    PedalKnob levelKnob;
    PedalKnob smoothKnob;
    juce::ComboBox modeBox;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> expressionAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> smoothAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;

    void configureKnob (PedalKnob& knob);
    void drawTitle (juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawModeSection (juce::Graphics& g);
    void drawPedalShell (juce::Graphics& g, juce::Rectangle<int> bounds);
    void drawHeroReadout (juce::Graphics& g);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RuffHausPedalAudioProcessorEditor)
};
