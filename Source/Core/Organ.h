#pragma once

#include "Common.h"
#include "Biquad.h"
#include "DelayLine.h"
#include "Leslie.h"
#include "Overdrive.h"
#include "ParameterBank.h"
#include "Reverb.h"
#include "ScannerVibrato.h"
#include "TonewheelEngine.h"

namespace b3core
{

// Top-level instrument. Owns the tonewheel engine, three manuals, the B-3
// articulation circuits and the Leslie/preamp chain. Everything is
// pre-allocated; processBlock performs no memory allocation and no locking.
class Organ
{
public:
    Organ() noexcept;

    void prepare (double sampleRate, int blockSize) noexcept;
    void reset() noexcept;

    // Stereo output (outputs[0], outputs[1]).
    void process (float** outputs, int numFrames) noexcept;

    // MIDI: channel is 1-based (1 = upper, 2 = lower, 3 = pedal).
    void noteOn  (int channel, int note, int velocity) noexcept;
    void noteOff (int channel, int note) noexcept;
    void allNotesOff() noexcept;

    // Applies the CC -> parameter mapping. Returns the changed parameter index
    // or -1 when the CC was unassigned (or was the momentary sustain pedal).
    int controlChange (int channel, int cc, int value) noexcept;

    ParameterBank&       params() noexcept       { return mParams; }
    const ParameterBank& params() const noexcept { return mParams; }

    float hornAngle() const noexcept { return mLeslie.hornAngle(); }
    float drumAngle() const noexcept { return mLeslie.drumAngle(); }
    float hornRpm()   const noexcept { return mLeslie.hornRpm();   }
    float drumRpm()   const noexcept { return mLeslie.drumRpm();   }
    bool  isSustainHeld() const noexcept { return mSustain; }
    int   activeNotes() const noexcept { return mTotalKeys; }

private:
    struct ActiveNote
    {
        int note = 0;
        std::array<int, kNumDrawbars> wheel {}; // precomputed + folded
    };

    struct ManualState
    {
        std::array<ActiveNote, kMaxPitch> notes {};
        std::array<int, kMaxPitch> slotForNote {};
        int count = 0;

        struct Click
        {
            bool  active = false;
            float env = 0.0f;
            float amp = 0.0f;
            float lp  = 0.0f;
        };
        std::array<Click, 24> clicks {};
        int nextClick = 0;
        NoiseSource noise;

        ManualState() noexcept { slotForNote.fill (-1); }

        void add (int note, int velocity) noexcept
        {
            if (slotForNote[static_cast<size_t> (note)] >= 0 || count >= kMaxPitch) return;
            ActiveNote n;
            n.note = note;
            const int base = note - 23;
            for (int b = 0; b < kNumDrawbars; ++b)
                n.wheel[static_cast<size_t> (b)] = foldWheelIndex (base + kDrawbarSemitones[static_cast<size_t> (b)]);
            notes[static_cast<size_t> (count)] = n;
            slotForNote[static_cast<size_t> (note)] = count;
            ++count;
            triggerClick (velocity);
        }

        void remove (int note) noexcept
        {
            const int slot = slotForNote[static_cast<size_t> (note)];
            if (slot < 0) return;
            triggerClick (64);

            const int last = count - 1;
            if (slot != last)
            {
                notes[static_cast<size_t> (slot)] = notes[static_cast<size_t> (last)];
                slotForNote[static_cast<size_t> (notes[static_cast<size_t> (slot)].note)] = slot;
            }
            slotForNote[static_cast<size_t> (note)] = -1;
            --count;
        }

        void clear() noexcept
        {
            count = 0;
            slotForNote.fill (-1);
            for (auto& c : clicks) c.active = false;
        }

        void triggerClick (int velocity) noexcept
        {
            auto& c = clicks[static_cast<size_t> (nextClick)];
            nextClick = (nextClick + 1) % static_cast<int> (clicks.size());
            c.active = true;
            c.env = 1.0f;
            c.amp = 0.18f + 0.22f * (velocity / 127.0f) + 0.12f * noise.next();
            c.lp = 0.0f;
        }
    };

    struct PercussionState
    {
        bool  active = false;
        float env = 0.0f;
        float level = 0.0f;
        int   wheel = 1;
    };

    int manualForChannel (int channel, int note) const noexcept;
    void smoothParameters() noexcept;
    float renderClicks (ManualState& manual) noexcept;
    void triggerPercussion (int note) noexcept;

    ParameterBank mParams;

    double mSampleRate = 48000.0;
    int mBlockSize = 128;
    int mTotalKeys = 0;
    bool mSustain = false;
    bool mLastTuningMode = false;
    bool mLastSplitMode = false;

    TonewheelEngine mWheels;
    std::array<ManualState, kNumManuals> mManuals;
    std::array<ScannerVibrato, kNumManuals> mVibrato;
    TubeDrive mDrive;
    Leslie mLeslie;
    Reverb mReverb;

    Biquad mHigh1, mHigh2, mLow1, mLow2; // 800 Hz Linkwitz-Riley crossover

    PercussionState mPercussion;
    std::array<float, kNumParams> mSmoothed {};
    float mClickDecay = 0.99f;
    float mPercDecay = 0.99f;
    float mSmoothCoeff = 0.1f;
};

} // namespace b3core
