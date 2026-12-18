#include "PluginEditor.h"

using namespace mn;

static juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

MeiaNoiteSynthEditor::Knob& MeiaNoiteSynthEditor::addKnob (const juce::String& id, const juce::String& caption)
{
    auto* k = knobs.add (new Knob());
    k->caption = caption;
    setupKnob (k->slider);
    addAndMakeVisible (k->slider);
    k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.params, id, k->slider);
    if (auto* rp = processor.params.getParameter (id))
        k->slider.setDoubleClickReturnValue (true, rp->convertFrom0to1 (rp->getDefaultValue()));
    k->slider.onValueChange = [this] { repaint (envGraph); };
    return *k;
}

MeiaNoiteSynthEditor::Combo& MeiaNoiteSynthEditor::addCombo (const juce::String& id, const juce::String& caption)
{
    auto* c = combos.add (new Combo());
    c->caption = caption;
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.params.getParameter (id)))
        c->box.addItemList (choice->choices, 1);
    addAndMakeVisible (c->box);
    c->att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.params, id, c->box);
    return *c;
}

MeiaNoiteSynthEditor::MeiaNoiteSynthEditor (MeiaNoiteSynthProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    wave1 = &addCombo ("wave", "ONDA 1");
    wave2 = &addCombo ("wave2", "ONDA 2");
    oct2  = &addCombo ("oct2", "OITAVA 2");
    detune = &addKnob ("detune2", "DETUNE");
    mix2   = &addKnob ("mix2", "MIX OSC 2");
    sub    = &addKnob ("sub", "SUB");

    cutoff = &addKnob ("cutoff", "CORTE");
    reso   = &addKnob ("reso", utf8 ("RESSON\xc3\x82NCIA"));
    fenv   = &addKnob ("fenv", "ENVELOPE");

    attack  = &addKnob ("attack", "ATTACK");
    decay   = &addKnob ("decay", "DECAY");
    sustain = &addKnob ("sustain", "SUSTAIN");
    release = &addKnob ("release", "RELEASE");

    chorusK = &addKnob ("chorus", "CHORUS");
    reverbK = &addKnob ("reverb", "REVERB");
    volume  = &addKnob ("volume", "VOLUME");

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("PRESETS");
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx != processor.getCurrentProgram())
            processor.setCurrentProgram (idx);
        shownPreset = idx;
    };
    addAndMakeVisible (presetBox);

    setSize (980, 640);
    timerCallback();
    startTimerHz (10);
}

MeiaNoiteSynthEditor::~MeiaNoiteSynthEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MeiaNoiteSynthEditor::timerCallback()
{
    const int cur = processor.getCurrentProgram();
    if (cur != shownPreset)
    {
        shownPreset = cur;
        presetBox.setSelectedItemIndex (cur, juce::dontSendNotification);
    }
}

void MeiaNoiteSynthEditor::drawSection (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t)
{
    drawPanel (g, r.toFloat());
    g.setColour (colours::gold);
    g.setFont (title (19.0f).withExtraKerningFactor (0.08f));
    g.drawText (t, r.reduced (18, 10).removeFromTop (22), juce::Justification::centredLeft);
}

