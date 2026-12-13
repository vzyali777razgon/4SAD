#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace sad::ui
{
// Одна кнопка на все иконки: светодиод модуля, питание, undo/redo, стрелки, плюс, корзина.
class RoundIconButton : public juce::Button
{
public:
    enum class Icon { Led, Power, Undo, Redo, Prev, Next, Plus, Trash };

    explicit RoundIconButton (Icon i) : juce::Button (juce::String()), icon (i) {}

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.5f);
        const bool on = getToggleState();
        const float alpha = isEnabled() ? 1.f : 0.35f;

        if (icon == Icon::Led)
        {
            const float d = juce::jmin (r.getWidth(), r.getHeight());
            const auto led = juce::Rectangle<float> (d, d).withCentre (r.getCentre());
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillEllipse (led.expanded (2.f));
            if (on)
            {
                g.setColour (juce::Colour (0xff39e66b).withAlpha (0.30f));
                g.fillEllipse (led.expanded (5.f));
            }
            g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xff9dffb8) : juce::Colour (0xff4a4a4a),
                                                     led.getX() + d * 0.3f, led.getY() + d * 0.25f,
                                                     on ? juce::Colour (0xff1fa84a) : juce::Colour (0xff222222),
                                                     led.getRight(), led.getBottom(), true));
            g.fillEllipse (led);
            return;
        }

        juce::Colour bg (down ? 0xff3a3a40 : (over ? 0xff34343a : 0xff2a2a2e));
        if (icon == Icon::Power && on)
            bg = juce::Colour (0xff8b5cf6);

        g.setColour (bg.withMultipliedAlpha (alpha));
        if (icon == Icon::Power) g.fillEllipse (r);
        else                     g.fillRoundedRectangle (r, 12.f);

        const auto c = r.getCentre();
        const float s = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
        juce::Path p;

        switch (icon)
        {
            case Icon::Led: break;
            case Icon::Power:
                p.addCentredArc (c.x, c.y + 1.f, s * 0.42f, s * 0.42f, 0.f, 0.65f,
                                 juce::MathConstants<float>::twoPi - 0.65f, true);
                p.startNewSubPath (c.x, c.y - s * 0.5f);
                p.lineTo (c.x, c.y - s * 0.05f);
                break;
            case Icon::Plus:
                p.startNewSubPath (c.x - s * 0.4f, c.y); p.lineTo (c.x + s * 0.4f, c.y);
                p.startNewSubPath (c.x, c.y - s * 0.4f); p.lineTo (c.x, c.y + s * 0.4f);
                break;
            case Icon::Prev:
                p.startNewSubPath (c.x + s * 0.15f, c.y - s * 0.35f);
                p.lineTo (c.x - s * 0.2f, c.y);
                p.lineTo (c.x + s * 0.15f, c.y + s * 0.35f);
                break;
            case Icon::Next:
                p.startNewSubPath (c.x - s * 0.15f, c.y - s * 0.35f);
                p.lineTo (c.x + s * 0.2f, c.y);
                p.lineTo (c.x - s * 0.15f, c.y + s * 0.35f);
                break;
            case Icon::Undo:
                p.startNewSubPath (c.x + s * 0.4f, c.y); p.lineTo (c.x - s * 0.4f, c.y);
                p.startNewSubPath (c.x - s * 0.1f, c.y - s * 0.3f); p.lineTo (c.x - s * 0.4f, c.y); p.lineTo (c.x - s * 0.1f, c.y + s * 0.3f);
                break;
            case Icon::Redo:
                p.startNewSubPath (c.x - s * 0.4f, c.y); p.lineTo (c.x + s * 0.4f, c.y);
                p.startNewSubPath (c.x + s * 0.1f, c.y - s * 0.3f); p.lineTo (c.x + s * 0.4f, c.y); p.lineTo (c.x + s * 0.1f, c.y + s * 0.3f);
                break;
            case Icon::Trash:
                p.startNewSubPath (c.x - s * 0.3f, c.y - s * 0.15f);
                p.lineTo (c.x - s * 0.22f, c.y + s * 0.45f);
                p.lineTo (c.x + s * 0.22f, c.y + s * 0.45f);
                p.lineTo (c.x + s * 0.3f, c.y - s * 0.15f);
                p.startNewSubPath (c.x - s * 0.42f, c.y - s * 0.25f); p.lineTo (c.x + s * 0.42f, c.y - s * 0.25f);
                p.startNewSubPath (c.x - s * 0.12f, c.y - s * 0.25f);
                p.lineTo (c.x - s * 0.12f, c.y - s * 0.42f);
                p.lineTo (c.x + s * 0.12f, c.y - s * 0.42f);
                p.lineTo (c.x + s * 0.12f, c.y - s * 0.25f);
                break;
        }

        g.setColour (juce::Colours::white.withAlpha (0.9f * alpha));
        g.strokePath (p, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

private:
    Icon icon;
};
} // namespace sad::ui
