#include "PluginEditor.h"

namespace col
{
    const juce::Colour bg      { 0xff0d0d12 };
    const juce::Colour panel   { 0xff17171f };
    const juce::Colour edge    { 0xff2a2a36 };
    const juce::Colour accent  { 0xffff2d55 };   // neon red
    const juce::Colour accent2 { 0xff00e5ff };   // cyan
    const juce::Colour text    { 0xffe8e8f0 };
    const juce::Colour dim     { 0xff8a8a9a };
}

//==============================================================================
TekkLookAndFeel::TekkLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, col::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, col::dim);
    setColour (juce::ComboBox::backgroundColourId, col::panel);
    setColour (juce::ComboBox::outlineColourId, col::accent);
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::accent);
    setColour (juce::PopupMenu::backgroundColourId, col::panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent);
    setColour (juce::PopupMenu::textColourId, col::text);
}

void TekkLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);

    juce::Path track; track.addCentredArc (c.x, c.y, r - 3, r - 3, 0, start, end, true);
    g.setColour (col::edge); g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val; val.addCentredArc (c.x, c.y, r - 3, r - 3, 0, start, ang, true);
    g.setColour (col::accent); g.strokePath (val, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (col::panel.brighter (0.15f)); g.fillEllipse (c.x - r + 9, c.y - r + 9, (r - 9) * 2, (r - 9) * 2);
    juce::Path ptr; ptr.addRoundedRectangle (-1.5f, -(r - 10), 3.0f, (r - 10) * 0.55f, 1.5f);
    g.setColour (col::text); g.fillPath (ptr, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
}

void TekkLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? col::accent.withAlpha (0.85f) : col::edge.withAlpha (highlighted ? 1.0f : 0.7f));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (on ? juce::Colours::white : col::dim);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), r, juce::Justification::centred);
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& text)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (11.5f));
    addAndMakeVisible (slider); addAndMakeVisible (label);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

Toggle::Toggle (juce::AudioProcessorValueTreeState& s, const char* id, const juce::String& text)
{
    button.setButtonText (text);
    addAndMakeVisible (button);
    att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, button);
}

//==============================================================================
static void drawBar (juce::Graphics& g, juce::Rectangle<float> r, float amount01, juce::Colour c, const juce::String& name, const juce::String& value)
{
    g.setColour (col::dim); g.setFont (juce::FontOptions (11.0f));
    g.drawText (name, r.removeFromTop (14), juce::Justification::centredLeft);
    auto bar = r.removeFromTop (10);
    g.setColour (col::edge); g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (c); g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, amount01)), 3.0f);
    g.setColour (col::text); g.drawText (value, bar.translated (0, -14), juce::Justification::centredRight);
}

void MeterPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (12.0f);
    g.setColour (col::text); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("LOUDNESS", r.removeFromTop (18), juce::Justification::centredLeft);

    auto fmt = [] (float v) { return v <= -69.0f ? juce::String ("-inf") : juce::String (v, 1); };

    // big LUFS readout
    auto big = r.removeFromTop (54);
    g.setColour (col::accent); g.setFont (juce::FontOptions (38.0f, juce::Font::bold));
    g.drawText (fmt (outLufs), big, juce::Justification::centredLeft);
    g.setColour (col::dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("LUFS-S out", big, juce::Justification::bottomRight);

    g.setFont (juce::FontOptions (12.0f));
    g.setColour (col::text);
    g.drawText ("In: " + fmt (inLufs) + "   Momentary: " + fmt (outMom), r.removeFromTop (18), juce::Justification::centredLeft);
    const float gain = (outLufs > -69.0f && inLufs > -69.0f) ? outLufs - inLufs : 0.0f;
    g.setColour (col::accent2);
    g.drawText ("Loudness gain: " + juce::String (gain, 1) + " dB", r.removeFromTop (18), juce::Justification::centredLeft);

    // target zone bar (-14 .. -3 LUFS), hardtekk zone highlighted
    r.removeFromTop (6);
    auto zone = r.removeFromTop (14);
    auto mapL = [&] (float l) { return zone.getX() + zone.getWidth() * juce::jlimit (0.0f, 1.0f, (l + 14.0f) / 11.0f); };
    g.setColour (col::edge); g.fillRoundedRectangle (zone, 3.0f);
    g.setColour (col::accent.withAlpha (0.25f));
    g.fillRect (juce::Rectangle<float>::leftTopRightBottom (mapL (-7.0f), zone.getY(), mapL (-4.5f), zone.getBottom()));
    if (outLufs > -69.0f) { g.setColour (col::accent2); g.fillRect (mapL (outLufs) - 1.5f, zone.getY() - 2, 3.0f, zone.getHeight() + 4); }
    g.setColour (col::dim); g.setFont (juce::FontOptions (10.0f));
    auto lbl = r.removeFromTop (14);
    g.drawText ("-14", lbl, juce::Justification::centredLeft);
    g.drawText ("hardtekk-sone", lbl.withX ((int) mapL (-7.5f)).withWidth (90), juce::Justification::centredLeft);
    g.drawText ("-3", lbl, juce::Justification::centredRight);

    r.removeFromTop (10);
    g.setColour (col::text); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("GAIN REDUCTION", r.removeFromTop (18), juce::Justification::centredLeft);
    auto grText = [] (float db) { return juce::String (db, 1) + " dB"; };
    drawBar (g, r.removeFromTop (30), -grLow / 12.0f,  col::accent2, "MB Low",   grText (grLow));
    drawBar (g, r.removeFromTop (30), -grMid / 12.0f,  col::accent2, "MB Mid",   grText (grMid));
    drawBar (g, r.removeFromTop (30), -grHigh / 12.0f, col::accent2, "MB High",  grText (grHigh));
    drawBar (g, r.removeFromTop (30), clip / 12.0f,    juce::Colours::orange, "Clipper", grText (-clip));
    drawBar (g, r.removeFromTop (30), -limGr / 12.0f,  col::accent, "Maximizer", grText (limGr));
}

//==============================================================================
Knob& TekkMasterEditor::add (const char* id, const juce::String& label)
{
    knobs.push_back (std::make_unique<Knob> (proc.apvts, id, label));
    addAndMakeVisible (*knobs.back());
    knobById[id] = knobs.back().get();
    return *knobs.back();
}

Toggle& TekkMasterEditor::addToggle (const char* id, const juce::String& text)
{
    toggles.push_back (std::make_unique<Toggle> (proc.apvts, id, text));
    addAndMakeVisible (*toggles.back());
    toggleById[id] = toggles.back().get();
    return *toggles.back();
}

TekkMasterEditor::TekkMasterEditor (TekkMasterProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    add ("input", "Input"); add ("lowCut", "Low Cut"); add ("lowHz", "Kick Hz"); add ("lowDb", "Kick");
    add ("presDb", "Presence"); add ("airDb", "Air");
    add ("xLow", "X-over Lo"); add ("xHigh", "X-over Hi"); add ("thrLow", "Thr Low"); add ("thrMid", "Thr Mid");
    add ("thrHigh", "Thr High"); add ("ratio", "Ratio"); add ("attack", "Attack"); add ("release", "Release");
    add ("width", "Width Hi");
    add ("clipDrive", "Drive"); add ("clipSoft", "Softness");
    add ("limGain", "Gain"); add ("ceiling", "Ceiling"); add ("limRel", "Release");

    addToggle ("eqOn", "EQ"); addToggle ("compOn", "MULTIBAND"); addToggle ("monoBass", "MONO BASS");
    addToggle ("clipOn", "CLIPPER"); addToggle ("limOn", "MAXIMIZER"); addToggle ("gainMatch", "GAIN MATCH");

    addAndMakeVisible (meters);
    setSize (1100, 560);
    startTimerHz (30);
}

TekkMasterEditor::~TekkMasterEditor() { setLookAndFeel (nullptr); }

