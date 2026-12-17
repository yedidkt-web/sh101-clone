#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FactoryPresets.h"

#include <cmath>

namespace
{
    constexpr float kBendRangeSemitones[] = { 2.0f, 3.0f, 4.0f, 5.0f, 7.0f, 12.0f };
    constexpr double kBeatsPerStep[] = { 1.0, 0.5, 0.25, 1.0 / 3.0, 1.0 / 6.0 };

    inline float valueOr (const std::atomic<float>* p, float fallback) noexcept
    {
        return p != nullptr ? p->load (std::memory_order_relaxed) : fallback;
    }
}

SH101CloneAudioProcessor::SH101CloneAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SH101Clone", createParameterLayout())
{
    cacheParameterPointers();
}

SH101CloneAudioProcessor::~SH101CloneAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout SH101CloneAudioProcessor::createParameterLayout()
{
    return createSH101ParameterLayout();
}

void SH101CloneAudioProcessor::cacheParameterPointers()
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id); };

    cached.vcoRange       = get (ParamIDs::vcoRange);
    cached.vcoTune        = get (ParamIDs::vcoTune);
    cached.vcoPulseWidth  = get (ParamIDs::vcoPulseWidth);
    cached.pwmMode        = get (ParamIDs::pwmMode);
    cached.subMode        = get (ParamIDs::subMode);
    cached.drift          = get (ParamIDs::drift);
    cached.noiseColor     = get (ParamIDs::noiseColor);
    cached.mixPulse       = get (ParamIDs::mixPulse);
    cached.mixSaw         = get (ParamIDs::mixSaw);
    cached.mixSub         = get (ParamIDs::mixSub);
    cached.mixNoise       = get (ParamIDs::mixNoise);
    cached.filterCutoff   = get (ParamIDs::filterCutoff);
    cached.filterRes      = get (ParamIDs::filterRes);
    cached.filterEnvAmt   = get (ParamIDs::filterEnvAmt);
    cached.filterLfoAmt   = get (ParamIDs::filterLfoAmt);
    cached.filterKeyTrack = get (ParamIDs::filterKeyTrack);
    cached.filterDrive    = get (ParamIDs::filterDrive);
    cached.filterBassComp = get (ParamIDs::filterBassComp);
    cached.envAttack      = get (ParamIDs::envAttack);
    cached.envDecay       = get (ParamIDs::envDecay);
    cached.envSustain     = get (ParamIDs::envSustain);
    cached.envRelease     = get (ParamIDs::envRelease);
    cached.vcaMode        = get (ParamIDs::vcaMode);
    cached.lfoRate        = get (ParamIDs::lfoRate);
    cached.lfoWave        = get (ParamIDs::lfoWave);
    cached.lfoPitch       = get (ParamIDs::lfoPitch);
    cached.lfoFilter      = get (ParamIDs::lfoFilter);
    cached.glideTime      = get (ParamIDs::glideTime);
    cached.monoMode       = get (ParamIDs::monoMode);
    cached.bendRange      = get (ParamIDs::bendRange);
    cached.masterVolume   = get (ParamIDs::masterVolume);
    cached.arpOn          = get (ParamIDs::arpOn);
    cached.arpMode        = get (ParamIDs::arpMode);
    cached.arpRate        = get (ParamIDs::arpRate);
    cached.arpOctaves     = get (ParamIDs::arpOctaves);
    cached.arpGate        = get (ParamIDs::arpGate);
}

