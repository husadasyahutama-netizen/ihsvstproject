#pragma once

#include "Common.h"

namespace b3core
{

// Power-of-two ring buffer with fractional (linearly interpolated) read.
// Fixed capacity -> no allocation on the audio thread.
template <size_t Order = 14>
class DelayLine
{
public:
    static constexpr size_t capacity = size_t (1) << Order;
    static constexpr size_t mask = capacity - 1;

    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        w = 0;
    }

    void push (float x) noexcept
    {
        buffer[w] = x;
        w = (w + 1) & mask;
    }

    // Reads `delay` samples ago (0 = most recently written sample).
    float read (float delay) const noexcept
    {
        delay = clampf (delay, 0.0f, static_cast<float> (capacity - 2));
        const float pos = static_cast<float> (w) - 1.0f - delay;
        const float wrapped = pos - std::floor (pos / static_cast<float> (capacity)) * static_cast<float> (capacity);
        const auto i0 = static_cast<size_t> (wrapped);
        const float f = wrapped - static_cast<float> (i0);
        return lerpf (buffer[i0], buffer[(i0 + 1) & mask], f);
    }

    float process (float x, float delay) noexcept
    {
        push (x);
        return read (delay);
    }

private:
    std::array<float, capacity> buffer {};
    size_t w = 0;
};

} // namespace b3core
