#include "PluginEditor.h"

namespace
{
constexpr auto rotaryStart = juce::degreesToRadians (220.0f);
constexpr auto rotaryEnd = juce::degreesToRadians (500.0f);
}

PopupSliderBase::PopupSliderBase (ValueFormatter formatterToUse)
    : valueFormatter (std::move (formatterToUse))
{
}

void PopupSliderBase::drawPopup (juce::Graphics& g, juce::Rectangle<float> localBounds) const
{
    const auto text = valueFormatter != nullptr ? valueFormatter() : juce::String();
    auto bubble = juce::Rectangle<float> (0.0f, 0.0f, 132.0f, 30.0f);
    bubble.setCentre (lastMousePosition.x, juce::jmax (22.0f, lastMousePosition.y - 34.0f));
    bubble = bubble.constrainedWithin (localBounds.reduced (6.0f));

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (bubble.translated (0.0f, 2.0f), 8.0f);

    g.setColour (juce::Colour::fromRGB (242, 201, 135));
    g.fillRoundedRectangle (bubble, 8.0f);

    g.setColour (juce::Colour::fromRGB (28, 25, 22));
    g.setFont (juce::FontOptions { "Verdana", 13.5f, juce::Font::bold });
    g.drawFittedText (text, bubble.toNearestInt(), juce::Justification::centred, 1);
}

void PopupSliderBase::updateMousePosition (const juce::MouseEvent& event)
{
    lastMousePosition = event.position;
}

PedalKnob::PedalKnob (juce::String labelText, ValueFormatter formatterToUse)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox),
      PopupSliderBase (std::move (formatterToUse)),
      label (std::move (labelText))
{
    setRepaintsOnMouseActivity (true);
    setMouseDragSensitivity (180);
}

void PedalKnob::paint (juce::Graphics& g)
{
    juce::Slider::paint (g);

    auto bounds = getLocalBounds().toFloat();
    auto labelArea = bounds.removeFromBottom (28.0f);

    g.setColour (juce::Colour::fromRGB (232, 220, 202));
    g.setFont (juce::FontOptions { "Verdana", 15.0f, juce::Font::bold });
    g.drawFittedText (label.toUpperCase(), labelArea.toNearestInt(), juce::Justification::centred, 1);

    if (popupVisible)
        drawPopup (g, getLocalBounds().toFloat());
}

void PedalKnob::mouseEnter (const juce::MouseEvent& event) { popupVisible = true; updateMousePosition (event); juce::Slider::mouseEnter (event); repaint(); }
void PedalKnob::mouseExit (const juce::MouseEvent& event)  { popupVisible = false; juce::Slider::mouseExit (event); repaint(); }
void PedalKnob::mouseMove (const juce::MouseEvent& event)  { updateMousePosition (event); juce::Slider::mouseMove (event); repaint(); }
void PedalKnob::mouseDown (const juce::MouseEvent& event)  { popupVisible = true; updateMousePosition (event); juce::Slider::mouseDown (event); repaint(); }
void PedalKnob::mouseDrag (const juce::MouseEvent& event)  { popupVisible = true; updateMousePosition (event); juce::Slider::mouseDrag (event); repaint(); }
void PedalKnob::mouseUp (const juce::MouseEvent& event)    { updateMousePosition (event); juce::Slider::mouseUp (event); repaint(); }

ExpressionPedal::ExpressionPedal (juce::String labelText, ValueFormatter formatterToUse, ValueFormatter sweepFormatterToUse)
    : juce::Slider (juce::Slider::LinearVertical, juce::Slider::NoTextBox),
      PopupSliderBase (std::move (formatterToUse)),
      label (std::move (labelText)),
      sweepFormatter (std::move (sweepFormatterToUse))
{
    setSliderSnapsToMousePosition (false);
    setMouseDragSensitivity (300);
    setVelocityBasedMode (false);
}

