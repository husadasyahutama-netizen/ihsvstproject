#pragma once

#include <atomic>

#include "Common.h"

namespace b3core
{

// Global (manual-independent) parameters.
enum class GParam : int
{
    MasterGain = 0,
    Expression,
    Drive,
    ReverbMix,
    LeslieSpeed,      // 0 = Stop, 1 = Chorale, 2 = Tremolo
    MicDistance,
    StereoSpread,
    TuningMode,       // 0 = authentic gear ratio, 1 = pure equal temperament
    Leakage,
    KeyClick,
    SplitMode,        // 0/1 - route incoming notes across manuals by pitch
    PercussionOn,
    PercussionVolume, // 0 = soft, 1 = normal
    PercussionDecay,  // 0 = fast, 1 = slow
    PercussionHarmonic, // 0 = 2nd (4'), 1 = 3rd (2 2/3')
    NumGlobal
};

constexpr int kNumGlobalParams = static_cast<int> (GParam::NumGlobal);
constexpr int kParamsPerManual = kNumDrawbars + 2; // drawbars + vibrato select + vibrato on
constexpr int kNumParams       = kNumGlobalParams + kNumManuals * kParamsPerManual;

inline int drawbarParam (int manual, int bar) noexcept
{
    return kNumGlobalParams + manual * kParamsPerManual + bar;
}

inline int vibSelectParam (int manual) noexcept
{
    return kNumGlobalParams + manual * kParamsPerManual + kNumDrawbars;
}

inline int vibOnParam (int manual) noexcept
{
    return kNumGlobalParams + manual * kParamsPerManual + kNumDrawbars + 1;
}

// Thread-safe parameter store. The UI writes, the audio thread reads. All
// values are plain atomics; no locks, no allocation, no exceptions.
class ParameterBank
{
public:
    ParameterBank() noexcept;

    float get (int index) const noexcept
    {
        if (index < 0 || index >= kNumParams) return 0.0f;
        return values[static_cast<size_t> (index)].load (std::memory_order_relaxed);
    }

    void set (int index, float value) noexcept
    {
        if (index < 0 || index >= kNumParams) return;
        values[static_cast<size_t> (index)].store (clampf (value, 0.0f, 1.0f),
                                                   std::memory_order_relaxed);
    }

    // Returns -1 when no CC is mapped to a parameter.
    int ccToParam (int cc) const noexcept
    {
        if (cc < 0 || cc > 127) return -1;
        return ccMap[static_cast<size_t> (cc)].load (std::memory_order_relaxed);
    }

    void setCcMapping (int cc, int param) noexcept
    {
        if (cc < 0 || cc > 127) return;
        ccMap[static_cast<size_t> (cc)].store (param, std::memory_order_relaxed);
    }

    void clearCcMapping (int cc) noexcept { setCcMapping (cc, -1); }
    void clearAllCcMappings() noexcept;

    void resetToDefaults() noexcept;

private:
    std::array<std::atomic<float>, kNumParams> values {};
    std::array<std::atomic<int>, 128> ccMap {};
};

} // namespace b3core
