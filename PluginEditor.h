#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <map>

class TekkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TekkLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

struct Knob : public juce::Component
{
    Knob (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& label);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

struct Toggle : public juce::Component
{
    Toggle (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& text);
    void resized() override { button.setBounds (getLocalBounds()); }
    juce::ToggleButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

class MeterPanel : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    float grLow = 0, grMid = 0, grHigh = 0, limGr = 0, clip = 0, inLufs = -70, outLufs = -70, outMom = -70;
};

class TekkMasterEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TekkMasterEditor (TekkMasterProcessor&);
    ~TekkMasterEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    Knob& add (const char* id, const juce::String& label);
    Toggle& addToggle (const char* id, const juce::String& text);

    TekkMasterProcessor& proc;
    TekkLookAndFeel lnf;
    juce::ComboBox presetBox;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::map<juce::String, Knob*> knobById;
    std::map<juce::String, Toggle*> toggleById;
    MeterPanel meters;
    std::array<juce::Rectangle<int>, 5> panels;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TekkMasterEditor)
};