sh101::SynthParams SH101CloneAudioProcessor::readParameters() const noexcept
{
    auto value = [] (const std::atomic<float>* p) noexcept { return p != nullptr ? p->load (std::memory_order_relaxed) : 0.0f; };

    sh101::SynthParams s;
    // Choice parameters are stored as indices; selecting the real value with
    // load() avoids the 0..1 normalisation of operator*.
    const float rangeIndex = value (cached.vcoRange);
    s.rangeOctaves = juce::jlimit (0.0f, 3.0f, rangeIndex) - 1.0f; // 16', 8', 4', 2'
    s.tuneCents = value (cached.vcoTune);
    s.pulseWidthPwm = value (cached.vcoPulseWidth);
    s.pwmMode = static_cast<int> (std::lround (value (cached.pwmMode)));
    s.subMode = static_cast<int> (std::lround (value (cached.subMode)));
    s.drift = value (cached.drift);
    s.noiseColor = value (cached.noiseColor);

    s.pulseLevel = value (cached.mixPulse);
    s.sawLevel = value (cached.mixSaw);
    s.subLevel = value (cached.mixSub);
    s.noiseLevel = value (cached.mixNoise);

    s.cutoffHz = value (cached.filterCutoff);
    s.resonance = value (cached.filterRes);
    s.filterEnvAmt = value (cached.filterEnvAmt);
    s.filterLfoAmt = value (cached.filterLfoAmt);
    s.keyTrack = value (cached.filterKeyTrack);
    s.filterDrive = value (cached.filterDrive);
    s.bassComp = value (cached.filterBassComp);

    s.attackSeconds = value (cached.envAttack);
    s.decaySeconds = value (cached.envDecay);
    s.sustain = value (cached.envSustain);
    s.releaseSeconds = value (cached.envRelease);
    s.vcaMode = static_cast<int> (std::lround (value (cached.vcaMode)));

    s.lfoRateHz = value (cached.lfoRate);
    s.lfoWave = static_cast<int> (std::lround (value (cached.lfoWave)));
    s.lfoPitchDepth = value (cached.lfoPitch);
    s.lfoFilterDepth = value (cached.lfoFilter);

    s.glideSeconds = value (cached.glideTime);
    s.monoMode = static_cast<int> (std::lround (value (cached.monoMode)));
    const int bendIndex = juce::jlimit (0, 5, static_cast<int> (std::lround (value (cached.bendRange))));
    s.bendSemitones = kBendRangeSemitones[bendIndex];
    s.masterGainDb = value (cached.masterVolume);
    return s;
}

void SH101CloneAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Keep getSampleRate()/getBlockSize() valid even for simple hosts and
    // offline callers that do not call setRateAndBufferSizeDetails themselves.
    setRateAndBufferSizeDetails (sampleRate, samplesPerBlock);
    const int block = juce::jmax (32, samplesPerBlock);
    engine.prepare (sampleRate, block);
    monoBuffer.setSize (1, block, false, true, true);
    scopeBuffer.clear();
    outputMeter.store (0.0f, std::memory_order_relaxed);

    clearHeldNotes();
    arpCursor = 0;
    arpActiveNote = -1;
    arpNextStepCountdown = 0.0;
    arpGateCountdown = 0.0;
    arpLastStepSamples = 0;
    arpWasEnabled = false;

    setLatencySamples (engine.getLatencySamples());
}

void SH101CloneAudioProcessor::releaseResources()
{
    engine.reset();
}

bool SH101CloneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return layouts.getMainInputChannelSet().isDisabled()
           && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

// =============================================================================
// Arpeggiator helpers
// =============================================================================
void SH101CloneAudioProcessor::addHeldNote (int note) noexcept
{
    note = juce::jlimit (0, 127, note);
    for (int i = 0; i < heldCount; ++i)
        if (heldNotes[i] == note)
            return;
    if (heldCount < kMaxHeldNotes)
    {
        heldNotes[heldCount] = note;
        heldOrder[heldOrderCount++] = note;
        ++heldCount;
    }

    // Insertion sort, ascending. Fixed-size and allocation-free.
    for (int i = heldCount - 1; i > 0 && heldNotes[i - 1] > heldNotes[i]; --i)
        std::swap (heldNotes[i - 1], heldNotes[i]);
}

void SH101CloneAudioProcessor::removeHeldNote (int note) noexcept
{
    for (int i = 0; i < heldCount; ++i)
    {
        if (heldNotes[i] == note)
        {
            for (int j = i; j + 1 < heldCount; ++j)
                heldNotes[j] = heldNotes[j + 1];
            --heldCount;
            break;
        }
    }
    for (int i = 0; i < heldOrderCount; ++i)
    {
        if (heldOrder[i] == note)
        {
            for (int j = i; j + 1 < heldOrderCount; ++j)
                heldOrder[j] = heldOrder[j + 1];
            --heldOrderCount;
            break;
        }
    }
}

void SH101CloneAudioProcessor::clearHeldNotes() noexcept
{
    heldCount = 0;
    heldOrderCount = 0;
}

