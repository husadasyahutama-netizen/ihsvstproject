#pragma once

#include "ParameterBank.h"

#include <initializer_list>
#include <string>
#include <vector>

namespace b3core
{

struct Preset
{
    std::string name;
    std::string category;
    std::array<float, kNumParams> values {};
};

inline std::vector<Preset> factoryPresets()
{
    ParameterBank defaults;
    std::vector<Preset> presets;

    auto add = [&] (const char* name, const char* category, auto configure)
    {
        Preset p;
        p.name = name;
        p.category = category;
        for (int i = 0; i < kNumParams; ++i)
            p.values[static_cast<size_t> (i)] = defaults.get (i);

        auto set = [&] (int index, float value) { p.values[static_cast<size_t> (index)] = value; };
        auto bars = [&] (int manual, std::initializer_list<int> values)
        {
            int bar = 0;
            for (int v : values)
            {
                if (bar >= kNumDrawbars) break;
                set (drawbarParam (manual, bar++), static_cast<float> (v) / 8.0f);
            }
        };
        configure (set, bars);
        presets.push_back (p);
    };

    const auto g = [] (GParam p) { return static_cast<int> (p); };

    add ("Jazz - Clean C3", "Jazz", [&] (auto set, auto bars)
    {
        bars (kUpper, { 8, 8, 8, 0, 0, 0, 0, 0, 0 });
        bars (kLower, { 6, 0, 8, 0, 0, 0, 0, 0, 0 });
        set (g (GParam::Drive), 0.10f);
        set (g (GParam::ReverbMix), 0.10f);
        set (vibOnParam (kUpper), 1.0f);
        set (vibSelectParam (kUpper), 4.0f / 6.0f); // C1
        set (g (GParam::LeslieSpeed), 0.5f);        // chorale
    });

    add ("Gospel - Full Drawbars", "Gospel", [&] (auto set, auto bars)
    {
        bars (kUpper, { 8, 8, 8, 8, 8, 8, 8, 8, 8 });
        bars (kLower, { 8, 0, 8, 8, 0, 0, 0, 0, 0 });
        set (g (GParam::Drive), 0.30f);
        set (g (GParam::LeslieSpeed), 1.0f);        // tremolo
        set (g (GParam::PercussionOn), 1.0f);
        set (g (GParam::PercussionVolume), 1.0f);
        set (g (GParam::KeyClick), 0.55f);
    });

    add ("Rock - Growler", "Rock", [&] (auto set, auto bars)
    {
        bars (kUpper, { 8, 8, 8, 8, 0, 0, 8, 0, 0 });
        bars (kLower, { 8, 0, 8, 0, 0, 0, 0, 0, 0 });
        set (g (GParam::Drive), 0.72f);
        set (g (GParam::ReverbMix), 0.08f);
        set (g (GParam::LeslieSpeed), 1.0f);
        set (g (GParam::KeyClick), 0.70f);
    });

    add ("Ballad - Soft Chorus", "Ballad", [&] (auto set, auto bars)
    {
        bars (kUpper, { 6, 6, 8, 4, 0, 0, 2, 0, 0 });
        bars (kLower, { 6, 0, 8, 0, 0, 0, 0, 0, 0 });
        set (g (GParam::Drive), 0.08f);
        set (g (GParam::ReverbMix), 0.32f);
        set (g (GParam::MicDistance), 0.55f);
        set (vibOnParam (kUpper), 1.0f);
        set (vibSelectParam (kUpper), 5.0f / 6.0f); // C2
        set (g (GParam::LeslieSpeed), 0.5f);
    });

    add ("Percussive - 3rd Fast", "Percussive", [&] (auto set, auto bars)
    {
        bars (kUpper, { 8, 0, 8, 0, 0, 0, 0, 0, 0 });
        set (g (GParam::PercussionOn), 1.0f);
        set (g (GParam::PercussionHarmonic), 1.0f); // 3rd (2 2/3')
        set (g (GParam::PercussionDecay), 0.0f);    // fast
        set (g (GParam::PercussionVolume), 1.0f);
        set (g (GParam::Drive), 0.18f);
        set (g (GParam::ReverbMix), 0.15f);
    });

    add ("Pad - Deep Chorus", "Pad", [&] (auto set, auto bars)
    {
        bars (kUpper, { 8, 8, 8, 0, 0, 0, 8, 0, 8 });
        bars (kLower, { 8, 8, 8, 0, 0, 0, 0, 0, 0 });
        set (g (GParam::Drive), 0.05f);
        set (g (GParam::ReverbMix), 0.45f);
        set (vibOnParam (kUpper), 1.0f);
        set (vibSelectParam (kUpper), 1.0f);        // C3
        set (vibOnParam (kLower), 1.0f);
        set (vibSelectParam (kLower), 5.0f / 6.0f);
        set (g (GParam::LeslieSpeed), 0.5f);
    });

    return presets;
}

} // namespace b3core
