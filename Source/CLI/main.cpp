// B3-Core offline renderer + DSP self-tests.
// Build: g++ -std=c++17 -O2 Source/Core/*.cpp Source/CLI/main.cpp -o b3core-cli

#include "B3Core.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace b3core;

namespace
{

int gFailures = 0;

void check (bool condition, const char* message)
{
    if (condition)
        std::cout << "  PASS  " << message << '\n';
    else
    {
        std::cout << "  FAIL  " << message << '\n';
        ++gFailures;
    }
}

void writeWav (const std::string& path, const std::vector<float>& left,
               const std::vector<float>& right, int sampleRate)
{
    const int frames = static_cast<int> (left.size());
    const int dataBytes = frames * 2 * 2; // stereo, 16-bit
    std::vector<uint8_t> file (44 + dataBytes, 0);

    auto put32 = [&] (size_t pos, uint32_t v)
    {
        file[pos]     = static_cast<uint8_t> (v);
        file[pos + 1] = static_cast<uint8_t> (v >> 8);
        file[pos + 2] = static_cast<uint8_t> (v >> 16);
        file[pos + 3] = static_cast<uint8_t> (v >> 24);
    };
    auto put16 = [&] (size_t pos, uint16_t v)
    {
        file[pos]     = static_cast<uint8_t> (v);
        file[pos + 1] = static_cast<uint8_t> (v >> 8);
    };

    std::memcpy (file.data(), "RIFF", 4);
    put32 (4, static_cast<uint32_t> (36 + dataBytes));
    std::memcpy (file.data() + 8, "WAVE", 4);
    std::memcpy (file.data() + 12, "fmt ", 4);
    put32 (16, 16);              // PCM chunk size
    put16 (20, 1);               // PCM
    put16 (22, 2);               // channels
    put32 (24, static_cast<uint32_t> (sampleRate));
    put32 (28, static_cast<uint32_t> (sampleRate * 4));
    put16 (32, 4);               // block align
    put16 (34, 16);              // bits per sample
    std::memcpy (file.data() + 36, "data", 4);
    put32 (40, static_cast<uint32_t> (dataBytes));

    for (int i = 0; i < frames; ++i)
    {
        auto toPcm = [] (float s)
        {
            s = std::clamp (s, -1.0f, 1.0f);
            return static_cast<uint16_t> (static_cast<int16_t> (s * 32767.0f));
        };
        put16 (static_cast<size_t> (44 + i * 4), toPcm (left[static_cast<size_t> (i)]));
        put16 (static_cast<size_t> (46 + i * 4), toPcm (right[static_cast<size_t> (i)]));
    }

    std::ofstream out (path, std::ios::binary);
    out.write (reinterpret_cast<const char*> (file.data()), static_cast<std::streamsize> (file.size()));
}

void runSelfTests()
{
    std::cout << "B3-Core DSP self-tests\n";

    // 1. Tonewheel table integrity.
    bool monotonic = true;
    for (size_t i = 1; i < kTonewheelHz.size(); ++i)
        if (kTonewheelHz[i] <= kTonewheelHz[i - 1]) monotonic = false;
    check (kTonewheelHz.size() == 91, "91 tonewheels present");
    check (monotonic, "tonewheel frequencies are strictly increasing");
    check (std::abs (authenticFrequency (46) - 440.0) < 0.01, "wheel 46 = A4 440 Hz");
    check (std::abs (equalTemperedFrequency (46) - 440.0) < 0.01, "equal-tempered A4 = 440 Hz");
    check (authenticFrequency (85) - equalTemperedFrequency (85) > 1.0,
           "authentic gear tuning deviates from 12-TET at high notes");

    // 2. Foldback.
    check (foldWheelIndex (91) == 91, "wheel 91 unchanged");
    check (foldWheelIndex (103) == 91, "wheel 103 folds to 91");
    check (foldWheelIndex (121) == 85, "wheel 121 folds twice to 85");
    check (foldWheelIndex (0) == 12, "wheel 0 folds up to 12");

    // 3. Render a chord: finite, audible, no runaway DC.
    Organ organ;
    organ.prepare (48000.0, 128);
    organ.params().set (drawbarParam (kUpper, 2), 1.0f); // 8'
    organ.params().set (drawbarParam (kUpper, 3), 0.6f); // 4'
    organ.params().set (drawbarParam (kUpper, 0), 0.5f); // 16'
    organ.params().set (static_cast<int> (GParam::Drive), 0.25f);
    organ.params().set (vibOnParam (kUpper), 1.0f);
    organ.params().set (vibSelectParam (kUpper), 4.0f / 6.0f); // C1
    organ.params().set (static_cast<int> (GParam::LeslieSpeed), 1.0f);
    organ.noteOn (1, 60, 100);
    organ.noteOn (1, 64, 100);
    organ.noteOn (1, 67, 100);

    std::vector<float> L (48000), R (48000);
    float* outs[2] = { L.data(), R.data() };
    for (int i = 0; i < 48000; i += 128) organ.process (outs, 128);

    float peak = 0.0f;
    bool finite = true;
    for (float s : L) { if (! std::isfinite (s)) finite = false; peak = std::max (peak, std::abs (s)); }
    check (finite, "all output samples are finite");
    check (peak > 0.01f, "output is audible (peak > 0.01)");
    check (peak < 1.5f, "output does not run away (peak < 1.5)");

    // 4. No zipper noise: sudden drawbar change while notes are held.
    float maxDelta = 0.0f;
    for (int i = 1; i < 48000; ++i)
    {
        if (i == 24000) organ.params().set (drawbarParam (kUpper, 2), 0.1f);
        maxDelta = std::max (maxDelta, std::abs (L[static_cast<size_t> (i)] - L[static_cast<size_t> (i - 1)]));
    }
    check (maxDelta < 0.25f, "parameter change produces no discontinuity/click");

    // 5. Leslie inertia.
    organ.params().set (static_cast<int> (GParam::LeslieSpeed), 2.0f);
    float* outs2[2] = { L.data(), R.data() };
    for (int i = 0; i < 9600; i += 128) organ.process (outs2, 128); // 0.2 s
    check (organ.hornRpm() > 5.0f && organ.drumRpm() > 1.0f, "rotors accelerate after speed change");
    check (organ.hornRpm() > organ.drumRpm(), "horn reaches target RPM faster than drum");

    // 6. MIDI mapping + manual routing.
    Organ midi;
    midi.prepare (44100.0, 128);
    midi.params().setCcMapping (73, drawbarParam (kLower, 4));
    const int changed = midi.controlChange (1, 73, 96);
    check (changed == drawbarParam (kLower, 4), "MIDI CC maps to the correct parameter");
    check (std::abs (midi.params().get (drawbarParam (kLower, 4)) - 96.0f / 127.0f) < 0.001f,
           "MIDI CC value applied to parameter");
    midi.noteOn (2, 60, 100);
    check (midi.activeNotes() == 1, "lower-manual note registers");
    midi.allNotesOff();
    check (midi.activeNotes() == 0, "all-notes-off clears voices");

    std::cout << (gFailures == 0 ? "All self-tests passed.\n" : "SELF-TEST FAILURES: ")
              << (gFailures == 0 ? "" : std::to_string (gFailures) + "\n");
}

void renderFile (const std::string& path, double seconds)
{
    constexpr int sampleRate = 44100;
    Organ organ;
    organ.prepare (sampleRate, 256);

    organ.params().set (drawbarParam (kUpper, 0), 1.0f);
    organ.params().set (drawbarParam (kUpper, 1), 1.0f);
    organ.params().set (drawbarParam (kUpper, 2), 1.0f);
    organ.params().set (drawbarParam (kUpper, 3), 0.5f);
    organ.params().set (drawbarParam (kLower, 2), 1.0f);
    organ.params().set (drawbarParam (kPedal, 0), 1.0f);
    organ.params().set (drawbarParam (kPedal, 2), 1.0f);
    organ.params().set (static_cast<int> (GParam::KeyClick), 0.6f);
    organ.params().set (static_cast<int> (GParam::Drive), 0.3f);
    organ.params().set (static_cast<int> (GParam::ReverbMix), 0.18f);
    organ.params().set (vibOnParam (kUpper), 1.0f);
    organ.params().set (vibSelectParam (kUpper), 5.0f / 6.0f); // C2
    organ.params().set (static_cast<int> (GParam::LeslieSpeed), 1.0f);

    organ.noteOn (1, 60, 100);
    organ.noteOn (1, 64, 100);
    organ.noteOn (1, 67, 100);
    organ.noteOn (2, 48, 100);
    organ.noteOn (3, 36, 100);

    const int frames = static_cast<int> (seconds * sampleRate);
    std::vector<float> L (static_cast<size_t> (frames)), R (static_cast<size_t> (frames));
    float* outs[2] = { L.data(), R.data() };

    for (int i = 0; i < frames; i += 256)
    {
        if (i == frames / 2) organ.params().set (static_cast<int> (GParam::LeslieSpeed), 2.0f);
        organ.process (outs, std::min (256, frames - i));
    }

    writeWav (path, L, R, sampleRate);
    std::cout << "Wrote " << path << " (" << seconds << " s @ " << sampleRate << " Hz)\n";
}

} // namespace

int main (int argc, char** argv)
{
    if (argc >= 3 && std::string (argv[1]) == "--render")
    {
        const double seconds = (argc >= 4) ? std::atof (argv[3]) : 3.0;
        renderFile (argv[2], seconds);
        return 0;
    }

    runSelfTests();
    return gFailures == 0 ? 0 : 1;
}
