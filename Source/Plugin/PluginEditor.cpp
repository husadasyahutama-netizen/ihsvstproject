#include "PluginEditor.h"

#include <algorithm>

namespace
{
const juce::Colour walnut      (0xff3a2415);
const juce::Colour panelColour (0xff5a3a22);
const juce::Colour cream       (0xfff3e2c0);
const juce::Colour amber       (0xffffb347);
const juce::Colour darkSlot    (0xff1b1009);
}

class B3LookAndFeel : public juce::LookAndFeel_V4
{
public:
    B3LookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, walnut);
        setColour (juce::Label::textColourId, cream);
        setColour (juce::ComboBox::backgroundColourId, darkSlot);
        setColour (juce::ComboBox::textColourId, cream);
        setColour (juce::ComboBox::outlineColourId, amber.withAlpha (0.4f));
        setColour (juce::Slider::thumbColourId, amber);
        setColour (juce::Slider::rotarySliderFillColourId, amber);
        setColour (juce::Slider::rotarySliderOutlineColourId, darkSlot);
        setColour (juce::Slider::trackColourId, amber.withAlpha (0.6f));
        setColour (juce::TextButton::buttonColourId, panelColour);
        setColour (juce::TextButton::textColourOffId, cream);
    }
};

// ---------------------------------------------------------------------------
// B3Drawbar
// ---------------------------------------------------------------------------

B3Drawbar::B3Drawbar (B3CoreEditor& editor_, int paramIndex, juce::String label_, juce::Colour colour_)
    : editor (editor_), param (paramIndex), label (std::move (label_)), colour (colour_)
{
}

void B3Drawbar::paint (juce::Graphics& g)
{
    const float top = 14.0f, bottom = static_cast<float> (getHeight()) - 34.0f;
    const float trackX = static_cast<float> (getWidth()) * 0.5f - 11.0f;
    const float barW = 22.0f;

    g.setColour (darkSlot);
    g.fillRoundedRectangle (trackX - 3.0f, top - 6.0f, barW + 6.0f, bottom - top + 12.0f, 4.0f);

    g.setColour (cream.withAlpha (0.35f));
    for (int i = 0; i <= 8; ++i)
    {
        const float y = bottom - (i / 8.0f) * (bottom - top);
        g.drawHorizontalLine (static_cast<int> (y), trackX - 3.0f, trackX + 2.0f);
        g.drawHorizontalLine (static_cast<int> (y), trackX + barW - 2.0f, trackX + barW + 3.0f);
    }

    const float y = bottom - value * (bottom - top);
    const juce::Rectangle<float> bar (trackX - 4.0f, y, barW + 8.0f, bottom - y + 4.0f);
    g.setColour (colour);
    g.fillRect (bar);
    g.setColour (cream.withAlpha (0.8f));
    g.drawRect (bar, 1.0f);

    g.setColour (cream);
    g.setFont (juce::Font (12.0f, juce::Font::bold));
    g.drawText (label, getLocalBounds().removeFromBottom (20), juce::Justification::centred);
}

void B3Drawbar::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
    {
        editor.getProcessor().beginMidiLearn (param);
        return;
    }
    dragging = true;
    setFromY (e.getPosition().y);
}

void B3Drawbar::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging) setFromY (e.getPosition().y);
}

void B3Drawbar::mouseUp (const juce::MouseEvent&) { dragging = false; }

void B3Drawbar::setValue (float v)
{
    if (dragging) return;
    v = juce::jlimit (0.0f, 1.0f, v);
    if (std::abs (v - value) > 0.0001f)
    {
        value = v;
        repaint();
    }
}

void B3Drawbar::setFromY (float y)
{
    const float top = 14.0f, bottom = static_cast<float> (getHeight()) - 34.0f;
    float t = (bottom - y) / (bottom - top);
    t = juce::jlimit (0.0f, 1.0f, t);
    const float stepped = std::round (t * 8.0f) / 8.0f;
    if (std::abs (stepped - value) > 0.0001f)
    {
        value = stepped;
        editor.setParamValue (param, value);
        repaint();
    }
}

// ---------------------------------------------------------------------------
// B3Rocker / B3SpeedButton
// ---------------------------------------------------------------------------

B3Rocker::B3Rocker (B3CoreEditor& editor_, int paramIndex, juce::String label_,
                    int positions_, float maxValue_)
    : editor (editor_), param (paramIndex), label (std::move (label_)),
      positions (positions_), maxValue (maxValue_)
{
    setName (label);
}