int SH101CloneAudioProcessor::buildArpSequence (int* dest, int octaves, int mode) const noexcept
{
    int n = 0;
    const int* source = heldNotes;
    int count = heldCount;
    if (mode == 5 && heldOrderCount > 0) // AS PLAYED
    {
        source = heldOrder;
        count = heldOrderCount;
    }

    if (mode == 4) // DOWN-UP
    {
        for (int i = count - 1; i >= 0 && n < 48; --i)
        {
            const int note = source[i];
            if (note <= 127) dest[n++] = note;
        }
        for (int i = 1; i < count - 1 && n < 48; ++i)
        {
            const int note = source[i];
            if (note <= 127) dest[n++] = note;
        }
        return n > 0 ? n : 0;
    }

    if (mode == 9) // PING-PONG (endpoints repeated)
    {
        for (int i = 0; i < count && n < 48; ++i)
        {
            const int note = source[i];
            if (note <= 127) dest[n++] = note;
        }
        for (int i = count - 2; i >= 1 && n < 48; --i)
        {
            const int note = source[i];
            if (note <= 127) dest[n++] = note;
        }
        return n > 0 ? n : 0;
    }

    // OCTAVE JUMP: play the sequence, then the same sequence one octave up.
    if (mode == 6)
    {
        for (int pass = 0; pass < 2 && n < 48; ++pass)
            for (int i = 0; i < count && n < 48; ++i)
            {
                const int note = source[i] + 12 * pass;
                if (note <= 127) dest[n++] = note;
            }
        return n > 0 ? n : 0;
    }

    // SKIP: every other note.
    if (mode == 8)
    {
        for (int i = 0; i < count && n < 48; i += 2)
        {
            const int note = source[i];
            if (note <= 127) dest[n++] = note;
        }
        if (n == 0)
        {
            for (int i = 0; i < count && n < 48; ++i)
            {
                const int note = source[i];
                if (note <= 127) dest[n++] = note;
            }
        }
        return n > 0 ? n : 0;
    }

    // Default: ascending with octave range.
    for (int oct = 0; oct < octaves; ++oct)
    {
        for (int i = 0; i < count && n < 48; ++i)
        {
            const int note = source[i] + 12 * oct;
            if (note <= 127)
                dest[n++] = note;
        }
    }
    return n;
}

int SH101CloneAudioProcessor::pickArpNote (const int* sequence, int sequenceLength, int mode, int& cursor) noexcept
{
    if (sequenceLength <= 0)
        return -1;

    const int cycleLength = (mode == 2 && sequenceLength > 2) ? (2 * sequenceLength - 2) : sequenceLength;
    cursor %= cycleLength;
    if (cursor < 0)
        cursor += cycleLength;

    int index;
    if (mode == 2)
        index = cursor < sequenceLength ? cursor : (2 * sequenceLength - 2 - cursor);
    else if (mode == 3)
    {
        arpRngState ^= arpRngState << 13;
        arpRngState ^= arpRngState >> 17;
        arpRngState ^= arpRngState << 5;
        index = static_cast<int> (arpRngState % static_cast<uint32_t> (sequenceLength));
    }
    else if (mode == 7) // RANDOM WALK
    {
        arpRngState ^= arpRngState << 13;
        arpRngState ^= arpRngState >> 17;
        arpRngState ^= arpRngState << 5;
        const int step = (arpRngState & 1u) ? 1 : -1;
        cursor += step;
        if (cursor < 0) cursor = sequenceLength - 1;
        if (cursor >= sequenceLength) cursor = 0;
        index = cursor;
    }
    else
        index = cursor;

    ++cursor;
    if (cursor >= cycleLength)
        cursor = 0;

    if (mode == 1) // down
        return sequence[sequenceLength - 1 - (index % sequenceLength)];
    return sequence[index];
}

