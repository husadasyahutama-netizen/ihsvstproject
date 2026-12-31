#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "../Core/B3Core.h"
#include "ParameterIDs.h"

class B3CoreProcessor : public juce::AudioProcessor
{
public:
    B3CoreProcessor();
    ~B3CoreProcessor() override = default;

    // AudioProcessor overrides ------------------------------------------------
    const juce::String getName() const override { return "B3-Core"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "B3-Core"; }
    void changeProgramName (int, const juce::String&) override {}

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { organ.reset(); }
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Host/UI bridge ----------------------------------------------------------
    float getParamValue (int coreIndex) const noexcept
    {
        return organ.params().get (coreIndex);
    }

    void setParamValue (int coreIndex, float value)
    {
        if (coreIndex < 0 || coreIndex >= b3core::kNumParams) return;
        if (auto* p = apvts.getParameter (B3Param::idFor (coreIndex)))
        {
            p->beginChangeGesture();
            p->setValue (value);
            p->endChangeGesture();
        }
        organ.params().set (coreIndex, value);
    }

    void beginMidiLearn (int coreIndex) noexcept { mLearningParam.store (coreIndex); }
    void cancelMidiLearn() noexcept { mLearningParam.store (-1); }
    bool isLearning() const noexcept { return mLearningParam.load() >= 0; }
    int  learningParam() const noexcept { return mLearningParam.load(); }
    int  takeLastLearnedCC() noexcept { return mLastLearnedCC.exchange (-1); }

    int  getPresetIndex() const noexcept { return mPresetIndex; }
    void setPresetIndex (int index) noexcept { mPresetIndex = index; }

    b3core::Organ&       getOrgan() noexcept       { return organ; }
    const b3core::Organ& getOrgan() const noexcept { return organ; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void syncCoreFromApvts() noexcept;
    void syncApvtsFromCore (int coreIndex) noexcept;

    b3core::Organ organ;
    std::array<std::atomic<float>*, b3core::kNumParams> mRawParams {};
    std::atomic<int> mLearningParam { -1 };
    std::atomic<int> mLastLearnedCC { -1 };
    int mPresetIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (B3CoreProcessor)
};
