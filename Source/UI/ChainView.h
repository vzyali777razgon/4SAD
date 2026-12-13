#pragma once
#include "ModuleView.h"

namespace sad::ui
{
// Горизонтальная лента модулей с кабелями. Модули перетаскиваются мышью,
// пустое место тянется для прокрутки, колесо тоже прокручивает.
class ChainView : public juce::Component
{
public:
    static constexpr int kW = 206, kH = 310, kGap = 46, kPad = 60;

    ChainView (SadAudioProcessor& p, SadLookAndFeel& l) : proc (p), laf (l)
    {
        for (int pos = 0; pos < proc.rack.chainSize(); ++pos)
            addView (proc.rack.orderAt (pos));
    }

    std::function<void()> onViewChanged;

    int numViews() const { return views.size(); }
    ModuleView& viewAt (int i) { return *views[i]; }
    float getScrollX() const { return scrollX; }
    int getContentWidth() const
    {
        const int n = views.size();
        return n == 0 ? 0 : 2 * kPad + n * kW + (n - 1) * kGap;
    }
    int getMaxScroll() const { return juce::jmax (0, getContentWidth() - getWidth()); }

    void setScrollX (float v)
    {
        scrollX = juce::jlimit (0.f, (float) getMaxScroll(), v);
        layoutViews (false);
        if (onViewChanged) onViewChanged();
    }

    void addModule (int moduleIndex)
    {
        const int before = proc.rack.chainSize();
        proc.rack.addToChain (moduleIndex);
        if (proc.rack.chainSize() > before)
        {
            addView (moduleIndex);
            layoutViews (false);
            setScrollX ((float) getMaxScroll());
        }
    }

    void removeSelected()
    {
        if (selected == nullptr) return;
        const int pos = views.indexOf (selected.getComponent());
        if (pos < 0) return;

        selected = nullptr;
        proc.rack.removeFromChain (pos);
        views.remove (pos);
        scrollX = juce::jlimit (0.f, (float) getMaxScroll(), scrollX);
        layoutViews (true);
        if (onViewChanged) onViewChanged();
    }

    void paint (juce::Graphics& g) override
    {
        const int n = views.size();
        if (n == 0)
        {
            g.setColour (juce::Colours::white.withAlpha (0.4f));
            g.setFont (juce::Font (juce::FontOptions (16.f)));
            g.drawText (tr8 ("Цепочка пуста. Нажми + внизу, чтобы добавить модуль"), getLocalBounds(), juce::Justification::centred);
            return;
        }

        const float cy = (float) getHeight() * 0.5f;
        auto left  = [this] (int i) { return (float) (kPad + i * (kW + kGap) - (int) scrollX + 10); };
        auto right = [&] (int i) { return left (i) + (float) kW - 20.f; };

        drawCable (g, { left (0) - (float) kGap - 20.f, cy }, { left (0), cy });
        for (int i = 0; i + 1 < n; ++i)
            drawCable (g, { right (i), cy }, { left (i + 1), cy });
        drawCable (g, { right (n - 1), cy }, { right (n - 1) + (float) kGap + 20.f, cy });
    }

    void resized() override
    {
        scrollX = juce::jlimit (0.f, (float) getMaxScroll(), scrollX);
        layoutViews (false);
    }

    void mouseDown (const juce::MouseEvent&) override { panStart = scrollX; select (nullptr); }
    void mouseDrag (const juce::MouseEvent& e) override { setScrollX (panStart - (float) e.getDistanceFromDragStartX()); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        setScrollX (scrollX - 700.f * (std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY));
    }

private:
    void addView (int moduleIndex)
    {
        auto* v = views.add (new ModuleView (proc, moduleIndex, laf));
        v->onSelect  = [this] (ModuleView* m) { select (m); };
        v->onDropped = [this] (ModuleView* m) { dropped (m); };
        addAndMakeVisible (v);
    }

    void select (ModuleView* m)
    {
        selected = m;
        for (auto* v : views)
            v->setSelected (v == m);
    }

