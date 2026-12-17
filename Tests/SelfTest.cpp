// Fast DSP self-test. No audio device, no file I/O.
// Run with: ./SH101SelfTest

#include "DSP/SH101Engine.h"

#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
    struct Result
    {
        float peak = 0.0f;
        float rms = 0.0f;
        bool finite = true;
    };

    Result runEngine (sh101::Engine& engine, const sh101::SynthParams& p, int blocks, int blockSize,
                      const std::vector<sh101::MidiEvent>& eventsAtStart = {})
    {
        std::vector<float> buf (static_cast<size_t> (blockSize), 0.0f);
        Result r;
        double sumSq = 0.0;
        long long n = 0;
        for (int b = 0; b < blocks; ++b)
        {
            std::vector<sh101::MidiEvent> ev;
            if (b == 0)
                ev = eventsAtStart;
            engine.processBlock (nullptr, buf.data(), blockSize, ev.empty() ? nullptr : ev.data(),
                                 static_cast<int> (ev.size()), p);
            for (float x : buf)
            {
                if (! std::isfinite (x)) r.finite = false;
                r.peak = std::max (r.peak, std::abs (x));
                sumSq += static_cast<double> (x) * x;
                ++n;
            }
        }
        r.rms = n > 0 ? static_cast<float> (std::sqrt (sumSq / static_cast<double> (n))) : 0.0f;
        return r;
    }

    int failures = 0;
    void check (bool cond, const char* what)
    {
        if (cond)
            std::printf ("  PASS  %s\n", what);
        else
        {
            std::printf ("  FAIL  %s\n", what);
            ++failures;
        }
    }
}

int main()
{
    const double sr = 48000.0;
    const int block = 128;
    std::printf ("SH101SelfTest: %.0f Hz, block %d\n", sr, block);

    sh101::SynthParams base;
    base.sawLevel = 0.90f;
    base.subLevel = 0.50f;
    base.cutoffHz = 900.0f;
    base.resonance = 0.25f;

    // 1. Silence without a note.
    {
        sh101::Engine e;
        e.prepare (sr, block);
        auto r = runEngine (e, base, 20, block);
        check (r.finite && r.peak == 0.0f, "silent output before any note");
        check (e.getLatencySamples() >= 0, "oversampling latency is non-negative");
        std::printf ("        oversampling latency: %d samples (%.2f ms at %.0f Hz)\n",
                     e.getLatencySamples(), 1000.0 * e.getLatencySamples() / sr, sr);
    }

    // 2. Normal note produces bounded, finite, audible output.
    {
        sh101::Engine e;
        e.prepare (sr, block);
        auto r = runEngine (e, base, 300, block,
                            { { 0, sh101::MidiEvent::Type::noteOn, 48, 1.0f, 0.0f } });
        std::printf ("        normal note: peak %.4f rms %.4f\n", r.peak, r.rms);
        check (r.finite, "normal note is finite");
        check (r.peak > 0.05f && r.peak < 0.969f, "normal note is audible and below soft ceiling");
        check (r.rms > 0.01f, "normal note has useful RMS level");
    }

    // 3. All sources at maximum, max resonance and +6 dB never reaches full scale.
    {
        sh101::Engine e;
        e.prepare (sr, block);
        sh101::SynthParams p = base;
        p.sawLevel = p.pulseLevel = p.subLevel = p.noiseLevel = 1.0f;
        p.cutoffHz = 300.0f;
        p.resonance = 1.05f;
        p.filterEnvAmt = 1.0f;
        p.filterLfoAmt = 1.0f;
        p.keyTrack = 1.0f;
        p.filterDrive = 1.0f;
        p.bassComp = 1.0f;
        p.lfoRateHz = 9.0f;
        p.lfoFilterDepth = 1.0f;
        p.lfoPitchDepth = 0.2f;
        p.pwmMode = 1;
        p.pulseWidthPwm = 0.9f;
        p.masterGainDb = 6.0f;
        p.decaySeconds = 0.15f;
        p.sustain = 0.8f;
        auto r = runEngine (e, p, 2000, block,
                            { { 0, sh101::MidiEvent::Type::noteOn, 36, 1.0f, 0.0f } });
        std::printf ("        stress: peak %.4f rms %.4f\n", r.peak, r.rms);
        check (r.finite, "stress test stays finite");
        check (r.peak <= 0.9701f, "stress test never exceeds the -0.26 dB soft ceiling");
        check (r.rms > 0.02f, "stress test still produces sound");
    }

    // 4. Self-oscillation above resonance 1.0 with all sources muted.
    {
        sh101::Engine e;
        e.prepare (sr, block);
        sh101::SynthParams p = base;
        p.sawLevel = p.pulseLevel = p.subLevel = p.noiseLevel = 0.0f;
        p.cutoffHz = 440.0f;
        p.resonance = 1.04f;
        p.filterEnvAmt = 0.0f;
        p.keyTrack = 1.0f;
        p.attackSeconds = 0.005f;
        p.sustain = 1.0f;
        p.masterGainDb = -3.0f;
        // Discard the first second while oscillation builds, then measure.
        auto early = runEngine (e, p, 375, block,
                                { { 0, sh101::MidiEvent::Type::noteOn, 60, 1.0f, 0.0f } });
        auto late = runEngine (e, p, 800, block);
        std::printf ("        self-osc: early rms %.5f, late peak %.4f rms %.4f\n",
                     early.rms, late.peak, late.rms);
        check (early.finite && late.finite, "self-oscillation stays finite");
        check (late.rms > 0.02f, "self-oscillation builds from the noise tick");
        check (late.peak <= 0.9701f, "self-oscillation is bounded by soft ceiling");
    }

    // 5. Retrigger vs legato and note fallback do not produce NaN.
    {
        sh101::Engine e;
        e.prepare (sr, block);
        sh101::SynthParams p = base;
        p.glideSeconds = 0.2f;
        p.monoMode = 1;
        auto r = runEngine (e, p, 1500, block,
                            { { 0, sh101::MidiEvent::Type::noteOn, 48, 1.0f, 0.0f },
                              { 500, sh101::MidiEvent::Type::noteOn, 55, 1.0f, 0.0f },
                              { 900, sh101::MidiEvent::Type::noteOff, 55, 0.0f, 0.0f },
                              { 1200, sh101::MidiEvent::Type::noteOff, 48, 0.0f, 0.0f } });
        check (r.finite && r.peak > 0.01f && r.peak <= 0.9701f, "legato / retrigger MIDI path is bounded");
    }

    // 6. Extreme parameter values are clamped and never crash.
    {
        sh101::Engine e;
        e.prepare (sr, block);
        sh101::SynthParams p;
        p.cutoffHz = 1.0e9f;
        p.resonance = 100.0f;
        p.lfoRateHz = 1.0e9f;
        p.attackSeconds = -5.0f;
        p.decaySeconds = 1.0e9f;
        p.releaseSeconds = -1.0f;
        p.glideSeconds = 1.0e9f;
        p.masterGainDb = 1000.0f;
        p.sawLevel = p.pulseLevel = p.subLevel = p.noiseLevel = 100.0f;
        auto r = runEngine (e, p, 500, block,
                            { { 0, sh101::MidiEvent::Type::noteOn, 60, 1.0f, 0.0f } });
        check (r.finite && r.peak <= 0.9701f, "out-of-range parameters are clamped safely");
    }

    std::printf ("SH101SelfTest: %s\n", failures == 0 ? "ALL PASSED" : "FAILURES");
    return failures == 0 ? 0 : 1;
}
