#pragma once

#include "Common.h"

namespace b3core
{

// Small Schroeder reverb (parallel combs -> series allpasses). No external
// impulse responses, so the plugin stays sample-free and tiny.
class Reverb
{
public:
    void prepare (double sampleRate) noexcept
    {
        const double scale = sampleRate / 44100.0;
        const double combTimes[4] = { 0.0297, 0.0371, 0.0411, 0.0437 };
        const double allTimes[2]  = { 0.0050, 0.0117 };

        for (int c = 0; c < 4; ++c)
        {
            const int d = static_cast<int> (combTimes[c] * scale * sampleRate);
            mCombL[c].setDelay (d, 0.78f);
            mCombR[c].setDelay (d + 13, 0.78f);
        }
        for (int a = 0; a < 2; ++a)
        {
            mAllL[a].setDelay (static_cast<int> (allTimes[a] * scale * sampleRate), 0.5f);
            mAllR[a].setDelay (static_cast<int> (allTimes[a] * scale * sampleRate) + 7, 0.5f);
        }
        reset();
    }

    void setMix (float mix) noexcept { mMix = clampf (mix, 0.0f, 1.0f); }

    void reset() noexcept
    {
        for (int c = 0; c < 4; ++c) { mCombL[c].reset(); mCombR[c].reset(); }
        for (int a = 0; a < 2; ++a) { mAllL[a].reset(); mAllR[a].reset(); }
    }

    void process (float inL, float inR, float& outL, float& outR) noexcept
    {
        float wetL = 0.0f, wetR = 0.0f;
        for (int c = 0; c < 4; ++c)
        {
            wetL += mCombL[c].process (inL);
            wetR += mCombR[c].process (inR);
        }
        wetL *= 0.25f;
        wetR *= 0.25f;

        for (int a = 0; a < 2; ++a)
        {
            wetL = mAllL[a].process (wetL);
            wetR = mAllR[a].process (wetR);
        }

        const float w = mMix * 0.9f;
        outL = inL * (1.0f - w) + wetL * w;
        outR = inR * (1.0f - w) + wetR * w;
    }

private:
    template <size_t Capacity>
    struct Comb
    {
        std::array<float, Capacity> buf {};
        size_t idx = 0, delay = 1;
        float feedback = 0.0f;

        void setDelay (size_t d, float fb) noexcept
        {
            delay = std::min (d, Capacity - 1);
            feedback = fb;
        }
        void reset() noexcept { buf.fill (0.0f); idx = 0; }
        float process (float x) noexcept
        {
            const size_t read = (idx + Capacity - delay) % Capacity;
            const float y = buf[read];
            buf[idx] = x + feedback * y;
            idx = (idx + 1) % Capacity;
            return y;
        }
    };

    template <size_t Capacity>
    struct AllPass
    {
        std::array<float, Capacity> buf {};
        size_t idx = 0, delay = 1;
        float coeff = 0.5f;

        void setDelay (size_t d, float a) noexcept
        {
            delay = std::min (d, Capacity - 1);
            coeff = a;
        }
        void reset() noexcept { buf.fill (0.0f); idx = 0; }
        float process (float x) noexcept
        {
            const size_t read = (idx + Capacity - delay) % Capacity;
            const float q = buf[read];
            const float y = -coeff * x + q;
            buf[idx] = x + coeff * y;
            idx = (idx + 1) % Capacity;
            return y;
        }
    };

    static constexpr size_t kCombCapacity  = 16384;
    static constexpr size_t kAllCapacity   = 2048;

    std::array<Comb<kCombCapacity>, 4> mCombL {}, mCombR {};
    std::array<AllPass<kAllCapacity>, 2> mAllL {}, mAllR {};
    float mMix = 0.12f;
};

} // namespace b3core