void B3Rocker::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    g.setColour (darkSlot);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (value > 0.5f ? amber : cream.withAlpha (0.25f));
    g.fillRoundedRectangle (r.reduced (4.0f), 3.0f);

    g.setColour (value > 0.5f ? darkSlot : cream);
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    juce::String text = label;
    if (positions > 2)
        text << " " << (1 + juce::roundToInt (value * static_cast<float> (positions - 1)));
    g.drawText (text, r, juce::Justification::centred);
}

void B3Rocker::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
    {
        editor.getProcessor().beginMidiLearn (param);
        return;
    }

    float next = value;
    if (positions <= 2)
        next = value > 0.5f ? 0.0f : maxValue;
    else
    {
        const float step = maxValue / static_cast<float> (positions - 1);
        next = value + step;
        if (next > maxValue + 0.0001f) next = 0.0f;
    }
    value = next;
    editor.setParamValue (param, value);
    repaint();
}

void B3Rocker::setValue (float v)
{
    v = juce::jlimit (0.0f, 1.0f, v);
    if (std::abs (v - value) > 0.0001f)
    {
        value = v;
        repaint();
    }
}

B3SpeedButton::B3SpeedButton (B3CoreEditor& editor_, int paramIndex, juce::String label, float target_)
    : B3Rocker (editor_, paramIndex, std::move (label), 3, 1.0f), target (target_)
{
}

void B3SpeedButton::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const bool lit = std::abs (getValue() - target) < 0.01f;
    g.setColour (darkSlot);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (lit ? amber : cream.withAlpha (0.25f));
    g.fillRoundedRectangle (r.reduced (4.0f), 3.0f);
    g.setColour (lit ? darkSlot : cream);
    g.setFont (juce::Font (10.0f, juce::Font::bold));
    g.drawText (getName(), r, juce::Justification::centred);
}

void B3SpeedButton::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
    {
        editor.getProcessor().beginMidiLearn (getParam());
        return;
    }
    editor.setParamValue (getParam(), target);
    repaint();
}

// ---------------------------------------------------------------------------
// B3Knob / B3RotorView
// ---------------------------------------------------------------------------

B3Knob::B3Knob (B3CoreEditor& editor_, int paramIndex, juce::String label)
    : editor (editor_), param (paramIndex)
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    setRange (0.0, 1.0, 0.001);
    setName (label);
    onValueChange = [this] { editor.setParamValue (param, static_cast<float> (getValue())); };
}

void B3RotorView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (darkSlot);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (amber.withAlpha (0.25f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    g.setFont (juce::Font (10.0f));
    g.setColour (cream);
    g.drawText (" Leslie 122 ", r.removeFromTop (16), juce::Justification::centredLeft);

    auto drawRotor = [&] (float angle, float radius, juce::Colour c)
    {
        const auto cx = r.getCentreX(), cy = r.getCentreY();
        g.addTransform (juce::AffineTransform::rotation (angle, cx, cy));
        g.setColour (c);
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 2.0f);
        g.drawLine (cx, cy, cx + radius, cy, 3.0f);
    };

    drawRotor (processor.getOrgan().hornAngle(), r.getHeight() * 0.30f, amber);
    drawRotor (processor.getOrgan().drumAngle(), r.getHeight() * 0.18f, cream.withAlpha (0.7f));
}

// ---------------------------------------------------------------------------
// Editor
// ---------------------------------------------------------------------------

