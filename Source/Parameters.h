#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>

// Parameter IDs and factory layout. All IDs are stable and must not be renamed
// after release, because host automation and saved projects use them.
namespace ParamIDs
{
    inline constexpr auto vcoRange       = "vcoRange";
    inline constexpr auto vcoTune        = "vcoTune";
    inline constexpr auto vcoPulseWidth  = "vcoPulseWidth";
    inline constexpr auto pwmMode        = "pwmMode";
    inline constexpr auto subMode        = "subMode";
    inline constexpr auto drift          = "drift";
    inline constexpr auto noiseColor     = "noiseColor";

    inline constexpr auto mixPulse       = "mixPulse";
    inline constexpr auto mixSaw         = "mixSaw";
    inline constexpr auto mixSub         = "mixSub";
    inline constexpr auto mixNoise       = "mixNoise";

    inline constexpr auto filterCutoff   = "filterCutoff";
    inline constexpr auto filterRes      = "filterRes";
    inline constexpr auto filterEnvAmt   = "filterEnvAmt";
    inline constexpr auto filterLfoAmt   = "filterLfoAmt";
    inline constexpr auto filterKeyTrack = "filterKeyTrack";
    inline constexpr auto filterDrive    = "filterDrive";
    inline constexpr auto filterBassComp = "filterBassComp";

    inline constexpr auto envAttack      = "envAttack";
    inline constexpr auto envDecay       = "envDecay";
    inline constexpr auto envSustain     = "envSustain";
    inline constexpr auto envRelease     = "envRelease";
    inline constexpr auto vcaMode        = "vcaMode";

    inline constexpr auto lfoRate        = "lfoRate";
    inline constexpr auto lfoWave        = "lfoWave";
    inline constexpr auto lfoPitch       = "lfoPitch";
    inline constexpr auto lfoFilter      = "lfoFilter";

    inline constexpr auto glideTime      = "glideTime";
    inline constexpr auto monoMode       = "monoMode";
    inline constexpr auto bendRange      = "bendRange";

    inline constexpr auto masterVolume   = "masterVolume";

    inline constexpr auto arpOn          = "arpOn";
    inline constexpr auto arpMode        = "arpMode";
    inline constexpr auto arpRate        = "arpRate";
    inline constexpr auto arpOctaves     = "arpOctaves";
    inline constexpr auto arpGate        = "arpGate";
}

namespace SH101Param
{
    inline juce::NormalisableRange<float> logRange (float lo, float hi)
    {
        juce::NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (std::sqrt (lo * hi));
        return r;
    }

    inline juce::AudioParameterFloatAttributes label (const char* text)
    {
        return juce::AudioParameterFloatAttributes().withLabel (text);
    }