void TekkMasterEditor::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    auto top = getLocalBounds().removeFromTop (56).reduced (16, 10);
    g.setColour (col::accent); g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("TEKKMASTER", top, juce::Justification::centredLeft);
    g.setColour (col::dim); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("hardtekk mastering chain  //  EQ > multiband > imager > clipper > maximizer", top.withTrimmedLeft (190), juce::Justification::centredLeft);

    const char* titles[] = { "INPUT / EQ", "MULTIBAND DYNAMICS", "IMAGER", "CLIPPER", "MAXIMIZER" };
    for (size_t i = 0; i < panels.size(); ++i)
    {
        g.setColour (col::panel); g.fillRoundedRectangle (panels[i].toFloat(), 8.0f);
        g.setColour (col::edge); g.drawRoundedRectangle (panels[i].toFloat(), 8.0f, 1.0f);
        g.setColour (col::text); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (titles[i], panels[i].reduced (12, 8).removeFromTop (18), juce::Justification::centredLeft);
    }
    g.setColour (col::panel); g.fillRoundedRectangle (meters.getBounds().toFloat(), 8.0f);
    g.setColour (col::edge); g.drawRoundedRectangle (meters.getBounds().toFloat(), 8.0f, 1.0f);
}

void TekkMasterEditor::resized()
{
    auto area = getLocalBounds().reduced (12);
    auto header = area.removeFromTop (44);
    presetBox.setBounds (header.removeFromRight (240).reduced (0, 8));
    toggleById["gainMatch"]->setBounds (header.removeFromRight (120).reduced (8, 10));

    meters.setBounds (area.removeFromRight (280));
    area.removeFromRight (10);

    const int kw = 82, kh = 96;
    auto row1 = area.removeFromTop (area.getHeight() / 2 - 5);
    area.removeFromTop (10);
    auto row2 = area;

    auto placeKnobs = [&] (juce::Rectangle<int> panel, std::initializer_list<const char*> ids, const char* toggleId, int cols)
    {
        auto inner = panel.reduced (10, 8);
        auto head = inner.removeFromTop (20);
        if (toggleId != nullptr) toggleById[toggleId]->setBounds (head.removeFromRight (96).reduced (0, 1));
        inner.removeFromTop (4);
        int i = 0;
        for (auto* id : ids)
        {
            const int c = i % cols, r = i / cols;
            knobById[id]->setBounds (inner.getX() + c * kw, inner.getY() + r * kh, kw, kh);
            ++i;
        }
    };

    // row 1: EQ (3x2) + Multiband (4x2)
    panels[0] = row1.removeFromLeft (3 * kw + 20);
    row1.removeFromLeft (10);
    panels[1] = row1;
    placeKnobs (panels[0], { "input", "lowCut", "lowHz", "lowDb", "presDb", "airDb" }, "eqOn", 3);
    placeKnobs (panels[1], { "xLow", "xHigh", "ratio", "attack", "thrLow", "thrMid", "thrHigh", "release" }, "compOn", 4);

    // row 2: Imager, Clipper, Maximizer
    panels[2] = row2.removeFromLeft (2 * kw + 30);  row2.removeFromLeft (10);
    panels[3] = row2.removeFromLeft (2 * kw + 30);  row2.removeFromLeft (10);
    panels[4] = row2;
    placeKnobs (panels[2], { "width" }, "monoBass", 2);
    placeKnobs (panels[3], { "clipDrive", "clipSoft" }, "clipOn", 2);
    placeKnobs (panels[4], { "limGain", "ceiling", "limRel" }, "limOn", 3);
}

void TekkMasterEditor::timerCallback()
{
    auto fall = [] (float current, float target, float speed)
    {   // instant towards more reduction, slow fall back
        return std::abs (target) > std::abs (current) ? target : current + (target - current) * speed;
    };
    auto& c = proc.chain;
    meters.grLow  = fall (meters.grLow,  c.grLowDb.load(),  0.15f);
    meters.grMid  = fall (meters.grMid,  c.grMidDb.load(),  0.15f);
    meters.grHigh = fall (meters.grHigh, c.grHighDb.load(), 0.15f);
    meters.limGr  = fall (meters.limGr,  c.limGrDb.load(),  0.15f);
    meters.clip   = fall (meters.clip,   c.clipDb.load(),   0.15f);
    meters.inLufs = c.inLufs.load(); meters.outLufs = c.outLufs.load(); meters.outMom = c.outMomentary.load();
    meters.repaint();

    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1)
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}
