#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../MNKit/MNKit.h"

class MeiaNoiteSynthEditor : public juce::AudioProcessorEditor,
                             private juce::Timer
{
public:
    explicit MeiaNoiteSynthEditor (MeiaNoiteSynthProcessor&);
    ~MeiaNoiteSynthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::String caption;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::Rectangle<int> capArea;
    };
    struct Combo
    {
        juce::ComboBox box;
        juce::String caption;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
        juce::Rectangle<int> capArea;
    };

    Knob& addKnob (const juce::String& id, const juce::String& caption);
    Combo& addCombo (const juce::String& id, const juce::String& caption);
    void layoutKnobs (juce::Rectangle<int> area, std::initializer_list<Knob*> knobs, int size);
    void drawSection (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title);
    void drawEnvelope (juce::Graphics& g, juce::Rectangle<int> r);

    MeiaNoiteSynthProcessor& processor;
    mn::LookAndFeel lnf;

    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<Combo> combos;
    Knob *detune{}, *mix2{}, *sub{}, *cutoff{}, *reso{}, *fenv{}, *attack{}, *decay{}, *sustain{}, *release{}, *chorusK{}, *reverbK{}, *volume{};
    Combo *wave1{}, *wave2{}, *oct2{};
    juce::ComboBox presetBox;

    juce::Rectangle<int> oscPanel, filterPanel, envPanel, fxPanel, envGraph;
    int shownPreset = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeiaNoiteSynthEditor)
};