    inline juce::AudioParameterChoiceAttributes choiceLabel (const char* text)
    {
        return juce::AudioParameterChoiceAttributes().withLabel (text);
    }
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createSH101ParameterLayout()
{
    using namespace juce;
    using namespace SH101Param;

    AudioProcessorValueTreeState::ParameterLayout layout;

    // ---- VCO ---------------------------------------------------------------
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::vcoRange, 1 }, "VCO Range",
        StringArray { "16'", "8'", "4'", "2'" }, 1,
        choiceLabel ("Range")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::vcoTune, 1 }, "VCO Tune",
        NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 0.0f, label ("cents")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::vcoPulseWidth, 1 }, "Pulse Width / PWM",
        NormalisableRange<float> (0.05f, 0.95f, 0.001f), 0.50f, label ("PW / PWM")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::pwmMode, 1 }, "PWM Mode",
        StringArray { "MAN", "LFO", "ENV" }, 0, choiceLabel ("PWM")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::subMode, 1 }, "Sub Osc Wave",
        StringArray { "-1 OCT SQUARE", "-2 OCT SQUARE", "-2 OCT PULSE 25%", "-1 OCT PULSE 25%" }, 0,
        choiceLabel ("Sub Wave")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::drift, 1 }, "Analog Drift",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f, label ("drift")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::noiseColor, 1 }, "Noise Colour",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.15f, label ("white-pink")));

    // ---- Source mixer ------------------------------------------------------
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::mixPulse, 1 }, "Pulse Level",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.00f, label ("level")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::mixSaw, 1 }, "Saw Level",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.85f, label ("level")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::mixSub, 1 }, "Sub Level",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.55f, label ("level")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::mixNoise, 1 }, "Noise Level",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.00f, label ("level")));

    // ---- VCF ---------------------------------------------------------------
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterCutoff, 1 }, "Cutoff",
        logRange (20.0f, 20000.0f), 900.0f, label ("Hz")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterRes, 1 }, "Resonance",
        NormalisableRange<float> (0.0f, 1.05f, 0.001f), 0.30f, label ("res")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterEnvAmt, 1 }, "Filter Env Amount",
        NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.45f, label ("env")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterLfoAmt, 1 }, "Filter LFO Amount",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.00f, label ("lfo")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterKeyTrack, 1 }, "Filter Key Tracking",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.50f, label ("track")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterDrive, 1 }, "Filter Drive",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.25f, label ("drive")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterBassComp, 1 }, "Bass Compensation",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.85f, label ("bass comp")));

    // ---- Envelope / VCA ----------------------------------------------------
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::envAttack, 1 }, "Attack",
        logRange (0.0015f, 4.0f), 0.003f, label ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::envDecay, 1 }, "Decay",
        logRange (0.002f, 10.0f), 0.35f, label ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::envSustain, 1 }, "Sustain",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.65f, label ("level")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::envRelease, 1 }, "Release",
        logRange (0.002f, 10.0f), 0.15f, label ("s")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::vcaMode, 1 }, "VCA Mode",
        StringArray { "ENV", "GATE" }, 0, choiceLabel ("VCA")));

    // ---- LFO ---------------------------------------------------------------
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::lfoRate, 1 }, "LFO Rate",
        logRange (0.05f, 50.0f), 4.0f, label ("Hz")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::lfoWave, 1 }, "LFO Wave",
        StringArray { "TRIANGLE", "SQUARE", "RANDOM S&H", "NOISE" }, 0, choiceLabel ("LFO Wave")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::lfoPitch, 1 }, "LFO Pitch Depth",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, label ("vibrato")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::lfoFilter, 1 }, "LFO Filter Depth",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f, label ("growl")));

    // ---- Glide, bend, mono mode -------------------------------------------
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::glideTime, 1 }, "Portamento",
        NormalisableRange<float> (0.0f, 2.5f, 0.001f), 0.0f, label ("s")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::monoMode, 1 }, "Mono Mode",
        StringArray { "LEGATO", "RETRIGGER" }, 0, choiceLabel ("Mono Mode")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::bendRange, 1 }, "Pitch Bend Range",
        StringArray { "2", "3", "4", "5", "7", "12" }, 0, choiceLabel ("semitones")));

    // ---- Master ------------------------------------------------------------
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::masterVolume, 1 }, "Master Volume",
        NormalisableRange<float> (-24.0f, 6.0f, 0.1f), -6.0f, label ("dB")));

    // ---- Arpeggiator (tempo-synced to host) --------------------------------
    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { ParamIDs::arpOn, 1 }, "Arpeggiator", false));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::arpMode, 1 }, "Arp Mode",
        StringArray { "UP", "DOWN", "UP-DOWN", "RANDOM", "DOWN-UP", "AS PLAYED", "OCTAVE JUMP", "RANDOM WALK", "SKIP", "PING-PONG" }, 0, choiceLabel ("Arp Mode")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::arpRate, 1 }, "Arp Rate",
        StringArray { "1/4", "1/8", "1/16", "1/8T", "1/16T" }, 2, choiceLabel ("Arp Rate")));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::arpOctaves, 1 }, "Arp Octaves",
        StringArray { "1 OCT", "2 OCT", "3 OCT" }, 0, choiceLabel ("Arp Octaves")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::arpGate, 1 }, "Arp Gate",
        NormalisableRange<float> (0.10f, 0.95f, 0.001f), 0.50f, label ("gate")));

    return layout;
}