int SH101CloneAudioProcessor::buildArpEvents (const sh101::MidiEvent* raw, int rawCount, int numSamples,
                                              double bpm, double sr, bool arpEnabled,
                                              sh101::MidiEvent* out, int maxOut) noexcept
{
    int outCount = 0;
    auto emit = [&] (int offset, sh101::MidiEvent::Type type, int note)
    {
        if (outCount < maxOut)
        {
            out[outCount] = sh101::MidiEvent { juce::jlimit (0, numSamples - 1, offset), type, note, 1.0f, 0.0f };
            ++outCount;
        }
    };

    if (! arpEnabled)
    {
        // Leaving arp mode: silence the last arp note, then pass MIDI through.
        if (arpWasEnabled && arpActiveNote >= 0)
            emit (0, sh101::MidiEvent::Type::noteOff, arpActiveNote);
        arpActiveNote = -1;
        arpWasEnabled = false;
        clearHeldNotes();
        arpCursor = 0;
        arpNextStepCountdown = 0.0;
        arpGateCountdown = 0.0;

        for (int i = 0; i < rawCount && outCount < maxOut; ++i)
            out[outCount++] = raw[i];
        return outCount;
    }

    if (! arpWasEnabled)
    {
        // Entering arp mode: re-arm clock and sequence.
        arpWasEnabled = true;
        arpCursor = 0;
        arpActiveNote = -1;
        arpNextStepCountdown = 0.0;
        arpGateCountdown = 0.0;
        clearHeldNotes();
    }

    const int mode = juce::jlimit (0, 9, static_cast<int> (std::lround (valueOr (cached.arpMode, 0.0f))));
    const int rateIndex = juce::jlimit (0, 4, static_cast<int> (std::lround (valueOr (cached.arpRate, 2.0f))));
    const int octaves = juce::jlimit (1, 3, static_cast<int> (std::lround (valueOr (cached.arpOctaves, 0.0f))) + 1);
    const double gate = juce::jlimit (0.10, 0.95, static_cast<double> (valueOr (cached.arpGate, 0.5f)));

    bpm = sh101::bpmOrDefault (bpm);
    const double stepSamples = juce::jmax (16.0, (60.0 / bpm) * kBeatsPerStep[rateIndex] * sr);
    arpLastStepSamples = static_cast<int> (std::lround (stepSamples));

    int rawIndex = 0;
    double pos = 0.0;
    double nextStep = arpNextStepCountdown;   // samples from block start
    double gateOff = arpGateCountdown;        // samples from block start, valid if gateOffActive
    bool gateActive = arpActiveNote >= 0 && arpGateCountdown > 0.0;
    const int guardLimit = rawCount * 2 + 4 * juce::jmax (1, static_cast<int> (numSamples / juce::jmax (16.0, stepSamples)) + 2) + 32;

    for (int guard = 0; guard < guardLimit; ++guard)
    {
        // Next raw event position.
        const double rawPos = rawIndex < rawCount ? static_cast<double> (raw[rawIndex].sampleOffset) : 1.0e30;
        const bool running = heldCount > 0;
        const double stepPos = running ? nextStep : 1.0e30;
        const double gatePos = (running && gateActive) ? gateOff : 1.0e30;
        const double next = juce::jmin (rawPos, juce::jmin (stepPos, gatePos));

        // Events at or beyond the block end belong to a later block. Their
        // remaining time is carried below; never clamp them into this block.
        if (next >= static_cast<double> (numSamples))
            break;

        // Advance clock to this event.
        const double delta = juce::jmax (0.0, next - pos);
        if (running)
        {
            nextStep -= delta;
            if (gateActive)
                gateOff -= delta;
        }
        pos = juce::jmax (pos, next);
        const int at = juce::jlimit (0, numSamples - 1, static_cast<int> (std::lround (next)));

        // 1) Raw events at this position (so a first note starts a step now).
        if (rawPos <= next + 1.0e-6)
        {
            const auto& e = raw[rawIndex++];
            switch (e.type)
            {
                case sh101::MidiEvent::Type::noteOn:
                {
                    const bool wasEmpty = heldCount == 0;
                    if (! wasEmpty)
                    {
                        // Note already held: ignore duplicate.
                        bool duplicate = false;
                        for (int i = 0; i < heldCount; ++i)
                            if (heldNotes[i] == e.note) duplicate = true;
                        if (! duplicate)
                        {
                            addHeldNote (e.note);
                        }
                    }
                    else
                    {
                        addHeldNote (e.note);
                        arpCursor = 0;
                        nextStep = 0.0; // step immediately at this sample
                    }
                    break;
                }
                case sh101::MidiEvent::Type::noteOff:
                {
                    removeHeldNote (e.note);
                    if (heldCount == 0)
                    {
                        if (arpActiveNote >= 0)
                        {
                            emit (at, sh101::MidiEvent::Type::noteOff, arpActiveNote);
                            arpActiveNote = -1;
                        }
                        gateActive = false;
                        nextStep = 0.0;
                        arpCursor = 0;
                    }
                    break;
                }
                case sh101::MidiEvent::Type::pitchBend:
                {
                    if (outCount < maxOut)
                        out[outCount++] = sh101::MidiEvent { at, sh101::MidiEvent::Type::pitchBend, 0, 1.0f, e.bend };
                    break;
                }
                case sh101::MidiEvent::Type::allNotesOff:
                case sh101::MidiEvent::Type::allSoundOff:
                {
                    clearHeldNotes();
                    if (arpActiveNote >= 0)
                        emit (at, sh101::MidiEvent::Type::noteOff, arpActiveNote);
                    arpActiveNote = -1;
                    gateActive = false;
                    nextStep = 0.0;
                    arpCursor = 0;
                    if (outCount < maxOut)
                        out[outCount++] = sh101::MidiEvent { at, e.type, 0, 1.0f, 0.0f };
                    break;
                }
            }
            continue;
        }

        if (heldCount == 0)
        {
            gateActive = false;
            nextStep = 0.0;
            continue;
        }

        // 2) Gate-off comes before the next step at this exact time only if strictly earlier.
        if (gateActive && gatePos <= stepPos + 1.0e-6 && gatePos < stepPos - 1.0e-6)
        {
            if (arpActiveNote >= 0)
            {
                emit (at, sh101::MidiEvent::Type::noteOff, arpActiveNote);
                arpActiveNote = -1;
            }
            gateActive = false;
            gateOff = 0.0;
            continue;
        }

        // 2b) A gate-off exactly on a step boundary is superseded by the step
        //     handler, which releases the previous note after the new note-on.

        // 3) Step event.
        if (nextStep <= 1.0e-6)
        {
            int sequence[48];
            const int seqLen = buildArpSequence (sequence, octaves, mode);
            const int note = pickArpNote (sequence, seqLen, mode, arpCursor);
            if (note < 0)
            {
                gateActive = false;
                nextStep = stepSamples;
                continue;
            }

            // New note-on first, then note-off of the previous note: the engine
            // sees an overlap and applies mono legato / portamento.
            emit (at, sh101::MidiEvent::Type::noteOn, note);
            if (arpActiveNote >= 0)
                emit (at, sh101::MidiEvent::Type::noteOff, arpActiveNote);

            arpActiveNote = note;
            const double gateSamples = juce::jlimit (1.0, stepSamples, std::round (gate * stepSamples));
            gateActive = true;
            gateOff = gateSamples;
            nextStep = stepSamples;
            continue;
        }

    }

    // Advance the clocks from the last handled event to the end of this block.
    const double remaining = static_cast<double> (numSamples) - pos;
    if (heldCount > 0)
    {
        nextStep = juce::jmax (0.0, nextStep - remaining);
        if (gateActive)
            gateOff = juce::jmax (0.0, gateOff - remaining);
    }
    else
    {
        gateActive = false;
        nextStep = 0.0;
        gateOff = 0.0;
    }

    arpNextStepCountdown = juce::jmax (0.0, nextStep);
    arpGateCountdown = gateActive ? juce::jmax (0.0, gateOff) : 0.0;
    return outCount;
}

