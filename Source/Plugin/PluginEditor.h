#pragma once

#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include "../Core/Presets.h"

#include <array>
#include <memory>
#include <vector>

class B3CoreEditor;
class B3LookAndFeel;

// ---------------------------------------------------------------------------
// Custom controls
// ---------------------------------------------------------------------------

class B3Drawbar : public juce::Component
{
public:
    B3Drawbar (B3CoreEditor& editor, int paramIndex, juce::String label, juce::Colour colour);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

    void setValue (float v);
    float getValue() const noexcept { return value; }
    int   getParam() const noexcept { return param; }

private:
    void setFromY (float y);

    B3CoreEditor& editor;
    int param;
    juce::String label;
    juce::Colour colour;
    float value = 0.0f;
    bool dragging = false;
};

class B3Rocker : public juce::Component
{
public:
    B3Rocker (B3CoreEditor& editor, int paramIndex, juce::String label,
              int positions, float maxValue);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

    void setValue (float v);
    float getValue() const noexcept { return value; }
    int   getParam() const noexcept { return param; }

protected:
    B3CoreEditor& editor;
    int param;
    juce::String label;
    int positions;
    float maxValue;
    float value = 0.0f;
};

class B3SpeedButton : public B3Rocker
{
public:
    B3SpeedButton (B3CoreEditor& editor, int paramIndex, juce::String label, float target);
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    float target;
};

class B3Knob : public juce::Slider
{
public:
    B3Knob (B3CoreEditor& editor, int paramIndex, juce::String label);
    int getParam() const noexcept { return param; }

private:
    B3CoreEditor& editor;
    int param;
};

class B3RotorView : public juce::Component
{
public:
    explicit B3RotorView (B3CoreProcessor& processor) : processor (processor) {}
    void paint (juce::Graphics& g) override;

private:
    B3CoreProcessor& processor;
};

// ---------------------------------------------------------------------------
// Editor
// ---------------------------------------------------------------------------

class B3CoreEditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    explicit B3CoreEditor (B3CoreProcessor& processor);
    ~B3CoreEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

    void setParamValue (int coreIndex, float value) { processor.setParamValue (coreIndex, value); }
    B3CoreProcessor& getProcessor() noexcept { return processor; }

private:
    juce::Component* makeDrawbarPage (int manual);
    void applyPreset (int index);
    void syncControls();

    juce::Label* addLabel (const juce::String& text, int x, int y, int w, int h,
                           float fontSize, bool bold = false);
    B3Rocker* addRocker (int param, const char* text, int x, int y, int w,
                         int positions = 2, float maxValue = 1.0f);

    B3CoreProcessor& processor;

    juce::Component content;
    std::unique_ptr<juce::TabbedComponent> tabs;
    std::unique_ptr<B3LookAndFeel> lookAndFeel;
    std::unique_ptr<B3RotorView> rotorView;

    // JUCE components do not own their children, so keep them alive here.
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::array<std::unique_ptr<B3Drawbar>, b3core::kNumManuals * b3core::kNumDrawbars> drawbars {};
    std::vector<std::unique_ptr<B3Rocker>> rockers;
    std::vector<std::unique_ptr<B3Knob>> knobs;

    juce::ComboBox presetBox;
    juce::Slider zoomSlider;
    juce::Label learnLabel;
    juce::Label presetLabel;
    std::vector<b3core::Preset> presets;

    juce::uint32 learnedMessageUntil = 0;
    juce::String learnedMessage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (B3CoreEditor)
};
