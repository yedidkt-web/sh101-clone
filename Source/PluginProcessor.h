#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "DSP/SH101Engine.h"
#include "Parameters.h"
#include "ScopeBuffer.h"

#include <array>

class SH101CloneAudioProcessor : public juce::AudioProcessor
{
public:
    SH101CloneAudioProcessor();
    ~SH101CloneAudioProcessor() override;

    // ---- AudioProcessor ----------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SH-101 Clone"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- Shared state for the editor / tests --------------------------------
    juce::AudioProcessorValueTreeState apvts;
    ScopeBuffer& getScopeBuffer() noexcept { return scopeBuffer; }

    // Current output peak (linear) for the small level meter.
    float getOutputMeter() const noexcept { return outputMeter.load (std::memory_order_relaxed); }

    sh101::Engine& getEngineForTesting() noexcept { return engine; }

    int getNumFactoryPresets() const noexcept { return 40; }
    const char* getFactoryPresetName (int index) const noexcept;
    void loadFactoryPreset (int index);

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct CachedParameters
    {
        std::atomic<float>* vcoRange = nullptr;
        std::atomic<float>* vcoTune = nullptr;
        std::atomic<float>* vcoPulseWidth = nullptr;
        std::atomic<float>* pwmMode = nullptr;
        std::atomic<float>* subMode = nullptr;
        std::atomic<float>* drift = nullptr;
        std::atomic<float>* noiseColor = nullptr;
        std::atomic<float>* mixPulse = nullptr;
        std::atomic<float>* mixSaw = nullptr;
        std::atomic<float>* mixSub = nullptr;
        std::atomic<float>* mixNoise = nullptr;
        std::atomic<float>* filterCutoff = nullptr;
        std::atomic<float>* filterRes = nullptr;
        std::atomic<float>* filterEnvAmt = nullptr;
        std::atomic<float>* filterLfoAmt = nullptr;
        std::atomic<float>* filterKeyTrack = nullptr;
        std::atomic<float>* filterDrive = nullptr;
        std::atomic<float>* filterBassComp = nullptr;
        std::atomic<float>* envAttack = nullptr;
        std::atomic<float>* envDecay = nullptr;
        std::atomic<float>* envSustain = nullptr;
        std::atomic<float>* envRelease = nullptr;
        std::atomic<float>* vcaMode = nullptr;
        std::atomic<float>* lfoRate = nullptr;
        std::atomic<float>* lfoWave = nullptr;
        std::atomic<float>* lfoPitch = nullptr;
        std::atomic<float>* lfoFilter = nullptr;
        std::atomic<float>* glideTime = nullptr;
        std::atomic<float>* monoMode = nullptr;
        std::atomic<float>* bendRange = nullptr;
        std::atomic<float>* masterVolume = nullptr;
        std::atomic<float>* arpOn = nullptr;
        std::atomic<float>* arpMode = nullptr;
        std::atomic<float>* arpRate = nullptr;
        std::atomic<float>* arpOctaves = nullptr;
        std::atomic<float>* arpGate = nullptr;
    };

    void cacheParameterPointers();
    sh101::SynthParams readParameters() const noexcept;

    // Arpeggiator (all state is fixed-size, no allocation in processBlock).
    void addHeldNote (int note) noexcept;
    void removeHeldNote (int note) noexcept;
    void clearHeldNotes() noexcept;
    int buildArpSequence (int* dest, int octaves, int mode) const noexcept;
    int pickArpNote (const int* sequence, int sequenceLength, int mode, int& cursor) noexcept;

    // Converts raw MIDI + arp clock into engine events. Returns event count.
    int buildArpEvents (const sh101::MidiEvent* raw, int rawCount, int numSamples,
                        double bpm, double sr, bool arpEnabled,
                        sh101::MidiEvent* out, int maxOut) noexcept;

    sh101::Engine engine;
    ScopeBuffer scopeBuffer;
    CachedParameters cached;
    juce::AudioBuffer<float> monoBuffer;
    std::atomic<float> outputMeter { 0.0f };

    // Arpeggiator state
    static constexpr int kMaxHeldNotes = 16;
    int heldNotes[kMaxHeldNotes] {};
    int heldCount = 0;
    int heldOrder[kMaxHeldNotes] {};
    int heldOrderCount = 0;
    int arpCursor = 0;
    int arpActiveNote = -1;
    int arpLastStepSamples = 0;
    double arpNextStepCountdown = 0.0;
    double arpGateCountdown = 0.0;
    uint32_t arpRngState = 0x1234abcdU;
    bool arpWasEnabled = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SH101CloneAudioProcessor)
};
