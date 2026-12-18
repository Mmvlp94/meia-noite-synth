#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
struct MNSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

class MNVoice : public juce::SynthesiserVoice
{
public:
    void prepare (double sr)
    {
        filter.prepare ({ sr, 512, 1 });
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        filter.reset();
        ampEnv.setSampleRate (sr);
        filtEnv.setSampleRate (sr);
    }

    void setParams (const VoiceParams& vp)
    {
        p = vp;
        juce::ADSR::Parameters a { p.attack, p.decay, p.sustain, p.release };
        ampEnv.setParameters (a);
        // envelope do filtro: mesmo ataque/decay, sustain menor (da o "pluck")
        filtEnv.setParameters ({ p.attack, p.decay, p.sustain * 0.5f, p.release });
        filter.setResonance (p.reso);
        updateIncrements();
    }

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<MNSound*> (s) != nullptr; }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheel) override
    {
        note = midiNote;
        bend = ((float) pitchWheel - 8192.0f) / 8192.0f * 2.0f;
        level = 0.06f + 0.10f * velocity; // headroom: acorde de 5 notas fica abaixo do limitador
        ph1 = 0.0; ph2 = 0.25; phSub = 0.0;
        updateIncrements();
        filter.reset();
        ampEnv.reset(); filtEnv.reset();
        ampEnv.noteOn(); filtEnv.noteOn();
        counter = 0;
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff) { ampEnv.noteOff(); filtEnv.noteOff(); }
        else { ampEnv.reset(); filtEnv.reset(); clearCurrentNote(); }
    }

    void pitchWheelMoved (int value) override
    {
        bend = ((float) value - 8192.0f) / 8192.0f * 2.0f;
        updateIncrements();
    }

    void controllerMoved (int, int) override {}

    using SynthesiserVoice::renderNextBlock;
    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive()) return;

        for (int i = 0; i < num; ++i)
        {
            // atualiza o corte do filtro a cada 16 amostras
            if ((counter++ & 15) == 0)
            {
                const float env = filtEnv.getNextSample();
                const float fc = juce::jlimit (20.0f, 20000.0f, p.cutoff * std::exp2 (p.fenv * 5.0f * env));
                filter.setCutoffFrequency (juce::jmin (fc, (float) getSampleRate() * 0.45f));
            }
            else
            {
                filtEnv.getNextSample();
            }

            const float o1 = osc (p.wave1, ph1, inc1);
            const float o2 = osc (p.wave2, ph2, inc2);
            const float sb = std::sin (juce::MathConstants<float>::twoPi * (float) phSub);
            float x = (1.0f - p.mix2) * o1 + p.mix2 * o2 + p.sub * sb;

            advance (ph1, inc1); advance (ph2, inc2); advance (phSub, incSub);

            x = filter.processSample (0, x);
            const float s = x * level * ampEnv.getNextSample();

            for (int ch = 0; ch < out.getNumChannels(); ++ch)
                out.addSample (ch, start + i, s);

            if (! ampEnv.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    static void advance (double& ph, double inc) { ph += inc; if (ph >= 1.0) ph -= 1.0; }

    static double polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }

    static float osc (int wave, double ph, double inc)
    {
        switch (wave)
        {
            case 0: return std::sin ((float) (juce::MathConstants<double>::twoPi * ph));
            case 1: return (float) (2.0 * ph - 1.0 - polyBlep (ph, inc));
            case 2:
            {
                double v = ph < 0.5 ? 1.0 : -1.0;
                v += polyBlep (ph, inc);
                double p2 = ph + 0.5; if (p2 >= 1.0) p2 -= 1.0;
                v -= polyBlep (p2, inc);
                return (float) (v * 0.8);
            }
            default: return (float) (1.0 - 4.0 * std::abs (ph - 0.5)) ; // triangulo
        }
    }

    void updateIncrements()
    {
        const double sr = getSampleRate() > 0 ? getSampleRate() : 44100.0;
        const double f = juce::MidiMessage::getMidiNoteInHertz (note) * std::exp2 (bend / 12.0);
        inc1 = f / sr;
        inc2 = f * std::exp2 ((double) p.oct2 + (double) p.detune2 / 1200.0) / sr;
        incSub = 0.5 * f / sr;
    }

    VoiceParams p;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::ADSR ampEnv, filtEnv;
    double ph1 = 0, ph2 = 0, phSub = 0, inc1 = 0, inc2 = 0, incSub = 0;
    float level = 0, bend = 0;
    int note = 60;
    juce::uint32 counter = 0;
};