// =============================================================================
// Audio processing
// =============================================================================
void SH101CloneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    // Parse MIDI into a fixed stack array (no allocation).
    std::array<sh101::MidiEvent, sh101::kMaxMidiEvents> rawEvents;
    int rawCount = 0;
    for (const auto metadata : midiMessages)
    {
        if (rawCount >= sh101::kMaxMidiEvents)
            break;

        const auto message = metadata.getMessage();
        const int offset = juce::jlimit (0, numSamples - 1, metadata.samplePosition);
        sh101::MidiEvent e;
        e.sampleOffset = offset;

        if (message.isNoteOn())
        {
            e.type = sh101::MidiEvent::Type::noteOn;
            e.note = message.getNoteNumber();
            e.velocity = message.getFloatVelocity();
            rawEvents[static_cast<size_t> (rawCount++)] = e;
        }
        else if (message.isNoteOff())
        {
            e.type = sh101::MidiEvent::Type::noteOff;
            e.note = message.getNoteNumber();
            rawEvents[static_cast<size_t> (rawCount++)] = e;
        }
        else if (message.isPitchWheel())
        {
            e.type = sh101::MidiEvent::Type::pitchBend;
            e.bend = juce::jlimit (-1.0f, 1.0f, (static_cast<float> (message.getPitchWheelValue()) - 8192.0f) / 8192.0f);
            rawEvents[static_cast<size_t> (rawCount++)] = e;
        }
        else if (message.isAllNotesOff())
        {
            e.type = sh101::MidiEvent::Type::allNotesOff;
            rawEvents[static_cast<size_t> (rawCount++)] = e;
        }
        else if (message.isAllSoundOff())
        {
            e.type = sh101::MidiEvent::Type::allSoundOff;
            rawEvents[static_cast<size_t> (rawCount++)] = e;
        }
        else if (message.isChannelPressure() || message.isController())
        {
            // SH-101 has no velocity, aftertouch or modulation-wheel input.
        }
    }

    // The arp clock follows the host transport tempo when available.
    double bpm = 120.0;
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
        {
            if (auto tempo = position->getBpm())
                bpm = *tempo;
        }
    }

    const bool arpEnabled = cached.arpOn != nullptr && cached.arpOn->load (std::memory_order_relaxed) > 0.5f;

    std::array<sh101::MidiEvent, sh101::kMaxMidiEvents> engineEvents;
    const int engineEventCount = buildArpEvents (rawEvents.data(), rawCount, numSamples, bpm,
                                                  getSampleRate(), arpEnabled,
                                                  engineEvents.data(), sh101::kMaxMidiEvents);

    const auto params = readParameters();
    const int scratchSize = monoBuffer.getNumSamples();
    if (numSamples > scratchSize)
        monoBuffer.setSize (1, numSamples, false, false, true);

    float* mono = monoBuffer.getWritePointer (0);
    engine.processBlock (nullptr, mono, numSamples, engineEvents.data(), engineEventCount, params);

    // Mono SH-101 voice, copied to every output channel.
    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
        peak = juce::jmax (peak, std::abs (mono[i]));

    for (int ch = 0; ch < numChannels; ++ch)
        buffer.copyFrom (ch, 0, mono, numSamples);

    for (int i = 0; i < numSamples; ++i)
        scopeBuffer.push (mono[i]);

    // Meter ballistics: quick rise, slow fall (computed per block).
    const float previous = outputMeter.load (std::memory_order_relaxed);
    const float decayed = previous * (numSamples > 0 ? std::exp (-static_cast<float> (numSamples) / (static_cast<float> (getSampleRate()) * 0.35f)) : 1.0f);
    outputMeter.store (juce::jmax (peak, decayed), std::memory_order_relaxed);
}