void ExpressionPedal::paint (juce::Graphics& g)
{
    juce::Slider::paint (g);

    auto bounds = getLocalBounds();
    auto top = bounds.removeFromTop (34);
    auto bottom = bounds.removeFromBottom (42);

    g.setColour (juce::Colour::fromRGB (241, 233, 221));
    g.setFont (juce::FontOptions { "Verdana", 18.0f, juce::Font::bold });
    g.drawFittedText (label.toUpperCase(), top, juce::Justification::centred, 1);

    g.setColour (juce::Colour::fromRGB (210, 171, 129));
    g.setFont (juce::FontOptions { "Verdana", 14.0f, juce::Font::bold });
    g.drawFittedText (valueFormatter != nullptr ? valueFormatter() : juce::String(), bottom.removeFromTop (18), juce::Justification::centred, 1);

    g.setColour (juce::Colour::fromRGB (195, 145, 104));
    g.setFont (juce::FontOptions { "Verdana", 12.0f, juce::Font::plain });
    g.drawFittedText (sweepFormatter != nullptr ? sweepFormatter() : juce::String(), bottom, juce::Justification::centred, 1);

    if (popupVisible)
        drawPopup (g, getLocalBounds().toFloat());
}

void ExpressionPedal::mouseEnter (const juce::MouseEvent& event) { popupVisible = true; updateMousePosition (event); juce::Slider::mouseEnter (event); repaint(); }
void ExpressionPedal::mouseExit (const juce::MouseEvent& event)  { popupVisible = false; juce::Slider::mouseExit (event); repaint(); }
void ExpressionPedal::mouseMove (const juce::MouseEvent& event)  { updateMousePosition (event); juce::Slider::mouseMove (event); repaint(); }
void ExpressionPedal::mouseDown (const juce::MouseEvent& event)  { popupVisible = true; updateMousePosition (event); juce::Slider::mouseDown (event); repaint(); }
void ExpressionPedal::mouseDrag (const juce::MouseEvent& event)  { popupVisible = true; updateMousePosition (event); juce::Slider::mouseDrag (event); repaint(); }
void ExpressionPedal::mouseUp (const juce::MouseEvent& event)    { updateMousePosition (event); juce::Slider::mouseUp (event); repaint(); }

RuffHausPedalAudioProcessorEditor::RuffHausPedalAudioProcessorEditor (RuffHausPedalAudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      audioProcessor (processor),
      expressionPedal ("Expression",
                       [this] { return audioProcessor.describeExpression(); },
                       [this] { return audioProcessor.describeExpressionSweep(); }),
      mixKnob ("Mix", [this] { return audioProcessor.describeMix(); }),
      levelKnob ("Level", [this] { return audioProcessor.describeLevel(); }),
      smoothKnob ("Smooth", [this] { return audioProcessor.describeSmooth(); })
{
    setSize (820, 470);
    setResizable (false, false);
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (expressionPedal);
    configureKnob (mixKnob);
    configureKnob (levelKnob);
    configureKnob (smoothKnob);

    addAndMakeVisible (modeBox);
    modeBox.addItemList (RuffHausPedalAudioProcessor::getModeNames(), 1);
    modeBox.setJustificationType (juce::Justification::centredLeft);
    modeBox.setColour (juce::ComboBox::textColourId, juce::Colour::fromRGB (248, 236, 216));

    expressionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "expression", expressionPedal);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "mix", mixKnob);
    levelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "level", levelKnob);
    smoothAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "smooth", smoothKnob);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (audioProcessor.apvts, "mode", modeBox);
}

RuffHausPedalAudioProcessorEditor::~RuffHausPedalAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void RuffHausPedalAudioProcessorEditor::configureKnob (PedalKnob& knob)
{
    knob.setRotaryParameters (rotaryStart, rotaryEnd, true);
    addAndMakeVisible (knob);
}

void RuffHausPedalAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour::fromRGB (12, 12, 15));

    auto bounds = getLocalBounds().reduced (18);
    drawPedalShell (g, bounds);
    drawTitle (g, bounds);
    drawModeSection (g);
    drawHeroReadout (g);
}

void RuffHausPedalAudioProcessorEditor::drawPedalShell (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto shell = bounds.toFloat();

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (shell.translated (0.0f, 10.0f), 32.0f);

    juce::ColourGradient body (juce::Colour::fromRGB (44, 41, 41), shell.getCentreX(), shell.getY(),
                               juce::Colour::fromRGB (17, 18, 22), shell.getCentreX(), shell.getBottom(), false);
    body.addColour (0.55, juce::Colour::fromRGB (26, 19, 17));
    g.setGradientFill (body);
    g.fillRoundedRectangle (shell, 32.0f);

    g.setColour (juce::Colour::fromRGB (138, 65, 40));
    g.drawRoundedRectangle (shell.reduced (1.5f), 32.0f, 2.0f);

    g.setColour (juce::Colour::fromRGB (255, 230, 180).withAlpha (0.07f));
    g.fillRoundedRectangle (shell.removeFromTop (74.0f), 32.0f);

    for (const auto point : { juce::Point<float> { 42.0f, 42.0f }, juce::Point<float> { static_cast<float> (getWidth() - 42), 42.0f },
                              juce::Point<float> { 42.0f, static_cast<float> (getHeight() - 42) }, juce::Point<float> { static_cast<float> (getWidth() - 42), static_cast<float> (getHeight() - 42) } })
    {
        g.setColour (juce::Colour::fromRGB (26, 26, 28));
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (point));
        g.setColour (juce::Colour::fromRGB (143, 86, 56));
        g.drawEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (point), 1.0f);
    }
}

