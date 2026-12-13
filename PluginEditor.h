#pragma once
#include "PluginProcessor.h"
#include "UI/ChainView.h"

class SadAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SadAudioProcessorEditor (SadAudioProcessor&);
    ~SadAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    using Btn = sad::ui::RoundIconButton;

    void timerCallback() override;
    void updateHint (const juce::MouseEvent&);
    void showAddPanel();

    SadAudioProcessor& proc;
    sad::ui::SadLookAndFeel laf;            // объявлен раньше chain: умирает позже
    sad::ui::ChainView chain;
    sad::ui::MiniMap mini;

    Btn prev { Btn::Icon::Prev }, next { Btn::Icon::Next }, undo { Btn::Icon::Undo }, redo { Btn::Icon::Redo },
        power { Btn::Icon::Power }, plus { Btn::Icon::Plus }, trash { Btn::Icon::Trash };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAtt;
    juce::Label hint;
    juce::Rectangle<float> pill, meterArea;
    float inLevel = 0.f, outLevel = 0.f;
    juce::String defaultHint;
};
