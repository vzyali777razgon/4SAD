#include "PluginEditor.h"

using namespace sad::ui;

SadAudioProcessorEditor::SadAudioProcessorEditor (SadAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), chain (p, laf), mini (chain),
      defaultHint (tr8 ("Наведи на любой элемент, чтобы узнать, что он делает"))
{
    addAndMakeVisible (chain);
    addAndMakeVisible (mini);
    for (auto* b : { &prev, &next, &undo, &redo, &power, &plus, &trash })
        addAndMakeVisible (*b);

    prev.setEnabled (false);
    next.setEnabled (false);
    prev.setHelpText (tr8 ("Пресеты появятся позже"));
    next.setHelpText (tr8 ("Пресеты появятся позже"));

    undo.setHelpText (tr8 ("Отменить последнее изменение ручек"));
    redo.setHelpText (tr8 ("Вернуть отменённое изменение"));
    undo.onClick = [this] { proc.undoManager.undo(); };
    redo.onClick = [this] { proc.undoManager.redo(); };

    power.setClickingTogglesState (true);
    power.setHelpText (tr8 ("Общее включение: выключено, звук идёт мимо плагина"));
    powerAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "master_on", power);

    plus.setHelpText (tr8 ("Добавить модуль в цепочку"));
    trash.setHelpText (tr8 ("Убрать выбранный модуль из цепочки (кликни по нему)"));
    plus.onClick  = [this] { showAddPanel(); };
    trash.onClick = [this] { chain.removeSelected(); };

    chain.onViewChanged = [this] { mini.repaint(); };

    hint.setText (defaultHint, juce::dontSendNotification);
    hint.setJustificationType (juce::Justification::centred);
    hint.setColour (juce::Label::textColourId, juce::Colour (0xff8a8a92));
    hint.setFont (juce::Font (juce::FontOptions (14.f)));
    hint.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (hint);

    addMouseListener (this, true);
    setSize (1100, 650);
    startTimerHz (30);
}

SadAudioProcessorEditor::~SadAudioProcessorEditor()
{
    stopTimer();
}

void SadAudioProcessorEditor::timerCallback()
{
    undo.setEnabled (proc.undoManager.canUndo());
    redo.setEnabled (proc.undoManager.canRedo());

    // измерители: мгновенный подъём, плавный спад
    const float i = proc.inPeak.exchange (0.f), o = proc.outPeak.exchange (0.f);
    inLevel  = juce::jmax (i, inLevel * 0.88f);
    outLevel = juce::jmax (o, outLevel * 0.88f);
    repaint (meterArea.toNearestInt());
}

void SadAudioProcessorEditor::showAddPanel()
{
    auto panel = std::make_unique<AddPanel> (proc,
        [safe = juce::Component::SafePointer<SadAudioProcessorEditor> (this)] (int idx)
        {
            if (safe != nullptr)
                safe->chain.addModule (idx);
        });
    juce::CallOutBox::launchAsynchronously (std::move (panel), plus.getScreenBounds(), nullptr);
}

void SadAudioProcessorEditor::updateHint (const juce::MouseEvent& e)
{
    juce::String text;
    for (auto* c = e.eventComponent; c != nullptr && c != this; c = c->getParentComponent())
        if (c->getHelpText().isNotEmpty())
        {
            text = c->getHelpText();
            break;
        }
    hint.setText (text.isNotEmpty() ? text : defaultHint, juce::dontSendNotification);
}

void SadAudioProcessorEditor::mouseMove (const juce::MouseEvent& e)  { updateHint (e); }
void SadAudioProcessorEditor::mouseEnter (const juce::MouseEvent& e) { updateHint (e); }
void SadAudioProcessorEditor::mouseExit (const juce::MouseEvent&)
{
    hint.setText (defaultHint, juce::dontSendNotification);
}

void SadAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff27272b), (float) getWidth() * 0.5f, (float) getHeight() * 0.45f,
                                             juce::Colour (0xff17171a), 0.f, 0.f, true));
    g.fillAll();

    drawChunkyText (g, "4SAD", { 18.f, 8.f, 120.f, 46.f }, 38.f, juce::Colour (0xffb794ff), juce::Colour (0xff3b1d8a));
    g.setColour (juce::Colour (0xff8a8a92));
    g.setFont (juce::Font (juce::FontOptions (11.f)));
    g.drawText ("Beta 0.1", 92, 46, 70, 14, juce::Justification::centredLeft);

    // измерители IN и OUT
    auto drawMeter = [&] (juce::Rectangle<float> r, float level, const char* name)
    {
        g.setColour (juce::Colour (0xff8a8a92));
        g.setFont (juce::Font (juce::FontOptions (10.f, juce::Font::bold)));
        g.drawText (name, r.removeFromLeft (26.f), juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff2a2a2e));
        g.fillRoundedRectangle (r, 3.f);
        const float db = juce::Decibels::gainToDecibels (juce::jmax (level, 1.0e-5f));
        const float frac = juce::jlimit (0.f, 1.f, (db + 60.f) / 60.f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff39e66b), r.getX(), 0.f,
                                                 juce::Colour (0xffff4a4a), r.getRight(), 0.f, false));
        g.fillRoundedRectangle (r.withWidth (r.getWidth() * frac), 3.f);
    };
    drawMeter (meterArea.withHeight (10.f).translated (0.f, 6.f), inLevel, "IN");
    drawMeter (meterArea.withHeight (10.f).translated (0.f, 24.f), outLevel, "OUT");

    g.setColour (juce::Colour (0xff2c2c30));
    g.fillRoundedRectangle (pill, 20.f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (15.f, juce::Font::bold)));
    g.drawText ("Init", pill.withTrimmedLeft (40.f).withTrimmedRight (40.f), juce::Justification::centred);
}

void SadAudioProcessorEditor::resized()
{
    const int w = getWidth(), h = getHeight();

    pill = { (float) w * 0.5f - 180.f, 12.f, 360.f, 40.f };
    prev.setBounds ((int) pill.getX() + 6, 18, 28, 28);
    next.setBounds ((int) pill.getRight() - 34, 18, 28, 28);

    power.setBounds (w - 62, 10, 44, 44);
    redo.setBounds (power.getX() - 44, 14, 36, 36);
    undo.setBounds (redo.getX() - 40, 14, 36, 36);
    meterArea = juce::Rectangle<float> ((float) undo.getX() - 130.f, 12.f, 118.f, 40.f);

    chain.setBounds (0, 66, w, h - 66 - 112);

    trash.setBounds (w - 14 - 64, h - 96, 64, 64);
    plus.setBounds (trash.getX() - 72, h - 96, 64, 64);
    mini.setBounds (14, h - 102, plus.getX() - 12 - 14, 76);

    hint.setBounds (0, h - 26, w, 22);
}
