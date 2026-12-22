#include <juce_audio_utils/juce_audio_utils.h>

class VoixClip : public juce::AudioProcessor
{
public:
    VoixClip() : AudioProcessor (BusesProperties()
          .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
          .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false))
    {
        add (drive,  "drive",  "Drive (dB)",          0.0f, 36.0f, 12.0f);
        add (seuil,  "seuil",  "Seuil (dB)",        -24.0f,  0.0f, -6.0f);
        add (instru, "instru", "Poids instru (dB)", -24.0f, 24.0f,  0.0f);
        add (douceur,"douceur","Douceur",             0.0f,  1.0f,  0.2f);
        add (mix,    "mix",    "Mix",                 0.0f,  1.0f,  1.0f);
        add (sortie, "sortie", "Sortie (dB)",       -24.0f, 24.0f,  0.0f);
    }

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        auto in = l.getMainInputChannelSet();
        if (in != l.getMainOutputChannelSet()) return false;
        return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        auto voix = getBusBuffer (buffer, true, 0);
        auto side = getBusBuffer (buffer, true, 1);

        const float g = juce::Decibels::decibelsToGain (drive->get());
        const float c = juce::Decibels::decibelsToGain (seuil->get());
        const float k = juce::Decibels::decibelsToGain (instru->get());
        const float out = juce::Decibels::decibelsToGain (sortie->get());
        const float d = douceur->get(), m = mix->get();

        auto clip = [c, d] (float x)
        {
            const float n = x / c;
            return c * ((1.0f - d) * juce::jlimit (-1.0f, 1.0f, n) + d * std::tanh (n));
        };

        for (int ch = 0; ch < voix.getNumChannels(); ++ch)
        {
            auto* v = voix.getWritePointer (ch);
            const float* s = side.getNumChannels() > 0
                ? side.getReadPointer (juce::jmin (ch, side.getNumChannels() - 1)) : nullptr;

            for (int i = 0; i < voix.getNumSamples(); ++i)
            {
                const float dry = v[i];
                const float inst = s != nullptr ? s[i] * k : 0.0f;
                // On sature voix + instru, puis on retire l'instru saturee seule
                const float wet = (clip (g * (dry + inst)) - clip (g * inst)) / g;
                v[i] = (dry + m * (wet - dry)) * out;
            }
        }
    }

    void getStateInformation (juce::MemoryBlock& data) override
    {
        juce::XmlElement xml ("VoixClip");
        for (auto* p : getParameters())
            xml.setAttribute (static_cast<juce::AudioProcessorParameterWithID*> (p)->paramID,
                              (double) p->getValue());
        copyXmlToBinary (xml, data);
    }

    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            for (auto* p : getParameters())
                p->setValueNotifyingHost ((float) xml->getDoubleAttribute (
                    static_cast<juce::AudioProcessorParameterWithID*> (p)->paramID, p->getValue()));
    }

    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor (*this); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "VoixClip"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

private:
    void add (juce::AudioParameterFloat*& p, const char* id, const char* nom, float mini, float maxi, float def)
    {
        addParameter (p = new juce::AudioParameterFloat (juce::ParameterID { id, 1 }, nom, mini, maxi, def));
    }

    juce::AudioParameterFloat *drive, *seuil, *instru, *douceur, *mix, *sortie;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoixClip(); }
