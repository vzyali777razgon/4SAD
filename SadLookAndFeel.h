#pragma once
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include "RenderedAssets.h"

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
        const auto& renderedKnob = renderedKnobImage();
        const bool hasRenderedKnob = renderedKnob.isValid();

        // Fine engraved marks make each control read like a calibrated instrument.
        if (! hasRenderedKnob)
        {
            for (int tick = 0; tick <= 24; ++tick)
            {
                const float p = (float) tick / 24.f;
                const float a = startAngle + p * (endAngle - startAngle);
                const bool major = tick % 6 == 0;
                const float rr = d * 0.5f + (major ? 5.f : 3.5f);
                juce::Point<float> p0 (c.x + std::cos (a) * rr, c.y + std::sin (a) * rr);
                juce::Point<float> p1 (c.x + std::cos (a) * (rr - (major ? 3.f : 1.5f)),
                                       c.y + std::sin (a) * (rr - (major ? 3.f : 1.5f)));
                g.setColour (major ? arcCol.withAlpha (0.78f) : arcCol.withAlpha (0.27f));
                g.drawLine (juce::Line<float> (p0, p1), major ? 1.2f : 0.65f);
            }
        }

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

        if (hasRenderedKnob)
        {
            g.drawImageWithin (renderedKnob, (int) knob.getX(), (int) knob.getY(),
                               (int) knob.getWidth(), (int) knob.getHeight(),
                               juce::RectanglePlacement::centred);
            const juce::Point<float> indicator (c.x + std::cos (angle) * d * 0.30f,
                                                c.y + std::sin (angle) * d * 0.30f);
            g.setColour (juce::Colours::black.withAlpha (0.75f));
            g.drawLine (c.x, c.y, indicator.x, indicator.y, 3.2f);
            g.setColour (thumb);
            g.drawLine (c.x, c.y, indicator.x, indicator.y, 1.6f);
        }
        else
        {
        // Raised metal bezel and its contact shadow.
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (knob.translated (0.f, d * 0.07f));

        g.setGradientFill (juce::ColourGradient (body.brighter (0.8f), knob.getX(), knob.getY(),
                                                 body.darker (1.1f), knob.getRight(), knob.getBottom(), true));
        g.fillEllipse (knob);
        g.setColour (juce::Colours::white.withAlpha (0.38f));
        g.drawEllipse (knob.reduced (0.7f), 0.8f);

        // Fine knurling catches light around the grip.
        for (int tooth = 0; tooth < 40; ++tooth)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) tooth / 40.f;
            const float outer = d * 0.47f, inner = d * (tooth % 5 == 0 ? 0.405f : 0.425f);
            const juce::Point<float> p0 (c.x + std::cos (a) * outer, c.y + std::sin (a) * outer);
            const juce::Point<float> p1 (c.x + std::cos (a) * inner, c.y + std::sin (a) * inner);
            g.setColour ((tooth % 2 == 0 ? juce::Colours::white : juce::Colours::black)
                             .withAlpha (tooth % 5 == 0 ? 0.48f : 0.22f));
            g.drawLine (juce::Line<float> (p0, p1), tooth % 5 == 0 ? 1.f : 0.65f);
        }

        const auto face = knob.reduced (d * 0.12f);
        g.setGradientFill (juce::ColourGradient (body.brighter (0.72f), face.getX(), face.getY(),
                                                 body.darker (0.82f), face.getRight(), face.getBottom(), true));
        g.fillEllipse (face);
        g.setColour (body.darker (0.95f));
        g.drawEllipse (face, 1.f);

        const auto cap = face.reduced (d * 0.12f);
        g.setGradientFill (juce::ColourGradient (body.brighter (0.95f), cap.getX(), cap.getY(),
                                                 body.darker (0.28f), cap.getX(), cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.34f));
        g.fillEllipse (cap.withTrimmedBottom (cap.getHeight() * 0.58f)
                            .reduced (cap.getWidth() * 0.12f, 0.f));
        g.setColour (body.brighter (1.2f).withAlpha (0.7f));
        g.drawEllipse (cap.reduced (0.8f), 0.8f);

        // указатель
        juce::Path ind;
        ind.addRoundedRectangle (-d * 0.035f, -d * 0.44f, d * 0.07f, d * 0.26f, d * 0.03f);
        g.setColour (thumb);
        g.fillPath (ind, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
        }
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                       int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float> (0.f, 0.f, (float) width, (float) height).reduced (0.5f);
        const auto fill = box.findColour (juce::ComboBox::backgroundColourId);
        g.setColour (fill.brighter (isButtonDown ? 0.12f : 0.04f));
        g.fillRoundedRectangle (r, 6.f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r, 6.f, 1.f);

        const float cx = r.getRight() - 11.f, cy = r.getCentreY();
        juce::Path chevron;
        chevron.startNewSubPath (cx - 3.5f, cy - 1.5f);
        chevron.lineTo (cx, cy + 2.f);
        chevron.lineTo (cx + 3.5f, cy - 1.5f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId).withAlpha (0.85f));
        g.strokePath (chevron, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
    }

    void drawLabel (juce::Graphics& g, juce::Label& label) override
    {
        g.setColour (label.findColour (juce::Label::textColourId));
        g.setFont (juce::Font (juce::FontOptions (label.getFont().getHeight())
                              .withName ("Bahnschrift").withStyle ("SemiBold")));
        g.drawFittedText (label.getText(), label.getLocalBounds().reduced (2),
                          label.getJustificationType(), 1,
                          label.getMinimumHorizontalScale());
    }
};
} // namespace sad::ui
