#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "TekkDSP.h"

struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

class TekkMasterProcessor : public juce::AudioProcessor
{
public:
    TekkMasterProcessor();
    ~TekkMasterProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TekkMaster"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const std::vector<Preset>& presets();

    juce::AudioProcessorValueTreeState apvts;
    tekk::MasterChain chain;

private:
    tekk::Params readParams() const;
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    int currentPreset = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TekkMasterProcessor)
};
