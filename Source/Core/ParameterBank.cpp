#include "ParameterBank.h"

#include <atomic>

namespace b3core
{

namespace
{
constexpr float def (GParam p) noexcept
{
    switch (p)
    {
        case GParam::MasterGain:          return 0.80f;
        case GParam::Expression:          return 1.00f;
        case GParam::Drive:               return 0.15f;
        case GParam::ReverbMix:           return 0.12f;
        case GParam::LeslieSpeed:         return 1.00f; // chorale
        case GParam::MicDistance:         return 0.35f;
        case GParam::StereoSpread:        return 0.70f;
        case GParam::TuningMode:          return 0.00f;
        case GParam::Leakage:             return 0.08f;
        case GParam::KeyClick:            return 0.35f;
        case GParam::SplitMode:           return 0.00f;
        case GParam::PercussionOn:        return 0.00f;
        case GParam::PercussionVolume:    return 1.00f;
        case GParam::PercussionDecay:     return 1.00f;
        case GParam::PercussionHarmonic:  return 0.00f;
        default:                          return 0.0f;
    }
}
} // namespace

ParameterBank::ParameterBank() noexcept
{
    resetToDefaults();
}

void ParameterBank::resetToDefaults() noexcept
{
    for (int i = 0; i < kNumParams; ++i)
    {
        float v = 0.0f;
        if (i < kNumGlobalParams)
            v = def (static_cast<GParam> (i));
        else
        {
            const int manual = (i - kNumGlobalParams) / kParamsPerManual;
            const int local  = (i - kNumGlobalParams) % kParamsPerManual;

            // Default registration: "888000000" on the manuals, "88" on pedal.
            if (local < kNumDrawbars)
            {
                if (manual == kPedal)
                    v = (local == 0 || local == 2) ? 1.0f : 0.0f; // 16' + 8'
                else
                    v = (local <= 2) ? 1.0f : 0.0f;                // 16' + 5 1/3' + 8'
            }
            else
            {
                v = 0.0f; // vibrato selector / on-off
            }
        }
        values[static_cast<size_t> (i)].store (v, std::memory_order_relaxed);
    }

    clearAllCcMappings();

    // Useful out-of-the-box mappings. Anything can be re-assigned via MIDI Learn.
    setCcMapping (7,  static_cast<int> (GParam::MasterGain));
    setCcMapping (11, static_cast<int> (GParam::Expression));
    setCcMapping (1,  static_cast<int> (GParam::Drive));
    setCcMapping (64, static_cast<int> (GParam::LeslieSpeed)); // momentary fast

    for (int bar = 0; bar < kNumDrawbars; ++bar)
    {
        setCcMapping (20 + bar, drawbarParam (kUpper, bar));
        setCcMapping (30 + bar, drawbarParam (kLower, bar));
    }
    setCcMapping (40, drawbarParam (kPedal, 0));
    setCcMapping (41, drawbarParam (kPedal, 2));
}

void ParameterBank::clearAllCcMappings() noexcept
{
    for (auto& m : ccMap)
        m.store (-1, std::memory_order_relaxed);
}

} // namespace b3core