    void dropped (ModuleView* m)
    {
        const int from = views.indexOf (m);
        if (from < 0) return;

        const float centre = (float) m->getX() + scrollX + (float) kW * 0.5f;
        int to = (int) std::lround ((centre - (float) kPad - (float) kW * 0.5f) / (float) (kW + kGap));
        to = juce::jlimit (0, views.size() - 1, to);

        if (to != from)
        {
            proc.rack.moveModule (from, to);
            views.move (from, to);
        }
        layoutViews (true);
        if (onViewChanged) onViewChanged();
    }

    void layoutViews (bool animate)
    {
        auto& animator = juce::Desktop::getInstance().getAnimator();
        const int y = (getHeight() - kH) / 2;
        for (int i = 0; i < views.size(); ++i)
        {
            auto* v = views[i];
            const juce::Rectangle<int> target (kPad + i * (kW + kGap) - (int) scrollX, y, kW, kH);
            v->setRestingY (y);
            if (animate)
                animator.animateComponent (v, target, 1.0f, 180, false, 1.0, 1.0);
            else
            {
                animator.cancelAnimation (v, false);
                v->setBounds (target);
            }
        }
        repaint();
    }

    static void drawCable (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b)
    {
        juce::Path p;
        const float dx = b.x - a.x;
        const float sag = 28.f + std::abs (dx) * 0.12f;
        p.startNewSubPath (a);
        p.cubicTo (a.x + dx * 0.35f, a.y + sag, b.x - dx * 0.35f, b.y + sag, b.x, b.y);

        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.strokePath (p, juce::PathStrokeType (10.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                      juce::AffineTransform::translation (0.f, 3.f));
        g.setColour (juce::Colour (0xffd6406f));
        g.strokePath (p, juce::PathStrokeType (7.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xffff9fc0).withAlpha (0.8f));
        g.strokePath (p, juce::PathStrokeType (2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                      juce::AffineTransform::translation (0.f, -1.5f));

        for (auto plug : { juce::Rectangle<float> (a.x, a.y - 8.f, 14.f, 16.f), juce::Rectangle<float> (b.x - 14.f, b.y - 8.f, 14.f, 16.f) })
        {
            g.setColour (juce::Colour (0xffb8bcc2));
            g.fillRoundedRectangle (plug, 3.f);
            g.setColour (juce::Colour (0xff6a6e74));
            g.drawRoundedRectangle (plug, 3.f, 1.f);
        }
    }

    SadAudioProcessor& proc;
    SadLookAndFeel& laf;
    juce::OwnedArray<ModuleView> views;
    juce::Component::SafePointer<ModuleView> selected;
    float scrollX = 0.f, panStart = 0.f;
};

//==============================================================================
// Нижняя лента с миниатюрами и окошком текущей видимой области
class MiniMap : public juce::Component
{
public:
    explicit MiniMap (ChainView& c) : chain (c) { setHelpText (tr8 ("Карта цепочки: тяни окошко, чтобы листать")); }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff222225));
        g.fillRoundedRectangle (r, 16.f);

        const int n = chain.numViews();
        if (n == 0) return;

        const auto inner = r.reduced (18.f, 8.f);
        const float slot = juce::jmin (84.f, inner.getWidth() / (float) n);
        const float total = slot * (float) n;

        for (int i = 0; i < n; ++i)
        {
            auto cell = juce::Rectangle<float> (inner.getX() + (float) i * slot, inner.getY(), slot, inner.getHeight())
                            .reduced (slot * 0.24f, 3.f);
            const auto& sk = chain.viewAt (i).getSkin();
            paintPedalBody (g, cell, sk, true);
            drawChunkyText (g, tr8 (sk.title), cell.removeFromTop (cell.getHeight() * 0.45f), 9.f,
                            juce::Colour (sk.titleFill), juce::Colour (sk.titleOutline));
        }

