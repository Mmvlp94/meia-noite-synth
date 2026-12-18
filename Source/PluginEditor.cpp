#include "PluginEditor.h"

namespace
{
    const juce::Colour kGold  (0xffc8a252);
    const juce::Colour kDark  (0xff1c130e);
    const juce::Colour kCream (0xfff4e1c0);
}

MeiaNoiteSynthEditor::MeiaNoiteSynthEditor (MeiaNoiteSynthProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    // Cores da marca
    lnf.setColour (juce::Slider::rotarySliderFillColourId,    kGold);
    lnf.setColour (juce::Slider::rotarySliderOutlineColourId, kDark.brighter (0.35f));
    lnf.setColour (juce::Slider::thumbColourId,               kCream);
    lnf.setColour (juce::Slider::textBoxTextColourId,         kCream);
    lnf.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
    lnf.setColour (juce::Label::textColourId,                 kCream);
    lnf.setColour (juce::ComboBox::backgroundColourId,        kDark.brighter (0.15f));
    lnf.setColour (juce::ComboBox::textColourId,              kCream);
    lnf.setColour (juce::ComboBox::outlineColourId,           kGold);
    lnf.setColour (juce::ComboBox::arrowColourId,             kGold);
    lnf.setColour (juce::PopupMenu::backgroundColourId,       kDark);
    lnf.setColour (juce::PopupMenu::textColourId,             kCream);
    lnf.setColour (juce::PopupMenu::highlightedBackgroundColourId, kGold);
    lnf.setColour (juce::PopupMenu::highlightedTextColourId,  kDark);
    setLookAndFeel (&lnf);

    waveBox.addItemList ({ "Seno", "Serra", "Quadrada" }, 1);
    addAndMakeVisible (waveBox);
    waveLabel.setText ("ONDA", juce::dontSendNotification);
    waveLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (waveLabel);

    setupKnob (attack,  attackLabel,  "ATTACK");
    setupKnob (release, releaseLabel, "RELEASE");
    setupKnob (cutoff,  cutoffLabel,  "FILTRO");
    setupKnob (volume,  volumeLabel,  "VOLUME");

    waveAtt    = std::make_unique<ComboAttachment>  (processor.params, "wave",    waveBox);
    attackAtt  = std::make_unique<SliderAttachment> (processor.params, "attack",  attack);
    releaseAtt = std::make_unique<SliderAttachment> (processor.params, "release", release);
    cutoffAtt  = std::make_unique<SliderAttachment> (processor.params, "cutoff",  cutoff);
    volumeAtt  = std::make_unique<SliderAttachment> (processor.params, "volume",  volume);

    setSize (600, 280);
}

MeiaNoiteSynthEditor::~MeiaNoiteSynthEditor()
{
    setLookAndFeel (nullptr);
}

void MeiaNoiteSynthEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (s);

    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (l);
}

void MeiaNoiteSynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (kDark);

    auto header = getLocalBounds().removeFromTop (70).reduced (24, 0);

    g.setColour (kGold);
    g.setFont (juce::FontOptions (30.0f, juce::Font::bold));
    g.drawText ("MEIA NOITE", header.removeFromLeft (300), juce::Justification::centredLeft);

    g.setColour (kCream);
    g.setFont (juce::FontOptions (15.0f));
    g.drawText ("SYNTH  v1.0", header, juce::Justification::centredRight);

    g.setColour (kGold.withAlpha (0.6f));
    g.fillRect (24, 68, getWidth() - 48, 1);
}

void MeiaNoiteSynthEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (85).reduced (16, 10);
    const int colW = area.getWidth() / 5;

    auto waveCol = area.removeFromLeft (colW);
    waveLabel.setBounds (waveCol.removeFromTop (22));
    waveBox.setBounds (waveCol.withSizeKeepingCentre (colW - 16, 30).translated (0, -20));

    juce::Slider* knobs[]  = { &attack, &release, &cutoff, &volume };
    juce::Label*  labels[] = { &attackLabel, &releaseLabel, &cutoffLabel, &volumeLabel };

    for (int i = 0; i < 4; ++i)
    {
        auto col = area.removeFromLeft (colW);
        labels[i]->setBounds (col.removeFromTop (22));
        knobs[i]->setBounds (col.reduced (6, 0));
    }
}
