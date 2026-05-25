#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class PedalLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    PedalLookAndFeel()
    {
        setColour (juce::ComboBox::backgroundColourId, juce::Colour::fromRGB (24, 26, 30));
        setColour (juce::ComboBox::outlineColourId, juce::Colour::fromRGB (90, 48, 34));
        setColour (juce::ComboBox::arrowColourId, juce::Colour::fromRGB (244, 195, 122));
        setColour (juce::ComboBox::textColourId, juce::Colour::fromRGB (248, 236, 216));
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour::fromRGB (24, 26, 30));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour::fromRGB (127, 48, 27));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    }

    void drawRotarySlider (juce::Graphics& g,
                           int x,
                           int y,
                           int width,
                           int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y), static_cast<float> (width), static_cast<float> (height));
        bounds.removeFromBottom (28.0f);

        const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 6.0f;
        const auto centre = bounds.getCentre();
        const auto angle = juce::jmap (sliderPosProportional, 0.0f, 1.0f, rotaryStartAngle, rotaryEndAngle);

        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillEllipse (bounds.reduced (6.0f).translated (0.0f, 6.0f));

        juce::ColourGradient bodyGradient (juce::Colour::fromRGB (70, 74, 82), centre.x, bounds.getY(),
                                           juce::Colour::fromRGB (26, 28, 33), centre.x, bounds.getBottom(), false);
        g.setGradientFill (bodyGradient);
        g.fillEllipse (bounds.reduced (6.0f));

        g.setColour (juce::Colour::fromRGB (160, 96, 62).withAlpha (0.65f));
        g.drawEllipse (bounds.reduced (7.0f), 1.6f);

        g.setColour (juce::Colour::fromRGB (235, 208, 168).withAlpha (0.18f));
        g.drawEllipse (bounds.reduced (12.0f), 1.0f);

        for (int i = 0; i < 11; ++i)
        {
            const auto tickAngle = juce::jmap (static_cast<float> (i), 0.0f, 10.0f, rotaryStartAngle, rotaryEndAngle);
            const auto inner = centre.getPointOnCircumference (radius - 7.0f, tickAngle);
            const auto outer = centre.getPointOnCircumference (radius + 0.5f, tickAngle);

            g.setColour (juce::Colour::fromRGB (220, 194, 148).withAlpha (i == 5 ? 0.45f : 0.22f));
            g.drawLine ({ inner, outer }, i == 5 ? 2.0f : 1.0f);
        }

        juce::Path pointer;
        pointer.addRoundedRectangle (-3.0f, -radius + 16.0f, 6.0f, radius * 0.52f, 2.0f);

        g.setColour (juce::Colour::fromRGB (247, 200, 110));
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));

        g.setColour (juce::Colour::fromRGB (14, 15, 18));
        g.fillEllipse (juce::Rectangle<float> (20.0f, 20.0f).withCentre (centre));

        g.setColour (juce::Colour::fromRGB (212, 163, 102));
        g.drawEllipse (juce::Rectangle<float> (20.0f, 20.0f).withCentre (centre), 1.0f);
    }

    void drawComboBox (juce::Graphics& g,
                       int width,
                       int height,
                       bool,
                       int,
                       int,
                       int,
                       int,
                       juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (1.0f);

        juce::ColourGradient fill (juce::Colour::fromRGB (46, 48, 53), bounds.getCentreX(), bounds.getY(),
                                   juce::Colour::fromRGB (18, 20, 24), bounds.getCentreX(), bounds.getBottom(), false);
        g.setGradientFill (fill);
        g.fillRoundedRectangle (bounds, 10.0f);

        g.setColour (juce::Colour::fromRGB (141, 69, 42));
        g.drawRoundedRectangle (bounds, 10.0f, 1.4f);

        juce::Path arrow;
        const auto arrowX = bounds.getRight() - 24.0f;
        const auto arrowY = bounds.getCentreY();
        arrow.startNewSubPath (arrowX - 5.0f, arrowY - 3.0f);
        arrow.lineTo (arrowX, arrowY + 4.0f);
        arrow.lineTo (arrowX + 5.0f, arrowY - 3.0f);

        g.setColour (findColour (juce::ComboBox::arrowColourId));
        g.strokePath (arrow, juce::PathStrokeType (1.6f));

        if (box.hasKeyboardFocus (false))
        {
            g.setColour (juce::Colour::fromRGB (244, 195, 122).withAlpha (0.45f));
            g.drawRoundedRectangle (bounds.reduced (2.0f), 8.0f, 1.5f);
        }
    }

    void drawLinearSlider (juce::Graphics& g,
                           int x,
                           int y,
                           int width,
                           int height,
                           float sliderPos,
                           float minSliderPos,
                           float maxSliderPos,
                           const juce::Slider::SliderStyle style,
                           juce::Slider&) override
    {
        if (style != juce::Slider::LinearVertical)
            return;

        auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y), static_cast<float> (width), static_cast<float> (height));
        auto pedalArea = bounds.reduced (10.0f, 12.0f);
        const auto treadleWidth = pedalArea.getWidth() * 0.76f;
        const auto treadleHeight = pedalArea.getHeight() * 0.74f;
        const auto travel = pedalArea.getHeight() - treadleHeight;
        const auto normalized = juce::jmap (sliderPos, maxSliderPos, minSliderPos, 0.0f, 1.0f);
        const auto treadleY = pedalArea.getY() + normalized * travel;

        g.setColour (juce::Colours::black.withAlpha (0.32f));
        g.fillRoundedRectangle (pedalArea.translated (0.0f, 6.0f), 18.0f);

        juce::ColourGradient railFill (juce::Colour::fromRGB (32, 32, 36), pedalArea.getCentreX(), pedalArea.getY(),
                                       juce::Colour::fromRGB (14, 15, 18), pedalArea.getCentreX(), pedalArea.getBottom(), false);
        g.setGradientFill (railFill);
        g.fillRoundedRectangle (pedalArea, 18.0f);

        g.setColour (juce::Colour::fromRGB (143, 69, 42));
        g.drawRoundedRectangle (pedalArea, 18.0f, 1.5f);

        auto treadle = juce::Rectangle<float> (treadleWidth, treadleHeight).withCentre ({ pedalArea.getCentreX(), treadleY + treadleHeight * 0.5f });

        juce::ColourGradient treadleFill (juce::Colour::fromRGB (88, 90, 97), treadle.getCentreX(), treadle.getY(),
                                          juce::Colour::fromRGB (28, 30, 34), treadle.getCentreX(), treadle.getBottom(), false);
        g.setGradientFill (treadleFill);
        g.fillRoundedRectangle (treadle, 14.0f);

        auto highlight = treadle.withTrimmedBottom (treadle.getHeight() - 14.0f);
        g.setColour (juce::Colour::fromRGB (245, 194, 118).withAlpha (0.24f));
        g.fillRoundedRectangle (highlight, 10.0f);

        g.setColour (juce::Colour::fromRGB (210, 164, 101));
        g.drawRoundedRectangle (treadle, 14.0f, 1.4f);

        g.setColour (juce::Colour::fromRGB (23, 24, 28));
        for (int i = 0; i < 7; ++i)
        {
            const auto grooveY = treadle.getY() + 16.0f + i * 18.0f;
            g.drawLine (treadle.getX() + 10.0f, grooveY, treadle.getRight() - 10.0f, grooveY, 1.0f);
        }
    }
};