        const float cw = (float) juce::jmax (1, chain.getContentWidth());
        const float wx = inner.getX() + chain.getScrollX() / cw * total;
        const float ww = juce::jmin (total, (float) chain.getWidth() / cw * total);
        const juce::Rectangle<float> win (wx, inner.getY() - 4.f, ww, inner.getHeight() + 8.f);

        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawRoundedRectangle (win, 10.f, 2.f);
        g.fillRoundedRectangle (win.getX() - 3.f, win.getCentreY() - 10.f, 6.f, 20.f, 3.f);
        g.fillRoundedRectangle (win.getRight() - 3.f, win.getCentreY() - 10.f, 6.f, 20.f, 3.f);
    }

    void mouseDown (const juce::MouseEvent& e) override { scrollTo (e); }
    void mouseDrag (const juce::MouseEvent& e) override { scrollTo (e); }

private:
    void scrollTo (const juce::MouseEvent& e)
    {
        const int n = chain.numViews();
        if (n == 0) return;
        const auto inner = getLocalBounds().toFloat().reduced (18.f, 8.f);
        const float total = juce::jmin (84.f, inner.getWidth() / (float) n) * (float) n;
        const float cw = (float) juce::jmax (1, chain.getContentWidth());
        const float centreContent = (e.position.x - inner.getX()) / total * cw;
        chain.setScrollX (centreContent - (float) chain.getWidth() * 0.5f);
    }

    ChainView& chain;
};

//==============================================================================
// Всплывающая панель «Добавить модуль»
class AddPanel : public juce::Component
{
public:
    AddPanel (SadAudioProcessor& p, std::function<void (int)> pick) : proc (p), onPick (std::move (pick))
    {
        pool = proc.rack.poolModules();
        const int rows = juce::jmax (1, ((int) pool.size() + kCols - 1) / kCols);
        setSize (kCols * kCellW + 32, 56 + rows * kCellH + 16);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff262628));
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::FontOptions (16.f, juce::Font::bold)));
        g.drawText (tr8 ("Добавить модуль"), 16, 12, getWidth() - 32, 24, juce::Justification::centredLeft);

        if (pool.empty())
        {
            g.setColour (juce::Colours::white.withAlpha (0.5f));
            g.setFont (juce::Font (juce::FontOptions (14.f)));
            g.drawText (tr8 ("Все модули уже в цепочке"), getLocalBounds().withTrimmedTop (40), juce::Justification::centred);
            return;
        }

        for (int i = 0; i < (int) pool.size(); ++i)
        {
            const auto cell = cellRect (i);
            auto& m = proc.rack.getModule (pool[(size_t) i]);
            const auto& sk = skinFor (m.getId());
            auto art = cell.reduced (24.f, 6.f).withTrimmedBottom (20.f);
            paintPedalBody (g, art, sk, true);
            drawChunkyText (g, tr8 (sk.title), art.removeFromTop (art.getHeight() * 0.4f), 12.f,
                            juce::Colour (sk.titleFill), juce::Colour (sk.titleOutline));
            g.setColour (juce::Colours::white.withAlpha (0.7f));
            g.setFont (juce::Font (juce::FontOptions (12.f)));
            g.drawText (m.getName(), cell.withTrimmedTop (cell.getHeight() - 20.f), juce::Justification::centred);
        }
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < (int) pool.size(); ++i)
            if (cellRect (i).contains (e.position))
            {
                auto cb = onPick;
                const int idx = pool[(size_t) i];
                if (cb) cb (idx);
                if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
                    box->dismiss();
                return;
            }
    }

private:
    static constexpr int kCols = 4, kCellW = 104, kCellH = 112;

    juce::Rectangle<float> cellRect (int i) const
    {
        return { 16.f + (float) ((i % kCols) * kCellW), 48.f + (float) ((i / kCols) * kCellH), (float) kCellW, (float) kCellH };
    }

    SadAudioProcessor& proc;
    std::function<void (int)> onPick;
    std::vector<int> pool;
};
} // namespace sad::ui
