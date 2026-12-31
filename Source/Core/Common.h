#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace b3core
{

constexpr int kNumTonewheels = 91;
constexpr int kNumDrawbars   = 9;
constexpr int kNumManuals    = 3; // 0 = upper, 1 = lower, 2 = pedal
constexpr int kUpper = 0, kLower = 1, kPedal = 2;
constexpr int kMaxPitch = 128;

inline float clampf (float v, float lo, float hi) noexcept
{
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float lerpf (float a, float b, float t) noexcept
{
    return a + t * (b - a);
}

inline float dbToGain (float db) noexcept
{
    return std::pow (10.0f, db * 0.05f);
}

// Fast tanh approximation, accurate enough for audio soft-clipping.
inline float fastTanh (float x) noexcept
{
    if (x < -3.0f) return -1.0f;
    if (x >  3.0f) return  1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Deterministic, allocation-free noise source (LCG).
class NoiseSource
{
public:
    explicit NoiseSource (uint32_t seed = 0x1234abcdU) noexcept : state (seed) {}

    float next() noexcept
    {
        state = state * 1664525U + 1013904223U;
        return static_cast<float> (static_cast<int32_t> (state >> 9)) * (1.0f / 4194304.0f);
    }

private:
    uint32_t state;
};

// One-pole low-pass, useful for dynamic filters.
class OnePole
{
public:
    void reset() noexcept { z = 0.0f; }

    void setCutoff (float cutoffHz, double sampleRate) noexcept
    {
        const float x = std::exp (-6.28318530718f * cutoffHz / static_cast<float> (sampleRate));
        a = clampf (1.0f - x, 0.0f, 1.0f);
    }

    float process (float x) noexcept
    {
        z += a * (x - z);
        return z;
    }

private:
    float a = 0.5f, z = 0.0f;
};

} // namespace b3core
