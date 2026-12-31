#pragma once

#include <juce_core/juce_core.h>

#include "../Core/ParameterBank.h"

namespace B3Param
{
inline juce::String idFor (int coreIndex)
{
    using namespace b3core;

    if (coreIndex < kNumGlobalParams)
    {
        switch (static_cast<GParam> (coreIndex))
        {
            case GParam::MasterGain:         return "master";
            case GParam::Expression:         return "expression";
            case GParam::Drive:              return "drive";
            case GParam::ReverbMix:          return "reverb";
            case GParam::LeslieSpeed:        return "leslie_speed";
            case GParam::MicDistance:        return "mic_distance";
            case GParam::StereoSpread:       return "stereo_spread";
            case GParam::TuningMode:         return "tuning";
            case GParam::Leakage:            return "leakage";
            case GParam::KeyClick:           return "key_click";
            case GParam::SplitMode:          return "split";
            case GParam::PercussionOn:       return "perc_on";
            case GParam::PercussionVolume:   return "perc_volume";
            case GParam::PercussionDecay:    return "perc_decay";
            case GParam::PercussionHarmonic: return "perc_harmonic";
            default:                          return "global_unknown";
        }
    }

    const int manual = (coreIndex - kNumGlobalParams) / kParamsPerManual;
    const int local  = (coreIndex - kNumGlobalParams) % kParamsPerManual;
    const char* prefix = manual == kUpper ? "upper_" : (manual == kLower ? "lower_" : "pedal_");

    if (local < kNumDrawbars)
        return juce::String (prefix) + "drawbar_" + juce::String (local + 1);
    if (local == kNumDrawbars)   return juce::String (prefix) + "vibrato";
    return juce::String (prefix) + "vibrato_on";
}

inline juce::String nameFor (int coreIndex)
{
    using namespace b3core;

    if (coreIndex < kNumGlobalParams)
    {
        switch (static_cast<GParam> (coreIndex))
        {
            case GParam::MasterGain:         return "Master Volume";
            case GParam::Expression:         return "Expression";
            case GParam::Drive:              return "Tube Drive";
            case GParam::ReverbMix:          return "Reverb";
            case GParam::LeslieSpeed:        return "Leslie Speed";
            case GParam::MicDistance:        return "Mic Distance";
            case GParam::StereoSpread:       return "Stereo Spread";
            case GParam::TuningMode:         return "Tuning (Gear / Equal)";
            case GParam::Leakage:            return "Crosstalk";
            case GParam::KeyClick:           return "Key Click";
            case GParam::SplitMode:          return "Split Keyboard";
            case GParam::PercussionOn:       return "Percussion";
            case GParam::PercussionVolume:   return "Percussion Volume";
            case GParam::PercussionDecay:    return "Percussion Decay";
            case GParam::PercussionHarmonic: return "Percussion Harmonic";
            default:                          return "Unknown";
        }
    }

    const int manual = (coreIndex - kNumGlobalParams) / kParamsPerManual;
    const int local  = (coreIndex - kNumGlobalParams) % kParamsPerManual;
    const char* prefix = manual == kUpper ? "Upper " : (manual == kLower ? "Lower " : "Pedal ");

    const juce::String p (prefix);
    if (local < kNumDrawbars)
        return p + juce::String (kDrawbarFootages[static_cast<size_t> (local)]) + " drawbar";
    if (local == kNumDrawbars) return p + "Vibrato/Chorus";
    return p + "Vibrato On";
}
} // namespace B3Param
