#include "Organ.h"

namespace b3core
{

namespace
{
bool isContinuous (int index) noexcept
{
    if (index < 0 || index >= kNumParams) return false;
    if (index < kNumGlobalParams)
    {
        switch (static_cast<GParam> (index))
        {
            case GParam::MasterGain:
            case GParam::Expression:
            case GParam::Drive:
            case GParam::ReverbMix:
            case GParam::MicDistance:
            case GParam::StereoSpread:
            case GParam::Leakage:
            case GParam::KeyClick:
                return true;
            default:
                return false;
        }
    }
    // Per-manual drawbars are continuous; vibrato selector/on-off are not.
    const int local = (index - kNumGlobalParams) % kParamsPerManual;
    return local < kNumDrawbars;
}
} // namespace

Organ::Organ() noexcept
{
    for (int i = 0; i < kNumParams; ++i)
        mSmoothed[static_cast<size_t> (i)] = mParams.get (i);
}

void Organ::prepare (double sampleRate, int blockSize) noexcept
{
    mSampleRate = sampleRate;
    mBlockSize  = blockSize;

    const bool pureET = mParams.get (static_cast<int> (GParam::TuningMode)) > 0.5f;
    mWheels.prepare (sampleRate, pureET);
    mLastTuningMode = pureET;
    mLastSplitMode = mParams.get (static_cast<int> (GParam::SplitMode)) > 0.5f;

    for (auto& vib : mVibrato) vib.prepare (sampleRate);

    mDrive.setDrive (mParams.get (static_cast<int> (GParam::Drive)));

    mLeslie.prepare (sampleRate);
    mLeslie.setMicDistance (mParams.get (static_cast<int> (GParam::MicDistance)));
    mLeslie.setStereoSpread (mParams.get (static_cast<int> (GParam::StereoSpread)));
    mLeslie.setSpeed (1);

    mReverb.prepare (sampleRate);
    mReverb.setMix (mParams.get (static_cast<int> (GParam::ReverbMix)));

    // Fourth-order Linkwitz-Riley @ 800 Hz.
    mHigh1.set (Biquad::Type::HighPass, sampleRate, 800.0, 0.70710678118);
    mHigh2.set (Biquad::Type::HighPass, sampleRate, 800.0, 0.70710678118);
    mLow1.set  (Biquad::Type::LowPass,  sampleRate, 800.0, 0.70710678118);
    mLow2.set  (Biquad::Type::LowPass,  sampleRate, 800.0, 0.70710678118);

    mClickDecay = std::exp (-1.0 / (0.0035 * sampleRate));

    const bool slowDecay = mParams.get (static_cast<int> (GParam::PercussionDecay)) > 0.5f;
    mPercDecay = std::exp (-1.0 / ((slowDecay ? 0.400 : 0.150) * sampleRate));

    mSmoothCoeff = 1.0f - std::exp (-1.0 / (0.0015 * sampleRate));
    for (int i = 0; i < kNumParams; ++i)
        mSmoothed[static_cast<size_t> (i)] = mParams.get (i);
}

void Organ::reset() noexcept
{
    allNotesOff();
    mWheels.resetPhases();
    for (auto& vib : mVibrato) vib.reset();
    mHigh1.reset(); mHigh2.reset(); mLow1.reset(); mLow2.reset();
    mReverb.reset();
    mPercussion.active = false;
    mPercussion.env = 0.0f;
}

void Organ::smoothParameters() noexcept
{
    for (int i = 0; i < kNumParams; ++i)
    {
        if (! isContinuous (i)) continue;
        auto& s = mSmoothed[static_cast<size_t> (i)];
        s += mSmoothCoeff * (mParams.get (i) - s);
    }
}

int Organ::manualForChannel (int channel, int note) const noexcept
{
    int manual = 0;
    if (channel == 2)      manual = kLower;
    else if (channel == 3) manual = kPedal;
    else                   manual = kUpper; // channel 1, and any unassigned channel

    if (manual == kUpper && mLastSplitMode)
        return note < 60 ? kLower : kUpper;
    return manual;
}

void Organ::noteOn (int channel, int note, int velocity) noexcept
{
    if (note < 0 || note >= kMaxPitch) return;
    const int manual = manualForChannel (channel, note);
    const bool firstKey = (mTotalKeys == 0);

    mManuals[static_cast<size_t> (manual)].add (note, velocity);
    ++mTotalKeys;

    if (firstKey && mParams.get (static_cast<int> (GParam::PercussionOn)) > 0.5f)
        triggerPercussion (note);
}

void Organ::noteOff (int channel, int note) noexcept
{
    if (note < 0 || note >= kMaxPitch) return;
    const int manual = manualForChannel (channel, note);
    auto& m = mManuals[static_cast<size_t> (manual)];
    if (m.slotForNote[static_cast<size_t> (note)] < 0) return;
    m.remove (note);
    if (mTotalKeys > 0) --mTotalKeys;
}

void Organ::allNotesOff() noexcept
{
    for (auto& m : mManuals) m.clear();
    mTotalKeys = 0;
    mPercussion.active = false;
    mPercussion.env = 0.0f;
}

void Organ::triggerPercussion (int note) noexcept
{
    auto& p = mPercussion;
    const int harmonicSemitone = mParams.get (static_cast<int> (GParam::PercussionHarmonic)) > 0.5f ? 19 : 12;
    p.wheel = foldWheelIndex (note - 23 + harmonicSemitone);
    p.active = true;
    p.env = 1.0f;
    p.level = mParams.get (static_cast<int> (GParam::PercussionVolume)) > 0.5f ? 0.48f : 0.22f;
}

int Organ::controlChange (int channel, int cc, int value) noexcept
{
    (void) channel;
    value = std::clamp (value, 0, 127);

    // Half-moon style: sustain pedal acts as a momentary Leslie fast switch.
    if (cc == 64)
    {
        mSustain = value >= 64;
        return -1;
    }

    const int param = mParams.ccToParam (cc);
    if (param < 0) return -1;
    mParams.set (param, static_cast<float> (value) / 127.0f);
    return param;
}

float Organ::renderClicks (ManualState& manual) noexcept
{
    float sum = 0.0f;
    for (auto& c : manual.clicks)
    {
        if (! c.active) continue;
        const float n = manual.noise.next() * 2.0f - 1.0f;
        c.lp += 0.55f * (n - c.lp);
        sum += c.lp * c.env * c.amp;
        c.env *= mClickDecay;
        if (c.env < 0.001f) c.active = false;
    }
    return sum * mSmoothed[static_cast<size_t> (GParam::KeyClick)];
}

void Organ::process (float** outputs, int numFrames) noexcept
{
    if (outputs == nullptr || outputs[0] == nullptr || outputs[1] == nullptr) return;

    // Block-level discrete state.
    const bool pureET = mParams.get (static_cast<int> (GParam::TuningMode)) > 0.5f;
    if (pureET != mLastTuningMode)
    {
        mWheels.prepare (mSampleRate, pureET);
        mLastTuningMode = pureET;
    }
    mLastSplitMode = mParams.get (static_cast<int> (GParam::SplitMode)) > 0.5f;

    int speed = static_cast<int> (std::lround (mParams.get (static_cast<int> (GParam::LeslieSpeed)) * 2.0f));
    if (mSustain) speed = 2;
    mLeslie.setSpeed (speed);
    mLeslie.setMicDistance (mSmoothed[static_cast<size_t> (GParam::MicDistance)]);
    mLeslie.setStereoSpread (mSmoothed[static_cast<size_t> (GParam::StereoSpread)]);
    mReverb.setMix (mSmoothed[static_cast<size_t> (GParam::ReverbMix)]);

    const bool slowDecay = mParams.get (static_cast<int> (GParam::PercussionDecay)) > 0.5f;
    mPercDecay = std::exp (-1.0 / ((slowDecay ? 0.400 : 0.150) * mSampleRate));

    for (int m = 0; m < kNumManuals; ++m)
    {
        const int mode = static_cast<int> (std::lround (mParams.get (vibSelectParam (m)) * 6.0f));
        mVibrato[static_cast<size_t> (m)].setMode (mode);
        mVibrato[static_cast<size_t> (m)].setEnabled (mParams.get (vibOnParam (m)) > 0.5f);
    }

    float* outL = outputs[0];
    float* outR = outputs[1];

    for (int i = 0; i < numFrames; ++i)
    {
        smoothParameters();

        mWheels.setLeakage (mSmoothed[static_cast<size_t> (GParam::Leakage)]);
        mWheels.render();

        float buses[3] = { 0.0f, 0.0f, 0.0f };

        for (int m = 0; m < kNumManuals; ++m)
        {
            auto& manual = mManuals[static_cast<size_t> (m)];
            const float* db = &mSmoothed[static_cast<size_t> (kNumGlobalParams + m * kParamsPerManual)];

            float sum = 0.0f;
            for (int k = 0; k < manual.count; ++k)
            {
                const auto& n = manual.notes[static_cast<size_t> (k)];
                for (int b = 0; b < kNumDrawbars; ++b)
                {
                    // The real B-3 percussion circuit steals the 1' drawbar.
                    if (m < kNumManuals - 1 && mPercussion.active && b == 5) continue;
                    sum += db[b] * mWheels.wheel (n.wheel[static_cast<size_t> (b)]);
                }
            }

            sum += renderClicks (manual);

            if (m < kNumManuals - 1 && mPercussion.active)
                sum += mWheels.wheel (mPercussion.wheel) * mPercussion.env * mPercussion.level;

            buses[m] = mVibrato[static_cast<size_t> (m)].process (sum);
        }

        if (mPercussion.active)
        {
            mPercussion.env *= mPercDecay;
            if (mPercussion.env < 0.0001f) mPercussion.active = false;
        }

        float mono = buses[0] * 0.55f + buses[1] * 0.50f + buses[2] * 0.75f;

        mDrive.setDrive (mSmoothed[static_cast<size_t> (GParam::Drive)]);
        mono = mDrive.process (mono);

        const float hp = mHigh2.process (mHigh1.process (mono));
        const float lp = mLow2.process (mLow1.process (mono));

        float L = 0.0f, R = 0.0f;
        mLeslie.process (hp, lp, L, R);
        mReverb.process (L, R, L, R);

        const float master = mSmoothed[static_cast<size_t> (GParam::MasterGain)]
                           * mSmoothed[static_cast<size_t> (GParam::Expression)];

        outL[i] = L * master;
        outR[i] = R * master;
    }
}

} // namespace b3core
