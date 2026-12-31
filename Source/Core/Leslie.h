#pragma once

#include "Common.h"
#include "DelayLine.h"

namespace b3core
{

// Leslie 122 simulation: two independently accelerating rotors (treble horn,
// bass drum), each producing amplitude modulation, Doppler pitch modulation
// and an angle-dependent low-pass filter. Mic distance controls the Doppler
// depth; stereo spread controls the relative horn/drum panning.
class Leslie
{
public:
    void prepare (double sampleRate) noexcept
    {
        mSampleRate = sampleRate;
        mHornDelay.reset();
        mDrumDelay.reset();
        updateModDepths();
    }

    void setSpeed (int speed) noexcept
    {
        mSpeed = std::clamp (speed, 0, 2); // 0 = stop, 1 = chorale, 2 = tremolo
    }

    void setMicDistance (float d) noexcept
    {
        mMic = clampf (d, 0.0f, 1.0f);
        updateModDepths();
    }

    void setStereoSpread (float s) noexcept { mSpread = clampf (s, 0.0f, 1.0f); }

    void process (float hornIn, float drumIn, float& outL, float& outR) noexcept
    {
        advanceRotor (mHorn, 342.0, 408.0, 0.12);
        advanceRotor (mDrum,  40.0, 336.0, 0.18);

        const float horn = processRotor (mHorn, mHornDelay, mHornLP, hornIn, 2500.0f, 700.0f);
        const float drum = processRotor (mDrum, mDrumDelay, mDrumLP, drumIn,  900.0f, 300.0f);

        const float panHorn = -0.5f * mSpread;
        const float panDrum =  0.5f * mSpread;
        outL = horn * (0.5f - panHorn * 0.5f) + drum * (0.5f - panDrum * 0.5f);
        outR = horn * (0.5f + panHorn * 0.5f) + drum * (0.5f + panDrum * 0.5f);
    }

    float hornAngle() const noexcept { return mHorn.angle; }
    float drumAngle() const noexcept { return mDrum.angle; }
    float hornRpm()   const noexcept { return mHorn.omega * 60.0f / 6.28318530718f; }
    float drumRpm()   const noexcept { return mDrum.omega * 60.0f / 6.28318530718f; }

private:
    struct Rotor
    {
        double angle = 0.0;
        double omega = 0.0;
    };

    void advanceRotor (Rotor& r, double slowRpm, double fastRpm, double tauSeconds) noexcept
    {
        double target = 0.0;
        if (mSpeed == 1) target = slowRpm;
        else if (mSpeed == 2) target = fastRpm;

        const double targetOmega = target * 6.28318530718 / 60.0;
        const double dt = 1.0 / mSampleRate;
        const double coeff = 1.0 - std::exp (-dt / tauSeconds);
        r.omega += (targetOmega - r.omega) * coeff;
        r.angle += r.omega * dt;
        if (r.angle > 6.28318530718) r.angle -= 6.28318530718;
    }

    void updateModDepths() noexcept
    {
        const float sr = static_cast<float> (mSampleRate);
        mBaseDelay = 0.0006f * sr;
        mModDepth = (0.00020f + 0.00110f * mMic) * sr;
    }

    template <size_t Order>
    float processRotor (Rotor& r, DelayLine<Order>& delay, OnePole& lp,
                        float input, float cutoffMax, float cutoffMin) noexcept
    {
        const float phase = static_cast<float> (r.angle);
        const float facing = std::max (0.0f, std::cos (phase));
        (void) facing;

        const float dopplerDelay = mBaseDelay + mModDepth * std::sin (phase);
        float y = delay.process (input, dopplerDelay);

        // Directional microphone + gentle amplitude modulation.
        y *= 0.65f + 0.35f * std::cos (phase);

        // Dynamic low-pass: darker when the rotor points away from the mic.
        lp.setCutoff (cutoffMin + (cutoffMax - cutoffMin) * facing, mSampleRate);
        y = lp.process (y);

        return y;
    }

    double mSampleRate = 48000.0;
    int mSpeed = 1;
    float mMic = 0.35f, mSpread = 0.70f;
    float mBaseDelay = 0.0f, mModDepth = 0.0f;
    Rotor mHorn {}, mDrum {};
    DelayLine<13> mHornDelay {}, mDrumDelay {};
    OnePole mHornLP {}, mDrumLP {};
};

} // namespace b3core
