#pragma once

#include "Common.h"

namespace b3core
{

// The 91 Hammond tonewheel frequencies, derived from the original gear train
// (1200 RPM drive shaft -> gear ratios -> wheels with 2/4/8/16/32/64/128/192
// teeth). Only the "A" wheels are exactly equal-tempered; the rest deviate by
// up to ~50 cents, which is a large part of the B-3 sound.
//
// Source: Hammond tonewheel specification (goodeveca.net/RotorOrgan/ToneWheelSpec.html)
// wheel 1  = C1  = 32.692 Hz
// wheel 46 = A4  = 440.000 Hz
// wheel 91 = F#9 = 5924.571 Hz
inline constexpr std::array<double, kNumTonewheels> kTonewheelHz = {{
     32.692,     34.634,     36.712,     38.889,     41.200,     43.636,     46.250,
     49.000,     51.892,     55.000,     58.261,     61.714,     65.385,     69.268,
     73.425,     77.778,     82.400,     87.273,     92.500,     98.000,    103.784,
    110.000,    116.522,    123.429,    130.769,    138.537,    146.849,    155.556,
    164.800,    174.545,    185.000,    196.000,    207.568,    220.000,    233.043,
    246.857,    261.538,    277.073,    293.699,    311.111,    329.600,    349.091,
    370.000,    392.000,    415.135,    440.000,    466.087,    493.714,    523.077,
    554.146,    587.397,    622.222,    659.200,    698.182,    740.000,    784.000,
    830.270,    880.000,    932.174,    987.429,   1046.154,   1108.293,   1174.795,
   1244.444,   1318.400,   1396.364,   1480.000,   1568.000,   1660.541,   1760.000,
   1864.348,   1974.857,   2092.308,   2216.585,   2349.589,   2488.889,   2636.800,
   2792.727,   2960.000,   3136.000,   3321.081,   3520.000,   3728.696,   3949.714,
   4189.091,   4440.000,   4704.000,   4981.622,   5280.000,   5593.043,   5924.571
}};

// Gear ratios driving each semitone (C..B). Kept for reference / authentic
// modulation sources (e.g. the 6.8 Hz scanner is derived from these gears).
inline constexpr std::array<double, 12> kGearRatio = {{
    85.0 / 104.0, 71.0 / 82.0,  67.0 / 73.0,  35.0 / 36.0,
    69.0 / 67.0,  12.0 / 11.0,  37.0 / 32.0,  49.0 / 40.0,
    48.0 / 37.0,  11.0 / 8.0,   67.0 / 46.0,  54.0 / 35.0
}};

// Wheel 1 is C1 (MIDI note 24). Therefore MIDI note = wheel + 23.
constexpr int kLowestMidiNote = 24;

inline int wheelToMidiNote (int wheel1Based) noexcept
{
    return wheel1Based + kLowestMidiNote - 1;
}

inline double authenticFrequency (int wheel1Based) noexcept
{
    if (wheel1Based < 1) wheel1Based = 1;
    if (wheel1Based > kNumTonewheels) wheel1Based = kNumTonewheels;
    return kTonewheelHz[static_cast<size_t> (wheel1Based - 1)];
}

inline double equalTemperedFrequency (int wheel1Based) noexcept
{
    const int midi = wheelToMidiNote (wheel1Based);
    return 440.0 * std::pow (2.0, static_cast<double> (midi - 69) / 12.0);
}

// Fold a wheel index back into the 1..91 range (B-3 high-note foldback).
// Returns 0 when the folded pitch is below the first wheel.
inline int foldWheelIndex (int wheel1Based) noexcept
{
    while (wheel1Based > kNumTonewheels) wheel1Based -= 12;
    while (wheel1Based < 1)            wheel1Based += 12;
    return wheel1Based;
}

// Footages of the nine drawbars in semitone offsets from the played key, plus
// their conventional colour labels.
inline constexpr std::array<int, kNumDrawbars> kDrawbarSemitones = {{
    -12, 7, 0, 12, 24, 36, 19, 28, 31
}};

inline constexpr std::array<const char*, kNumDrawbars> kDrawbarFootages = {{
    "16'", "5 1/3'", "8'", "4'", "2'", "1'", "2 2/3'", "1 3/5'", "1 1/3'"
}};

inline constexpr std::array<int, kNumDrawbars> kDrawbarColours = {{
    1, 1, 2, 2, 2, 2, 0, 0, 0 // 0 = black, 1 = brown, 2 = white
}};

} // namespace b3core