void RuffHausPedalAudioProcessorEditor::drawTitle (juce::Graphics& g, juce::Rectangle<int> bounds)
{
    auto titleArea = bounds.removeFromTop (76).removeFromLeft (350);

    g.setColour (juce::Colour::fromRGB (255, 205, 120));
    g.setFont (juce::FontOptions { "Georgia", 34.0f, juce::Font::bold });
    g.drawFittedText ("RuffHaus", titleArea.removeFromTop (40), juce::Justification::bottomLeft, 1);

    g.setColour (juce::Colour::fromRGB (241, 233, 221));
    g.setFont (juce::FontOptions { "Verdana", 16.0f, juce::Font::bold });
    g.drawFittedText ("PEDAL", titleArea.removeFromTop (22), juce::Justification::bottomLeft, 1);

    g.setColour (juce::Colour::fromRGB (198, 156, 120).withAlpha (0.8f));
    g.setFont (juce::FontOptions { "Verdana", 12.0f, juce::Font::plain });
    g.drawFittedText ("Preset pitch modes with a live expression sweep", titleArea, juce::Justification::topLeft, 1);
}

void RuffHausPedalAudioProcessorEditor::drawModeSection (juce::Graphics& g)
{
    auto section = juce::Rectangle<int> (564, 78, 210, 96);

    g.setColour (juce::Colour::fromRGB (16, 18, 20).withAlpha (0.62f));
    g.fillRoundedRectangle (section.toFloat(), 16.0f);

    g.setColour (juce::Colour::fromRGB (151, 71, 44).withAlpha (0.75f));
    g.drawRoundedRectangle (section.toFloat(), 16.0f, 1.2f);

    g.setColour (juce::Colour::fromRGB (240, 227, 208));
    g.setFont (juce::FontOptions { "Verdana", 13.0f, juce::Font::bold });
    g.drawText ("MODE", section.removeFromTop (24), juce::Justification::centredTop);

    g.setColour (juce::Colour::fromRGB (210, 171, 129));
    g.setFont (juce::FontOptions { "Verdana", 11.5f, juce::Font::plain });
    g.drawText (RuffHausPedalAudioProcessor::formatModeName (modeBox.getSelectedItemIndex()),
                section.removeFromBottom (22),
                juce::Justification::centredBottom,
                true);
}

void RuffHausPedalAudioProcessorEditor::drawHeroReadout (juce::Graphics& g)
{
    auto badge = juce::Rectangle<float> (198.0f, 68.0f).withCentre ({ 402.0f, 106.0f });
    g.setColour (juce::Colour::fromRGB (16, 18, 20).withAlpha (0.78f));
    g.fillRoundedRectangle (badge, 18.0f);

    g.setColour (juce::Colour::fromRGB (149, 68, 44));
    g.drawRoundedRectangle (badge, 18.0f, 1.2f);

    g.setColour (juce::Colour::fromRGB (249, 210, 131));
    g.setFont (juce::FontOptions { "Verdana", 15.0f, juce::Font::bold });
    g.drawFittedText (audioProcessor.describeExpressionSweep(), badge.removeFromTop (34.0f).toNearestInt(), juce::Justification::centred, 1);

    g.setColour (juce::Colour::fromRGB (220, 187, 150));
    g.setFont (juce::FontOptions { "Verdana", 11.5f, juce::Font::plain });
    g.drawFittedText (audioProcessor.describeExpression(), badge.toNearestInt(), juce::Justification::centred, 1);
}

void RuffHausPedalAudioProcessorEditor::resized()
{
    expressionPedal.setBounds (276, 136, 252, 264);
    mixKnob.setBounds (76, 224, 156, 152);
    levelKnob.setBounds (590, 224, 156, 152);
    smoothKnob.setBounds (78, 94, 150, 150);
    modeBox.setBounds (584, 114, 170, 34);
}
