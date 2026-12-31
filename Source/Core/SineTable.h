#pragma once

#include "Common.h"

namespace b3core
{

// Shared 4096-point sine wavetable with linear interpolation. One lookup per
// oscillator per sample keeps 91 free-running wheels extremely cheap.
class SineTable
{
public:
    SineTable() noexcept
    {
        for (size_t i = 0; i < size; ++i)
            table[i] = std::sin (6.28318530717958647692 * static_cast<double> (i) / size);
    }

    // phase01 must already be in [0, 1). Callers keep their phase wrapped, so
    // no floor() is needed in the hot path.
    float sin01 (double phase01) const noexcept
    {
        const double pos = phase01 * size;
        const auto i0 = static_cast<size_t> (pos);
        const float f  = static_cast<float> (pos - static_cast<double> (i0));
        const float a  = table[i0];
        const float b  = table[(i0 + 1) & (size - 1)];
        return lerpf (a, b, f);
    }

private:
    static constexpr size_t size = 4096;
    std::array<float, size> table {};
};

inline const SineTable& sharedSineTable() noexcept
{
    static const SineTable instance;
    return instance;
}

} // namespace b3core
