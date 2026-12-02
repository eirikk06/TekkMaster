#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static std::unique_ptr<juce::AudioParameterFloat> fparam (const char* id, const char* name, float lo, float hi, float def,
                                                         const char* unit, float skewCentre = 0.0f)
{
    juce::NormalisableRange<float> r (lo, hi, 0.01f);
    if (skewCentre > 0.0f) r.setSkewForCentre (skewCentre);
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def,
                                                        juce::AudioParameterFloatAttributes().withLabel (unit));
}
static std::unique_ptr<juce::AudioParameterBool> bparam (const char* id, const char* name, bool def)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
}

APVTS::ParameterLayout TekkMasterProcessor::createLayout()
{
    APVTS::ParameterLayout l;
    l.add (fparam ("input",     "Input",          -12.0f, 12.0f, 0.0f, "dB"));
    l.add (bparam ("eqOn",      "EQ On",          true));
    l.add (fparam ("lowCut",    "Low Cut",        15.0f, 60.0f, 28.0f, "Hz"));
    l.add (fparam ("lowHz",     "Kick Freq",      40.0f, 120.0f, 70.0f, "Hz"));
    l.add (fparam ("lowDb",     "Kick Boost",     -6.0f, 6.0f, 1.5f, "dB"));
    l.add (fparam ("presDb",    "Presence",       -6.0f, 6.0f, 1.0f, "dB"));
    l.add (fparam ("airDb",     "Air",            -6.0f, 6.0f, 1.5f, "dB"));
    l.add (bparam ("compOn",    "Multiband On",   true));
    l.add (fparam ("xLow",      "Low/Mid X-over", 60.0f, 300.0f, 120.0f, "Hz", 120.0f));
    l.add (fparam ("xHigh",     "Mid/High X-over",1000.0f, 10000.0f, 4000.0f, "Hz", 3500.0f));
    l.add (fparam ("thrLow",    "Low Threshold",  -36.0f, 0.0f, -16.0f, "dB"));
    l.add (fparam ("thrMid",    "Mid Threshold",  -36.0f, 0.0f, -18.0f, "dB"));
    l.add (fparam ("thrHigh",   "High Threshold", -36.0f, 0.0f, -20.0f, "dB"));
    l.add (fparam ("ratio",     "Ratio",          1.0f, 8.0f, 2.5f, ":1", 2.5f));
    l.add (fparam ("attack",    "Attack",         0.5f, 80.0f, 12.0f, "ms", 12.0f));
    l.add (fparam ("release",   "Release",        20.0f, 500.0f, 90.0f, "ms", 100.0f));
    l.add (bparam ("monoBass",  "Mono Bass",      true));
    l.add (fparam ("width",     "High Width",     0.0f, 200.0f, 115.0f, "%"));
    l.add (bparam ("clipOn",    "Clipper On",     true));
    l.add (fparam ("clipDrive", "Clip Drive",     0.0f, 18.0f, 6.0f, "dB"));
    l.add (fparam ("clipSoft",  "Clip Softness",  0.0f, 1.0f, 0.3f, ""));
    l.add (bparam ("limOn",     "Maximizer On",   true));
    l.add (fparam ("limGain",   "Maximizer Gain", 0.0f, 18.0f, 6.0f, "dB"));
    l.add (fparam ("ceiling",   "Ceiling",        -3.0f, 0.0f, -0.3f, "dB"));
    l.add (fparam ("limRel",    "Limiter Release",5.0f, 500.0f, 50.0f, "ms", 60.0f));
    l.add (bparam ("gainMatch", "Gain Match",     false));
    return l;
}

