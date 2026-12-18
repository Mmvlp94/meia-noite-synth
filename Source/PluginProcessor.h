#pragma once
#include <JuceHeader.h>

// Valores lidos pelas vozes a cada bloco
struct VoiceParams
{
    int wave1 = 1, wave2 = 1, oct2 = 0;
    float detune2 = 12.0f, mix2 = 0.5f, sub = 0.0f;
    float cutoff = 6000.0f, reso = 0.707f, fenv = 0.3f;
    float attack = 0.01f, decay = 0.3f, sustain = 0.8f, release = 0.4f;
};

struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

class MeiaNoiteSynthProcessor : public juce::AudioProcessor
{
public:
    MeiaNoiteSynthProcessor();
    ~MeiaNoiteSynthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    // presets de fabrica
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState params;
    static const std::vector<Preset>& getPresets();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return params.getRawParameterValue (id)->load(); }

    juce::Synthesiser synth;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::SmoothedValue<float> gainSmoothed;
    float limEnv = 1.0f, limRelease = 0.999f;
    int currentPreset = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeiaNoiteSynthProcessor)
};