B3CoreEditor::B3CoreEditor (B3CoreProcessor& processor_)
    : juce::AudioProcessorEditor (processor_), processor (processor_)
{
    lookAndFeel = std::make_unique<B3LookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

    content.setBounds (0, 0, 1000, 640);
    addAndMakeVisible (content);

    presets = b3core::factoryPresets();

    addLabel ("B3-CORE  |  Virtual Tonewheel Organ", 20, 12, 420, 28, 20.0f, true);
    addLabel ("Preset:", 470, 16, 60, 22, 13.0f);

    presetBox.setBounds (530, 14, 240, 26);
    for (const auto& p : presets) presetBox.addItem (p.name, presetBox.getNumItems() + 1);
    presetBox.setSelectedItemIndex (0, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int index = presetBox.getSelectedItemIndex();
        if (index >= 0) applyPreset (index);
    };
    content.addAndMakeVisible (presetBox);

    zoomSlider.setBounds (790, 14, 190, 26);
    zoomSlider.setRange (75.0, 200.0, 1.0);
    zoomSlider.setValue (100.0, juce::dontSendNotification);
    zoomSlider.onValueChange = [this]
    {
        const int z = juce::roundToInt (zoomSlider.getValue());
        setSize (1000 * z / 100, 640 * z / 100);
    };
    content.addAndMakeVisible (zoomSlider);

    learnLabel.setBounds (20, 46, 960, 24);
    learnLabel.setFont (juce::Font (12.0f));
    content.addAndMakeVisible (learnLabel);

    tabs = std::make_unique<juce::TabbedComponent> (juce::TabbedButtonBar::TabsAtTop);
    tabs->setBounds (20, 80, 620, 400);
    tabs->addTab ("UPPER", panelColour, makeDrawbarPage (b3core::kUpper), true);
    tabs->addTab ("LOWER", panelColour, makeDrawbarPage (b3core::kLower), true);
    tabs->addTab ("PEDAL", panelColour, makeDrawbarPage (b3core::kPedal), true);
    content.addAndMakeVisible (*tabs);

    addLabel ("MECHANICS & TUNING", 660, 82, 310, 24, 14.0f, true);

    addRocker (static_cast<int> (b3core::GParam::PercussionOn),       "PERC",  660, 116, 72);
    addRocker (static_cast<int> (b3core::GParam::PercussionVolume),   "VOL",   740, 116, 72);
    addRocker (static_cast<int> (b3core::GParam::PercussionDecay),    "DECAY", 820, 116, 72);
    addRocker (static_cast<int> (b3core::GParam::PercussionHarmonic), "HARM",  900, 116, 74);

    addRocker (static_cast<int> (b3core::GParam::TuningMode), "TUNING", 660, 162, 100);
    addRocker (static_cast<int> (b3core::GParam::SplitMode),  "SPLIT",  770, 162, 100);
    addRocker (static_cast<int> (b3core::GParam::Leakage),    "LEAK",   880, 162, 94);

    addLabel ("Right-click any control for MIDI Learn", 660, 205, 320, 22, 11.0f);

    auto addKnob = [this] (int param, const char* text, int x, int y, int size = 84)
    {
        auto k = std::make_unique<B3Knob> (*this, param, text);
        k->setBounds (x, y, size, size + 18);
        content.addAndMakeVisible (k.get());
        knobs.push_back (std::move (k));
    };
    addKnob (static_cast<int> (b3core::GParam::Drive),        "DRIVE",   670, 245);
    addKnob (static_cast<int> (b3core::GParam::ReverbMix),    "REVERB",  764, 245);
    addKnob (static_cast<int> (b3core::GParam::MicDistance),  "MIC",     858, 245);
    addKnob (static_cast<int> (b3core::GParam::StereoSpread), "SPREAD",  670, 355);
    addKnob (static_cast<int> (b3core::GParam::KeyClick),     "CLICK",   764, 355);

    rotorView = std::make_unique<B3RotorView> (processor);
    rotorView->setBounds (858, 355, 116, 110);
    content.addAndMakeVisible (*rotorView);

    addLabel ("LESLIE SPEED", 660, 492, 130, 22, 13.0f, true);

    auto addSpeed = [this] (const char* text, float target, int x)
    {
        auto b = std::make_unique<B3SpeedButton> (
            *this, static_cast<int> (b3core::GParam::LeslieSpeed), text, target);
        b->setBounds (x, 522, 84, 30);
        content.addAndMakeVisible (b.get());
        rockers.push_back (std::move (b));
    };
    addSpeed ("STOP",    0.0f, 660);
    addSpeed ("CHORALE", 0.5f, 752);
    addSpeed ("TREMOLO", 1.0f, 844);

    addLabel ("Upper: MIDI ch.1   Lower: ch.2   Pedal: ch.3   |   CC64 = Leslie fast",
              20, 500, 620, 24, 11.0f);

    setSize (1000, 640);
    startTimerHz (30);
    syncControls();
}

B3CoreEditor::~B3CoreEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

juce::Label* B3CoreEditor::addLabel (const juce::String& text, int x, int y, int w, int h,
                                     float fontSize, bool bold)
{
    auto label = std::make_unique<juce::Label> ("", text);
    label->setBounds (x, y, w, h);
    label->setFont (juce::Font (fontSize, bold ? juce::Font::bold : juce::Font::plain));
    juce::Label* raw = label.get();
    labels.push_back (std::move (label));
    content.addAndMakeVisible (raw);
    return raw;
}