const std::vector<Preset>& TekkMasterProcessor::presets()
{
    static const std::vector<Preset> p {
        { "Hardtekk Loud",
          { {"input",0}, {"lowCut",28}, {"lowHz",70}, {"lowDb",1.5f}, {"presDb",1.0f}, {"airDb",1.5f},
            {"xLow",120}, {"xHigh",4000}, {"thrLow",-16}, {"thrMid",-18}, {"thrHigh",-20}, {"ratio",2.5f},
            {"attack",12}, {"release",90}, {"width",115}, {"clipDrive",6}, {"clipSoft",0.3f},
            {"limGain",6}, {"ceiling",-0.3f}, {"limRel",50} } },
        { "Hardtekk Extreme",
          { {"input",0}, {"lowCut",30}, {"lowHz",65}, {"lowDb",2.0f}, {"presDb",1.5f}, {"airDb",2.0f},
            {"xLow",120}, {"xHigh",4000}, {"thrLow",-18}, {"thrMid",-20}, {"thrHigh",-22}, {"ratio",3.0f},
            {"attack",10}, {"release",80}, {"width",120}, {"clipDrive",9}, {"clipSoft",0.2f},
            {"limGain",7}, {"ceiling",-0.3f}, {"limRel",40} } },
        { "Hardtekk Punch (dynamic)",
          { {"input",0}, {"lowCut",26}, {"lowHz",75}, {"lowDb",1.0f}, {"presDb",0.5f}, {"airDb",1.0f},
            {"xLow",110}, {"xHigh",4500}, {"thrLow",-12}, {"thrMid",-16}, {"thrHigh",-18}, {"ratio",2.0f},
            {"attack",25}, {"release",120}, {"width",110}, {"clipDrive",4}, {"clipSoft",0.4f},
            {"limGain",4}, {"ceiling",-0.5f}, {"limRel",80} } },
        { "Streaming Safe (-1 dBTP)",
          { {"input",0}, {"lowCut",25}, {"lowHz",70}, {"lowDb",1.0f}, {"presDb",0.5f}, {"airDb",1.0f},
            {"xLow",120}, {"xHigh",4000}, {"thrLow",-14}, {"thrMid",-16}, {"thrHigh",-18}, {"ratio",2.0f},
            {"attack",15}, {"release",100}, {"width",110}, {"clipDrive",3}, {"clipSoft",0.4f},
            {"limGain",4}, {"ceiling",-1.0f}, {"limRel",60} } },
    };
    return p;
}

TekkMasterProcessor::TekkMasterProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

int TekkMasterProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String TekkMasterProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, (int) presets().size())) return presets()[(size_t) index].name;
    return {};
}

void TekkMasterProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentPreset = index;
    for (auto& [id, v] : presets()[(size_t) index].values)
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

bool TekkMasterProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

tekk::Params TekkMasterProcessor::readParams() const
{
    tekk::Params p;
    p.inputDb = get ("input");
    p.eqOn = get ("eqOn") > 0.5f;
    p.lowCutHz = get ("lowCut"); p.lowHz = get ("lowHz"); p.lowDb = get ("lowDb");
    p.presenceDb = get ("presDb"); p.airDb = get ("airDb");
    p.compOn = get ("compOn") > 0.5f;
    p.xLowHz = get ("xLow"); p.xHighHz = get ("xHigh");
    p.thrLow = get ("thrLow"); p.thrMid = get ("thrMid"); p.thrHigh = get ("thrHigh");
    p.ratio = get ("ratio"); p.attackMs = get ("attack"); p.releaseMs = get ("release");
    p.monoBass = get ("monoBass") > 0.5f; p.widthPct = get ("width");
    p.clipOn = get ("clipOn") > 0.5f; p.clipDriveDb = get ("clipDrive"); p.clipSoft = get ("clipSoft");
    p.limOn = get ("limOn") > 0.5f; p.limGainDb = get ("limGain"); p.ceilingDb = get ("ceiling"); p.limReleaseMs = get ("limRel");
    p.gainMatch = get ("gainMatch") > 0.5f;
    return p;
}

void TekkMasterProcessor::prepareToPlay (double sampleRate, int)
{
    chain.prepare (sampleRate);
    chain.setParams (readParams(), true);
    setLatencySamples (chain.latencySamples());
}

void TekkMasterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (buffer.getNumChannels() < 2) return;
    chain.setParams (readParams());

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const int n = buffer.getNumSamples();
    // process in small slices so meters stay responsive
    for (int pos = 0; pos < n; pos += 256)
        chain.process (L + pos, R + pos, std::min (256, n - pos));
}

void TekkMasterProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void TekkMasterProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPreset = (int) vt.getProperty ("preset", 0);
            apvts.replaceState (vt);
        }
}

juce::AudioProcessorEditor* TekkMasterProcessor::createEditor() { return new TekkMasterEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TekkMasterProcessor(); }
