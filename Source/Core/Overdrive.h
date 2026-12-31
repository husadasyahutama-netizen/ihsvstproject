#pragma once

#include "Common.h"

namespace b3core
{

// Asymmetric tube-style soft clipping. The DC offset introduced by the
// asymmetric curve is subtracted so the effect stays centred.
class TubeDrive
{
public:
    void setDrive (float amount) noexcept { mDrive = clampf (amount, 0.0f, 1.0f); }

    float process (float x) noexcept
    {
        if (mDrive <= 0.001f) return x;

        const float k = 1.0f + mDrive * 24.0f;
        const float bias = mDrive * 0.28f;
        const float y = fastTanh (k * (x + bias)) - fastTanh (k * bias);
        const float norm = fastTanh (k * (1.0f + bias)) - fastTanh (k * bias);
        return y / std::max (0.5f, norm);
    }

private:
    float mDrive = 0.0f;
};

} // namespace b3core