//==============================================================================
static const juce::StringArray& waveNames()
{
    static juce::StringArray names { "Seno", "Serra", "Quadrada", juce::String (juce::CharPointer_UTF8 ("Tri\xc3\xa2ngulo")) };
    return names;
}

const std::vector<Preset>& MeiaNoiteSynthProcessor::getPresets()
{
    static const std::vector<Preset> presets =
    {
        { "Init Meia Noite", {} },
        { "Pad da Madrugada", { {"wave",1},{"wave2",1},{"oct2",1},{"detune2",18},{"mix2",0.5f},{"sub",0},{"cutoff",2200},{"reso",0.1f},{"fenv",0.15f},
                                {"attack",0.9f},{"decay",1.0f},{"sustain",0.8f},{"release",2.2f},{"chorus",0.6f},{"reverb",0.5f},{"volume",0.6f} } },
        { "Baixo Funk",       { {"wave",2},{"wave2",1},{"oct2",0},{"detune2",4},{"mix2",0.35f},{"sub",0.7f},{"cutoff",600},{"reso",0.35f},{"fenv",0.55f},
                                {"attack",0.002f},{"decay",0.25f},{"sustain",0.5f},{"release",0.12f},{"chorus",0},{"reverb",0},{"volume",0.75f} } },
        { "Pluck",            { {"wave",1},{"wave2",2},{"oct2",2},{"detune2",6},{"mix2",0.3f},{"sub",0},{"cutoff",900},{"reso",0.3f},{"fenv",0.7f},
                                {"attack",0.001f},{"decay",0.35f},{"sustain",0},{"release",0.3f},{"chorus",0.3f},{"reverb",0.35f},{"volume",0.7f} } },
        { "Lead Brilhante",   { {"wave",1},{"wave2",1},{"oct2",1},{"detune2",25},{"mix2",0.5f},{"sub",0.2f},{"cutoff",5000},{"reso",0.25f},{"fenv",0.2f},
                                {"attack",0.01f},{"decay",0.2f},{"sustain",0.9f},{"release",0.25f},{"chorus",0.2f},{"reverb",0.2f},{"volume",0.65f} } },
        { "Keys Suaves",      { {"wave",3},{"wave2",0},{"oct2",2},{"detune2",3},{"mix2",0.3f},{"sub",0.15f},{"cutoff",3000},{"reso",0.05f},{"fenv",0.3f},
                                {"attack",0.003f},{"decay",0.8f},{"sustain",0.35f},{"release",0.6f},{"chorus",0.35f},{"reverb",0.3f},{"volume",0.7f} } },
        { "Sub 808",          { {"wave",0},{"wave2",0},{"oct2",1},{"detune2",0},{"mix2",0},{"sub",0.5f},{"cutoff",18000},{"reso",0},{"fenv",0},
                                {"attack",0.001f},{"decay",1.2f},{"sustain",0.6f},{"release",0.4f},{"chorus",0},{"reverb",0},{"volume",0.8f} } },
    };
    return presets;
}

MeiaNoiteSynthProcessor::MeiaNoiteSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < 16; ++i)
        synth.addVoice (new MNVoice());
    synth.addSound (new MNSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout MeiaNoiteSynthProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto ms = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return v < 0.9995f ? String (roundToInt (v * 1000.0f)) + " ms" : String (v, 2) + " s"; });
    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (roundToInt (v * 100.0f)) + "%"; });
    auto hz = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 1) + " kHz"; });
    auto cents = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return String (roundToInt (v)) + " ct"; });

    auto range = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };

    // IDs antigos mantidos (wave, attack, release, cutoff, volume) para abrir projetos da v1
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Onda 1", waveNames(), 1));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "wave2", 2 }, "Onda 2", waveNames(), 1));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "oct2", 2 }, "Oitava 2", StringArray { "-1", "0", "+1" }, 1));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "detune2", 2 }, "Detune", NormalisableRange<float> (0.0f, 50.0f), 12.0f, cents));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix2", 2 }, "Mix Osc 2", NormalisableRange<float> (0.0f, 1.0f), 0.5f, pct));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "sub", 2 }, "Sub", NormalisableRange<float> (0.0f, 1.0f), 0.0f, pct));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Filtro", range (40.0f, 18000.0f, 1200.0f), 6000.0f, hz));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "reso", 2 }, "Ressonancia", NormalisableRange<float> (0.0f, 1.0f), 0.15f, pct));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "fenv", 2 }, "Envelope do filtro", NormalisableRange<float> (0.0f, 1.0f), 0.3f, pct));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack", range (0.001f, 3.0f, 0.2f), 0.01f, ms));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 2 }, "Decay", range (0.005f, 3.0f, 0.4f), 0.3f, ms));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "sustain", 2 }, "Sustain", NormalisableRange<float> (0.0f, 1.0f), 0.8f, pct));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release", range (0.01f, 5.0f, 0.6f), 0.4f, ms));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "chorus", 2 }, "Chorus", NormalisableRange<float> (0.0f, 1.0f), 0.25f, pct));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "reverb", 2 }, "Reverb", NormalisableRange<float> (0.0f, 1.0f), 0.2f, pct));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume", NormalisableRange<float> (0.0f, 1.0f), 0.7f, pct));

    return { p.begin(), p.end() };
}

