#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace sad::ui
{
// Свои ручки: тело красится в rotarySliderFillColourId, дуга значения в rotarySliderOutlineColourId,
// указатель в thumbColourId.
class SadLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SadLookAndFeel()
    {
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff222225));
        setColour (juce::PopupMenu::textColourId, juce::Colours::white);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff8b5cf6));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (5.f);
        const float d = juce::jmin (area.getWidth(), area.getHeight());
        const auto c = area.getCentre();
        const auto knob = juce::Rectangle<float> (d, d).withCentre (c);

        const auto body   = slider.findColour (juce::Slider::rotarySliderFillColourId);
        const auto arcCol = slider.findColour (juce::Slider::rotarySliderOutlineColourId);
        const auto thumb  = slider.findColour (juce::Slider::thumbColourId);
        const float angle = startAngle + sliderPos * (endAngle - startAngle);

        // дуга значения
        {
            const float ar = d * 0.5f + 3.f;
            juce::Path track, value;
            track.addCentredArc (c.x, c.y, ar, ar, 0.f, startAngle, endAngle, true);
            value.addCentredArc (c.x, c.y, ar, ar, 0.f, startAngle, angle, true);
            const juce::PathStrokeType st (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.strokePath (track, st);
            g.setColour (arcCol.withAlpha (0.95f));
            g.strokePath (value, st);
        }

        // тень
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (knob.translated (0.f, d * 0.07f));

        // корпус
        g.setGradientFill (juce::ColourGradient (body.brighter (0.6f), knob.getX() + d * 0.3f, knob.getY() + d * 0.15f,
                                                 body.darker (0.7f), knob.getRight(), knob.getBottom(), true));
        g.fillEllipse (knob);
        g.setColour (body.darker (0.9f));
        g.drawEllipse (knob, 1.5f);

        // шляпка
        const auto cap = knob.reduced (d * 0.2f);
        g.setGradientFill (juce::ColourGradient (body.brighter (0.9f), cap.getX(), cap.getY(),
                                                 body.darker (0.2f), cap.getX(), cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.fillEllipse (cap.withTrimmedBottom (cap.getHeight() * 0.55f).reduced (cap.getWidth() * 0.15f, 0.f));

        // указатель
        juce::Path ind;
        ind.addRoundedRectangle (-d * 0.035f, -d * 0.44f, d * 0.07f, d * 0.26f, d * 0.03f);
        g.setColour (thumb);
        g.fillPath (ind, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }
};
} // namespace sad::ui
