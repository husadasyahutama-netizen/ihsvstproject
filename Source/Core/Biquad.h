#pragma once

#include "Common.h"

namespace b3core
{

// RBJ biquad with low-pass / high-pass coefficient generation. Used for the
// 800 Hz Leslie crossover (two cascaded sections per band = 4th-order
// Linkwitz-Riley, giving an in-phase summed response).
class Biquad
{
public:
    enum class Type { LowPass, HighPass };

    void reset() noexcept { z1 = z2 = 0.0f; }

    void set (Type type, double sampleRate, double cutoffHz, double q = 0.7071067811865476) noexcept
    {
        cutoffHz = std::clamp (cutoffHz, 20.0, sampleRate * 0.45);
        const double w0 = 6.283185307179586 * cutoffHz / sampleRate;
        const double cs = std::cos (w0);
        const double sn = std::sin (w0);
        const double alpha = sn / (2.0 * q);

        double b0, b1, b2, a0, a1, a2;
        if (type == Type::LowPass)
        {
            b0 = (1.0 - cs) * 0.5;
            b1 = 1.0 - cs;
            b2 = (1.0 - cs) * 0.5;
        }
        else
        {
            b0 = (1.0 + cs) * 0.5;
            b1 = -(1.0 + cs);
            b2 = (1.0 + cs) * 0.5;
        }
        a0 = 1.0 + alpha;
        a1 = -2.0 * cs;
        a2 = 1.0 - alpha;

        B0 = static_cast<float> (b0 / a0);
        B1 = static_cast<float> (b1 / a0);
        B2 = static_cast<float> (b2 / a0);
        A1 = static_cast<float> (a1 / a0);
        A2 = static_cast<float> (a2 / a0);
    }

    float process (float x) noexcept
    {
        const float y = B0 * x + z1;
        z1 = B1 * x - A1 * y + z2;
        z2 = B2 * x - A2 * y;
        return y;
    }

private:
    float B0 = 1.0f, B1 = 0.0f, B2 = 0.0f, A1 = 0.0f, A2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

} // namespace b3core