// =============================================================================
// State
// =============================================================================
void SH101CloneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SH101CloneAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

juce::AudioProcessorEditor* SH101CloneAudioProcessor::createEditor()
{
    return new SH101CloneAudioProcessorEditor (*this);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SH101CloneAudioProcessor();
}

const char* SH101CloneAudioProcessor::getFactoryPresetName (int index) const noexcept
{
    if (index < 0 || index >= static_cast<int> (kFactoryPresets.size()))
        return "Init";
    return kFactoryPresets[static_cast<size_t> (index)].name;
}

void SH101CloneAudioProcessor::loadFactoryPreset (int index)
{
    if (index < 0 || index >= static_cast<int> (kFactoryPresets.size()))
        return;

    for (auto* p : getParameters())
    {
        if (p != nullptr)
            p->setValueNotifyingHost (p->getDefaultValue());
    }

    for (auto& ov : kFactoryPresets[static_cast<size_t> (index)].overrides)
    {
        if (auto* param = apvts.getParameter (ov.first))
        {
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (param))
            {
                int idx = static_cast<int> (std::lround (ov.second));
                idx = juce::jlimit (0, juce::jmax (1, static_cast<int> (c->choices.size()) - 1), idx);
                if (c->choices.size() > 1)
                    c->setValueNotifyingHost (static_cast<float> (idx) / static_cast<float> (c->choices.size() - 1));
            }
            else if (auto* b = dynamic_cast<juce::AudioParameterBool*> (param))
            {
                b->setValueNotifyingHost (ov.second > 0.5f ? 1.0f : 0.0f);
            }
            else if (auto* f = dynamic_cast<juce::AudioParameterFloat*> (param))
            {
                f->setValueNotifyingHost (f->convertTo0to1 (ov.second));
            }
        }
    }
}
