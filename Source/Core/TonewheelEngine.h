#pragma once

#include "Common.h"
#include "SineTable.h"
#include "TonewheelTable.h"

namespace b3core
{

// 91 continuously running (free-running phase) sine oscillators. Every wheel
// is rendered once per sample into a scratch array, then the manuals sum the
// wheels they need. This is both physically faithful and very cheap.
class TonewheelEngine
{
public:
    void prepare (double sampleRate, bool pureEqualTemperament) noexcept
    {
        mSampleRate = sampleRate;
        for (int i = 0; i < kNumTonewheels; ++i)
        {
            const double hz = pureEqualTemperament
                            ? equalTemperedFrequency (i + 1)
                            : authenticFrequency (i + 1);
            mIncrement[static_cast<size_t> (i)] = hz / sampleRate;
        }
    }

    void setLeakage (float amount) noexcept { mLeakage = clampf (amount, 0.0f, 1.0f); }

    void render() noexcept
    {
        const auto& sine = sharedSineTable();

        for (int i = 0; i < kNumTonewheels; ++i)
        {
            double p = mPhase[static_cast<size_t> (i)] + mIncrement[static_cast<size_t> (i)];
            if (p >= 1.0) p -= 1.0; // increments are always far below 1.0
            mPhase[static_cast<size_t> (i)] = p;
            mRaw[static_cast<size_t> (i)] = sine.sin01 (p);
        }

        const float leak = mLeakage * 0.25f;
        for (int i = 0; i < kNumTonewheels; ++i)
        {
            const float prev = mRaw[static_cast<size_t> (i == 0 ? 0 : i - 1)];
            const float next = mRaw[static_cast<size_t> (i == kNumTonewheels - 1 ? kNumTonewheels - 1 : i + 1)];
            mWheels[static_cast<size_t> (i)] = (1.0f - 2.0f * leak) * mRaw[static_cast<size_t> (i)]
                                              + leak * (prev + next);
        }
    }

    float wheel (int wheel1Based) const noexcept
    {
        if (wheel1Based < 1) wheel1Based = 1;
        if (wheel1Based > kNumTonewheels) wheel1Based = kNumTonewheels;
        return mWheels[static_cast<size_t> (wheel1Based - 1)];
    }

    void resetPhases() noexcept
    {
        mPhase.fill (0.0);
        mRaw.fill (0.0f);
        mWheels.fill (0.0f);
    }

private:
    double mSampleRate = 48000.0;
    float mLeakage = 0.0f;
    std::array<double, kNumTonewheels> mPhase {};
    std::array<double, kNumTonewheels> mIncrement {};
    std::array<float, kNumTonewheels> mRaw {};
    std::array<float, kNumTonewheels> mWheels {};
};

} // namespace b3core