B3Rocker* B3CoreEditor::addRocker (int param, const char* text, int x, int y, int w,
                                   int positions, float maxValue)
{
    auto r = std::make_unique<B3Rocker> (*this, param, text, positions, maxValue);
    r->setBounds (x, y, w, 30);
    B3Rocker* raw = r.get();
    rockers.push_back (std::move (r));
    content.addAndMakeVisible (raw);
    return raw;
}

juce::Component* B3CoreEditor::makeDrawbarPage (int manual)
{
    auto* page = new juce::Component();

    const int count = (manual == b3core::kPedal) ? 2 : b3core::kNumDrawbars;
    const int spacing = (manual == b3core::kPedal) ? 110 : 62;

    for (int i = 0; i < count; ++i)
    {
        const int barIndex = (manual == b3core::kPedal && i == 1) ? 2 : i;
        const int colourIndex = b3core::kDrawbarColours[static_cast<size_t> (barIndex)];
        const juce::Colour c = colourIndex == 0 ? juce::Colour (0xff15100c)
                             : (colourIndex == 1 ? juce::Colour (0xff7a4a20) : cream);

        auto d = std::make_unique<B3Drawbar> (
            *this, b3core::drawbarParam (manual, barIndex),
            b3core::kDrawbarFootages[static_cast<size_t> (barIndex)], c);
        d->setBounds (16 + i * spacing, 30, 56, 260);
        page->addAndMakeVisible (d.get());
        drawbars[static_cast<size_t> (manual * b3core::kNumDrawbars + i)] = std::move (d);
    }

    auto vibLabel = std::make_unique<juce::Label> ("", "VIBRATO / CHORUS");
    vibLabel->setBounds (16, 305, 240, 22);
    vibLabel->setFont (juce::Font (13.0f, juce::Font::bold));
    page->addAndMakeVisible (vibLabel.get());
    labels.push_back (std::move (vibLabel));

    auto vibSel = std::make_unique<B3Rocker> (*this, b3core::vibSelectParam (manual),
                                              "V1 C1 V2 C2 V3 C3", 6, 1.0f);
    vibSel->setBounds (16, 332, 280, 30);
    page->addAndMakeVisible (vibSel.get());
    rockers.push_back (std::move (vibSel));

    auto vibOn = std::make_unique<B3Rocker> (*this, b3core::vibOnParam (manual), "ON", 2, 1.0f);
    vibOn->setBounds (304, 332, 80, 30);
    page->addAndMakeVisible (vibOn.get());
    rockers.push_back (std::move (vibOn));

    return page;
}

void B3CoreEditor::applyPreset (int index)
{
    if (index < 0 || index >= static_cast<int> (presets.size())) return;
    for (int i = 0; i < b3core::kNumParams; ++i)
        setParamValue (i, presets[static_cast<size_t> (index)].values[static_cast<size_t> (i)]);
    processor.setPresetIndex (index);
    syncControls();
}

void B3CoreEditor::syncControls()
{
    for (auto& d : drawbars)
        if (d != nullptr) d->setValue (processor.getParamValue (d->getParam()));
    for (auto& r : rockers)
        if (r != nullptr) r->setValue (processor.getParamValue (r->getParam()));
    for (auto& k : knobs)
        if (k != nullptr && ! k->isMouseButtonDown())
            k->setValue (processor.getParamValue (k->getParam()), juce::dontSendNotification);
}

void B3CoreEditor::paint (juce::Graphics& g)
{
    g.fillAll (walnut);
}

void B3CoreEditor::resized()
{
    content.setBounds (0, 0, 1000, 640);
    const float sx = static_cast<float> (getWidth())  / 1000.0f;
    const float sy = static_cast<float> (getHeight()) / 640.0f;
    content.setTransform (juce::AffineTransform::scale (sx, sy));
}

void B3CoreEditor::timerCallback()
{
    syncControls();

    const int cc = processor.takeLastLearnedCC();
    if (cc >= 0)
    {
        learnedMessage = "MIDI Learn: assigned CC " + juce::String (cc);
        learnedMessageUntil = juce::Time::getMillisecondCounter() + 2500;
    }

    if (processor.isLearning())
        learnLabel.setText ("MIDI Learn: move a fader/knob on your controller...", juce::dontSendNotification);
    else if (juce::Time::getMillisecondCounter() < learnedMessageUntil)
        learnLabel.setText (learnedMessage, juce::dontSendNotification);
    else
        learnLabel.setText ("Right-click a drawbar or switch to assign MIDI CC", juce::dontSendNotification);

    if (rotorView != nullptr) rotorView->repaint();
}
