#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MeiaNoiteSynthEditor : public juce::AudioProcessorEditor
{
public:
    explicit MeiaNoiteSynthEditor (MeiaNoiteSynthProcessor&);
    ~MeiaNoiteSynthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text);

    MeiaNoiteSynthProcessor& processor;
    juce::LookAndFeel_V4 lnf;

    juce::ComboBox waveBox;
    juce::Label waveLabel;
    juce::Slider attack, release, cutoff, volume;
    juce::Label attackLabel, releaseLabel, cutoffLabel, volumeLabel;

    std::unique_ptr<ComboAttachment> waveAtt;
    std::unique_ptr<SliderAttachment> attackAtt, releaseAtt, cutoffAtt, volumeAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeiaNoiteSynthEditor)
};
