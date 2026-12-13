#pragma once
#include <cmath>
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

        // тонкие шкалы вокруг ручки выглядят ближе к аппаратному контроллеру
        for (int tick = 0; tick <= 10; ++tick)
        {
            const float p = (float) tick / 10.f;
            const float a = startAngle + p * (endAngle - startAngle);
            const float rr = d * 0.5f + (tick % 5 == 0 ? 8.f : 5.f);
            juce::Point<float> p0 (c.x + std::cos (a) * rr, c.y + std::sin (a) * rr);
            juce::Point<float> p1 (c.x + std::cos (a) * (rr - (tick % 5 == 0 ? 4.f : 2.f)),
                                   c.y + std::sin (a) * (rr - (tick % 5 == 0 ? 4.f : 2.f)));
            g.setColour (tick % 5 == 0 ? arcCol.withAlpha (0.7f) : arcCol.withAlpha (0.25f));
            g.drawLine (juce::Line<float> (p0, p1), tick % 5 == 0 ? 1.2f : 0.7f);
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