void MeiaNoiteSynthEditor::drawEnvelope (juce::Graphics& g, juce::Rectangle<int> r)
{
    using namespace colours;
    const float a = (float) attack->slider.getValue();
    const float d = (float) decay->slider.getValue();
    const float s = (float) sustain->slider.getValue();
    const float rel = (float) release->slider.getValue();

    // escala de tempo comprimida (raiz) para caber tempos curtos e longos
    auto tw = [] (float t) { return std::sqrt (juce::jmax (0.0f, t)); };
    const float hold = 0.5f;
    const float total = tw (a) + tw (d) + hold + tw (rel);
    auto area = r.toFloat().reduced (2.0f, 4.0f);
    auto xAt = [&] (float units) { return area.getX() + area.getWidth() * units / total; };
    auto yAt = [&] (float lvl)   { return area.getBottom() - area.getHeight() * lvl; };

    juce::Path path;
    path.startNewSubPath (xAt (0), yAt (0));
    path.lineTo (xAt (tw (a)), yAt (1));
    path.lineTo (xAt (tw (a) + tw (d)), yAt (s));
    path.lineTo (xAt (tw (a) + tw (d) + hold), yAt (s));
    path.lineTo (xAt (total), yAt (0));

    juce::Path fill (path);
    fill.closeSubPath();
    juce::ColourGradient grad (gold.withAlpha (0.20f), 0, area.getY(), gold.withAlpha (0.0f), 0, area.getBottom(), false);
    g.setGradientFill (grad);
    g.fillPath (fill);

    g.setColour (cream.withAlpha (0.08f));
    g.drawHorizontalLine ((int) area.getBottom(), area.getX(), area.getRight());
    g.setColour (gold.withAlpha (0.18f));
    g.strokePath (path, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (gold);
    g.strokePath (path, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void MeiaNoiteSynthEditor::paint (juce::Graphics& g)
{
    drawBackground (g, getLocalBounds());
    drawHeader (g, getLocalBounds().removeFromTop (78), "MEIA NOITE SYNTH", "");

    drawSection (g, oscPanel, "OSCILADORES");
    drawSection (g, filterPanel, "FILTRO");
    drawSection (g, envPanel, "ENVELOPE");
    drawSection (g, fxPanel, "EFEITOS");
    drawEnvelope (g, envGraph);

    for (auto* k : knobs)  drawCaption (g, k->capArea, k->caption);
    for (auto* c : combos) drawCaption (g, c->capArea, c->caption, juce::Justification::centredLeft);
}

void MeiaNoiteSynthEditor::layoutKnobs (juce::Rectangle<int> area, std::initializer_list<Knob*> list, int size)
{
    const int colW = area.getWidth() / (int) list.size();
    for (auto* k : list)
    {
        auto col = area.removeFromLeft (colW);
        k->capArea = col.removeFromBottom (16);
        k->slider.setBounds (col.withSizeKeepingCentre (size, size));
    }
}

void MeiaNoiteSynthEditor::resized()
{
    // preset no cabecalho
    presetBox.setBounds (getWidth() - 28 - 220, 34, 220, 32);

    auto area = getLocalBounds().withTrimmedTop (104).withTrimmedBottom (24).reduced (28, 0);
    const int gap = 16;

    auto top = area.removeFromTop ((area.getHeight() - gap) / 2);
    area.removeFromTop (gap);
    auto bottom = area;

    oscPanel = top.removeFromLeft ((int) (top.getWidth() * 0.58f));
    top.removeFromLeft (gap);
    filterPanel = top;

    envPanel = bottom.removeFromLeft ((int) (bottom.getWidth() * 0.58f));
    bottom.removeFromLeft (gap);
    fxPanel = bottom;

    const int knobSize = 84;

    // osciladores: combos em cima, knobs embaixo
    {
        auto r = oscPanel.reduced (18, 12).withTrimmedTop (30);
        auto comboRow = r.removeFromTop (54);
        const int cw = (comboRow.getWidth() - 20) / 3;
        for (auto* c : { wave1, wave2, oct2 })
        {
            auto col = comboRow.removeFromLeft (cw);
            comboRow.removeFromLeft (10);
            c->capArea = col.removeFromTop (16);
            c->box.setBounds (col.removeFromTop (32));
        }
        r.removeFromTop (6);
        layoutKnobs (r, { detune, mix2, sub }, knobSize);
    }

    // filtro
    layoutKnobs (filterPanel.reduced (12, 12).withTrimmedTop (40), { cutoff, reso, fenv }, knobSize);

    // envelope: grafico + 4 knobs
    {
        auto r = envPanel.reduced (18, 12).withTrimmedTop (30);
        envGraph = r.removeFromTop (44);
        r.removeFromTop (4);
        layoutKnobs (r, { attack, decay, sustain, release }, 76);
    }

    // efeitos
    layoutKnobs (fxPanel.reduced (12, 12).withTrimmedTop (40), { chorusK, reverbK, volume }, knobSize);
}
