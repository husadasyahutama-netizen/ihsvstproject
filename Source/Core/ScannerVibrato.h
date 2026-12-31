#pragma once

#include "Common.h"
#include "DelayLine.h"

namespace b3core
{

// Hammond scanner vibrato/chorus. A single ~6.8 Hz LFO modulates a short
// delay line. Vibrato positions output only the modulated signal; chorus
// positions blend it back with the dry signal (as the real scanner does).
class ScannerVibrato
{
public:
    enum class Mode
    {
        Off = 0,
        V1, V2, V3,
        C1, C2, C3
    };

    void prepare (double sampleRate) noexcept
    {
        mSampleRate = sampleRate;
        mDelay.reset();
        mLfoInc = 6.8 / sampleRate;
        applyMode();
    }

    void setMode (int mode) noexcept
    {
        const int m = std::clamp (mode, 0, 6);
        if (m == static_cast<int> (mMode)) return;
        mMode = static_cast<Mode> (m);
        applyMode();
    }

    void setEnabled (bool enabled) noexcept
    {
        mEnabled = enabled;
        applyMode();
    }

    float process (float x) noexcept
    {
        if (! mEnabled || mMode == Mode::Off) return x;

        mLfoPhase += mLfoInc;
        if (mLfoPhase >= 1.0) mLfoPhase -= 1.0;

        const float lfo = std::sin (6.28318530718f * static_cast<float> (mLfoPhase));
        const float delay = mBaseDelay + mDepth * lfo;
        const float wet = mDelay.process (x, delay);
        return mDry * x + mWet * wet;
    }

    void reset() noexcept { mDelay.reset(); mLfoPhase = 0.0; }

private:
    void applyMode() noexcept
    {
        if (! mEnabled || mMode == Mode::Off)
        {
            mDry = 1.0f; mWet = 0.0f; mDepth = 0.0f; mBaseDelay = 0.0f;
            return;
        }

        // Depth in milliseconds for V1..V3 / C1..C3.
        static constexpr std::array<float, 7> depthMs = {{
            0.0f, 0.18f, 0.42f, 0.75f, 0.18f, 0.42f, 0.75f
        }};
        const int idx = static_cast<int> (mMode);
        mDepth = depthMs[static_cast<size_t> (idx)] * 0.001f * static_cast<float> (mSampleRate);
        mBaseDelay = mDepth + 2.0f;

        if (idx <= 3) // Vibrato: fully wet
        {
            mDry = 0.0f;
            mWet = 1.0f;
        }
        else          // Chorus: dry + modulated signal
        {
            mDry = 0.55f;
            mWet = 0.45f;
        }
    }

    double mSampleRate = 48000.0;
    double mLfoPhase = 0.0;
    double mLfoInc = 6.8 / 48000.0;
    Mode mMode = Mode::Off;
    bool mEnabled = false;
    float mDepth = 0.0f, mBaseDelay = 0.0f, mDry = 1.0f, mWet = 0.0f;
    DelayLine<12> mDelay {};
};

} // namespace b3core