int MeiaNoiteSynthProcessor::getNumPrograms() { return (int) getPresets().size(); }

const juce::String MeiaNoiteSynthProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, (int) getPresets().size()) ? juce::String (getPresets()[(size_t) index].name) : juce::String();
}

void MeiaNoiteSynthProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) getPresets().size())) return;
    currentPreset = index;

    // volta tudo ao padrao e aplica os valores do preset
    for (auto* param : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (auto& [id, value] : getPresets()[(size_t) index].values)
        if (auto* rp = params.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

void MeiaNoiteSynthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<MNVoice*> (synth.getVoice (i)))
            v->prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    chorus.prepare (spec);
    chorus.setRate (0.6f);
    chorus.setDepth (0.22f);
    chorus.setCentreDelay (8.0f);
    chorus.setFeedback (0.0f);
    chorus.reset();

    reverb.prepare (spec);
    reverb.reset();

    gainSmoothed.reset (sampleRate, 0.02);
    gainSmoothed.setCurrentAndTargetValue (p ("volume"));
    limEnv = 1.0f;
    limRelease = (float) std::exp (-1.0 / (0.08 * sampleRate));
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
    const int n = buffer.getNumSamples();

    VoiceParams vp;
    vp.wave1 = (int) p ("wave");
    vp.wave2 = (int) p ("wave2");
    vp.oct2 = (int) p ("oct2") - 1;
    vp.detune2 = p ("detune2");
    vp.mix2 = p ("mix2");
    vp.sub = p ("sub");
    vp.cutoff = p ("cutoff");
    vp.reso = 0.707f + std::pow (p ("reso"), 1.5f) * 9.0f;
    vp.fenv = p ("fenv");
    vp.attack = p ("attack");
    vp.decay = p ("decay");
    vp.sustain = p ("sustain");
    vp.release = p ("release");

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<MNVoice*> (synth.getVoice (i)))
            v->setParams (vp);

    synth.renderNextBlock (buffer, midi, 0, n);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    if (buffer.getNumChannels() == 2)
    {
        const float ch = p ("chorus");
        if (ch > 0.001f)
        {
            chorus.setMix (ch * 0.5f);
            chorus.process (ctx);
        }

        const float rv = p ("reverb");
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.78f;
        rp.damping = 0.45f;
        rp.width = 1.0f;
        rp.wetLevel = rv * 0.45f;
        rp.dryLevel = 1.0f - rv * 0.35f;
        reverb.setParameters (rp);
        if (rv > 0.001f)
            reverb.process (ctx);
    }

    // volume com rampa + limitador de seguranca transparente (-0.3 dBFS)
    gainSmoothed.setTargetValue (p ("volume"));
    const float ceiling = juce::Decibels::decibelsToGain (-0.3f);
    for (int i = 0; i < n; ++i)
    {
        const float g = gainSmoothed.getNextValue();
        float peak = 0.0f;
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            peak = juce::jmax (peak, std::abs (buffer.getSample (c, i) * g));
        const float target = peak > ceiling ? ceiling / peak : 1.0f;
        limEnv = target < limEnv ? target : target + (limEnv - target) * limRelease;
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            buffer.setSample (c, i, buffer.getSample (c, i) * g * limEnv);
    }
}

juce::AudioProcessorEditor* MeiaNoiteSynthProcessor::createEditor()
{
    return new MeiaNoiteSynthEditor (*this);
}

void MeiaNoiteSynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = params.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MeiaNoiteSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (params.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset = (int) tree.getProperty ("preset", 0);
            params.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MeiaNoiteSynthProcessor();
}
