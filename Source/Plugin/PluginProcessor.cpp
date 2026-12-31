#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cstring>

B3CoreProcessor::B3CoreProcessor()
    : juce::AudioProcessor (juce::AudioProcessor::BusesProperties()
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    for (int i = 0; i < b3core::kNumParams; ++i)
        mRawParams[static_cast<size_t> (i)] = apvts.getRawParameterValue (B3Param::idFor (i));

    syncCoreFromApvts();
}

juce::AudioProcessorValueTreeState::ParameterLayout B3CoreProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    b3core::ParameterBank defaults;

    for (int i = 0; i < b3core::kNumParams; ++i)
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { B3Param::idFor (i), 1 },
            B3Param::nameFor (i),
            0.0f, 1.0f,
            defaults.get (i)));

    return layout;
}

void B3CoreProcessor::syncCoreFromApvts() noexcept
{
    for (int i = 0; i < b3core::kNumParams; ++i)
    {
        if (auto* raw = mRawParams[static_cast<size_t> (i)])
            organ.params().set (i, raw->load());
    }
}

void B3CoreProcessor::syncApvtsFromCore (int coreIndex) noexcept
{
    // setValue() is explicitly safe to call from the audio thread (hosts may
    // call it during processBlock too); it avoids the host-notification path.
    if (auto* p = apvts.getParameter (B3Param::idFor (coreIndex)))
        p->setValue (organ.params().get (coreIndex));
}

void B3CoreProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    syncCoreFromApvts();
    organ.prepare (sampleRate, samplesPerBlock);
}

void B3CoreProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    syncCoreFromApvts();

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();

        if (msg.isController())
        {
            const int cc    = msg.getControllerNumber();
            const int value = msg.getControllerValue();

            if (isLearning())
            {
                const int param = learningParam();
                organ.params().setCcMapping (cc, param);
                mLastLearnedCC.store (cc);
                cancelMidiLearn();
                continue;
            }

            const int changed = organ.controlChange (msg.getChannel(), cc, value);
            if (changed >= 0) syncApvtsFromCore (changed);
        }
        else if (msg.isNoteOn())
        {
            organ.noteOn (msg.getChannel(), msg.getNoteNumber(), msg.getVelocity());
        }
        else if (msg.isNoteOff())
        {
            organ.noteOff (msg.getChannel(), msg.getNoteNumber());
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            organ.allNotesOff();
        }
    }
    midi.clear();

    if (buffer.getNumChannels() < 2) return;

    auto* const* channels = buffer.getArrayOfWritePointers();
    const int total = buffer.getNumSamples();

    // The core processes arbitrary block lengths; chunking keeps the pointer
    // arithmetic simple and matches the PRD's 128-sample buffer target.
    constexpr int chunk = 128;
    for (int offset = 0; offset < total; offset += chunk)
    {
        const int n = std::min (chunk, total - offset);
        float* outs[2] = { channels[0] + offset, channels[1] + offset };
        organ.process (outs, n);
    }
}

void B3CoreProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();

    juce::ValueTree map ("MIDIMAP");
    for (int cc = 0; cc < 128; ++cc)
    {
        const int param = organ.params().ccToParam (cc);
        if (param >= 0)
            map.setProperty ("cc" + juce::String (cc), param, nullptr);
    }
    state.addChild (map, -1, nullptr);
    state.setProperty ("preset", mPresetIndex, nullptr);

    const juce::String xml = state.toXmlString();
    const int bytes = static_cast<int> (xml.getNumBytesAsUTF8());
    destData.setSize (static_cast<size_t> (bytes) + 1);
    std::memcpy (destData.getData(), xml.toRawUTF8(), static_cast<size_t> (bytes) + 1);
}

void B3CoreProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0) return;

    const juce::String xml (static_cast<const char*> (data), static_cast<size_t> (sizeInBytes));
    if (auto doc = juce::XmlDocument::parse (xml))
    {
        const auto state = juce::ValueTree::fromXml (*doc);
        if (state.isValid())
        {
            apvts.replaceState (state);

            for (int cc = 0; cc < 128; ++cc) organ.params().clearCcMapping (cc);
            const auto map = state.getChildWithName ("MIDIMAP");
            if (map.isValid())
            {
                for (int i = 0; i < map.getNumProperties(); ++i)
                {
                    const juce::String name = map.getPropertyName (i).toString();
                    if (name.startsWith ("cc"))
                    {
                        const int cc = name.substring (2).getIntValue();
                        const int param = static_cast<int> (map.getProperty (map.getPropertyName (i)));
                        organ.params().setCcMapping (cc, param);
                    }
                }
            }

            mPresetIndex = static_cast<int> (state.getProperty ("preset", 0));
            syncCoreFromApvts();
        }
    }
}

juce::AudioProcessorEditor* B3CoreProcessor::createEditor()
{
    return new B3CoreEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new B3CoreProcessor();
}
