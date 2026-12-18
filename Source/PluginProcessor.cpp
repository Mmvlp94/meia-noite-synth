#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Som e voz do sintetizador
struct MNSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

class MNVoice : public juce::SynthesiserVoice
{
public:
    void setParams (int newWave, float attack, float release)
    {
        wave = newWave;
        adsrParams.attack  = attack;
        adsrParams.decay   = 0.2f;
        adsrParams.sustain = 0.8f;
        adsrParams.release = release;
        adsr.setParameters (adsrParams);
    }

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<MNSound*> (s) != nullptr;
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        const auto sr = getSampleRate();
        increment = juce::MidiMessage::getMidiNoteInHertz (midiNote) / (sr > 0 ? sr : 44100.0);
        phase = 0.0;
        level = 0.15f + 0.25f * velocity;
        adsr.setSampleRate (sr > 0 ? sr : 44100.0);
        adsr.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            adsr.noteOff();
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    using SynthesiserVoice::renderNextBlock;
    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive())
            return;

        for (int i = 0; i < num; ++i)
        {
            const float s = nextSample() * level * adsr.getNextSample();

            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, start + i, s);

            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    // PolyBLEP: suaviza as quinas da onda para reduzir chiado digital (aliasing)
    static double polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }

    float nextSample()
    {
        double v = 0.0;

        switch (wave)
        {
            case 0: // Seno
                v = std::sin (juce::MathConstants<double>::twoPi * phase);
                break;
            case 1: // Serra
                v = 2.0 * phase - 1.0;
                v -= polyBlep (phase, increment);
                break;
            default: // Quadrada
            {
                v = phase < 0.5 ? 1.0 : -1.0;
                v += polyBlep (phase, increment);
                double p2 = phase + 0.5;
                if (p2 >= 1.0) p2 -= 1.0;
                v -= polyBlep (p2, increment);
                break;
            }
        }

        phase += increment;
        if (phase >= 1.0) phase -= 1.0;
        return (float) v;
    }

    juce::ADSR adsr;
    juce::ADSR::Parameters adsrParams;
    double phase = 0.0, increment = 0.0;
    float level = 0.0f;
    int wave = 1;
};

//==============================================================================
MeiaNoiteSynthProcessor::MeiaNoiteSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "PARAMS", createLayout())
{
    waveParam    = params.getRawParameterValue ("wave");
    attackParam  = params.getRawParameterValue ("attack");
    releaseParam = params.getRawParameterValue ("release");
    cutoffParam  = params.getRawParameterValue ("cutoff");
    volumeParam  = params.getRawParameterValue ("volume");

    for (int i = 0; i < 8; ++i)
        synth.addVoice (new MNVoice());

    synth.addSound (new MNSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout MeiaNoiteSynthProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Onda",
                                                         StringArray { "Seno", "Serra", "Quadrada" }, 1));

    NormalisableRange<float> attackRange (0.001f, 2.0f);
    attackRange.setSkewForCentre (0.2f);
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack", attackRange, 0.01f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 1.0f ? String (juce::roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; })));

    NormalisableRange<float> releaseRange (0.01f, 4.0f);
    releaseRange.setSkewForCentre (0.5f);
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release", releaseRange, 0.4f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 1.0f ? String (juce::roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; })));

    NormalisableRange<float> cutoffRange (80.0f, 18000.0f);
    cutoffRange.setSkewForCentre (1200.0f);
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Filtro", cutoffRange, 6000.0f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v < 1000.0f ? String (juce::roundToInt (v)) + " Hz" : String (v / 1000.0f, 1) + " kHz"; })));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume",
                                                        NormalisableRange<float> (0.0f, 1.0f), 0.7f,
                                                        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (juce::roundToInt (v * 100.0f)) + " %"; })));

    return { p.begin(), p.end() };
}

void MeiaNoiteSynthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock,
                                  (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) };
    filter.prepare (spec);
    filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setResonance (0.8f);
    filter.reset();

    gainSmoothed.reset (sampleRate, 0.02);
    gainSmoothed.setCurrentAndTargetValue (volumeParam->load());
}

bool MeiaNoiteSynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void MeiaNoiteSynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int wave = (int) waveParam->load();
    const float attack = attackParam->load();
    const float release = releaseParam->load();

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<MNVoice*> (synth.getVoice (i)))
            v->setParams (wave, attack, release);

    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    filter.setCutoffFrequency (cutoffParam->load());
    juce::dsp::AudioBlock<float> block (buffer);
    filter.process (juce::dsp::ProcessContextReplacing<float> (block));

    gainSmoothed.setTargetValue (volumeParam->load());
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float g = gainSmoothed.getNextValue();
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, i, std::tanh (buffer.getSample (ch, i) * g)); // tanh evita clip duro
    }
}

juce::AudioProcessorEditor* MeiaNoiteSynthProcessor::createEditor()
{
    return new MeiaNoiteSynthEditor (*this);
}

void MeiaNoiteSynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = params.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MeiaNoiteSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (params.state.getType()))
            params.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MeiaNoiteSynthProcessor();
}
