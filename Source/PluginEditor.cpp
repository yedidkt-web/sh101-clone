#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <array>
#include <cmath>

namespace
{
    // Panel palette (vintage silver-blue grey with classic colour-block sections).
    const juce::Colour kInk          { 0xff18232a };
    const juce::Colour kCream        { 0xfff2ead6 };
    const juce::Colour kPanelTop     { 0xffb9c3c6 };
    const juce::Colour kPanelBottom  { 0xff8e9da6 };
    const juce::Colour kHeaderTop    { 0xff202d36 };
    const juce::Colour kHeaderBottom { 0xff121a20 };

    const juce::Colour kLfoColour    { 0xffd79aa0 };
    const juce::Colour kVcoColour    { 0xffd8c38b };
    const juce::Colour kMixColour    { 0xffc8cc9c };
    const juce::Colour kFilterColour { 0xff9bb5ca };
    const juce::Colour kEnvColour    { 0xff9fc0a9 };
    const juce::Colour kGlideColour  { 0xffb7abc8 };
    const juce::Colour kArpColour    { 0xffcbb696 };
    const juce::Colour kOutColour    { 0xffa7b8c0 };

    const juce::Colour kLfoAccent    { 0xff8f2f47 };
    const juce::Colour kVcoAccent    { 0xff7a5a1f };
    const juce::Colour kMixAccent    { 0xff5c6220 };
    const juce::Colour kFilterAccent { 0xff1f4f73 };
    const juce::Colour kEnvAccent    { 0xff256148 };
    const juce::Colour kGlideAccent  { 0xff51407a };
    const juce::Colour kArpAccent    { 0xff7b4a24 };
    const juce::Colour kOutAccent    { 0xff2f4b58 };

    juce::Font panelFont (float height, bool bold = false)
    {
        // Helvetica Neue is the intended Mac look; Linux test machines have
        // DejaVu Sans as the reliable system face.
       #if JUCE_MAC || JUCE_IOS
        static constexpr const char* family = "Helvetica Neue";
       #else
        static constexpr const char* family = "DejaVu Sans";
       #endif
        return juce::Font (juce::FontOptions (family, height,
                                              bold ? juce::Font::bold : juce::Font::plain));
    }
}

// =============================================================================
// Look and feel: rotary knobs, SH-101 style faders, combo boxes and toggles.
// =============================================================================
class SH101CloneAudioProcessorEditor::LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff141b20));
        setColour (juce::Label::textColourId, kInk);
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff202a31));
        setColour (juce::ComboBox::textColourId, kCream);
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff0e151a));
        setColour (juce::ComboBox::arrowColourId, kCream);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1d272e));
        setColour (juce::PopupMenu::textColourId, kCream);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff51748a));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::ToggleButton::textColourId, kCream);
    }

    juce::Font getLabelFont (juce::Label&) override       { return panelFont (10.0f, true); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return panelFont (10.5f, true); }
    juce::Font getPopupMenuFont() override                { return panelFont (12.0f, false); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                    static_cast<float> (width), static_cast<float> (height));
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 2.0f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Tick ring.
        for (int i = 0; i <= 10; ++i)
        {
            const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * static_cast<float> (i) / 10.0f;
            const float r1 = radius * 0.94f;
            const float r2 = radius * (i == 0 || i == 5 || i == 10 ? 0.82f : 0.86f);
            g.setColour (juce::Colours::black.withAlpha (0.42f));
            g.drawLine (cx + std::sin (a) * r1, cy - std::cos (a) * r1,
                        cx + std::sin (a) * r2, cy - std::cos (a) * r2,
                        (i == 5) ? 1.8f : 1.1f);
        }

        // Track and value arcs.
        const float trackR = radius * 0.73f;
        juce::Path track;
        track.addCentredArc (cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff1a2227).withAlpha (0.72f));
        g.strokePath (track, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valueArc;
        valueArc.addCentredArc (cx, cy, trackR, trackR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (accent);
        g.strokePath (valueArc, juce::PathStrokeType (3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Knob shadow and body.
        const float bodyR = radius * 0.60f;
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (cx - bodyR, cy - bodyR + 2.0f, bodyR * 2.0f, bodyR * 2.0f);

        juce::ColourGradient body (juce::Colour (0xff515b61), cx - bodyR * 0.35f, cy - bodyR * 0.65f,
                                   juce::Colour (0xff11171b), cx + bodyR * 0.45f, cy + bodyR * 0.75f, false);
        body.addColour (0.52, juce::Colour (0xff262f35));
        g.setGradientFill (body);
        g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        g.setColour (juce::Colour (0xffaeb9bd).withAlpha (0.85f));
        g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.4f);

        // Pointer.
        const float sinA = std::sin (angle);
        const float cosA = std::cos (angle);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawLine (cx + sinA * bodyR * 0.28f + 1.0f, cy - cosA * bodyR * 0.28f + 1.0f,
                    cx + sinA * bodyR * 0.80f + 1.0f, cy - cosA * bodyR * 0.80f + 1.0f, 3.2f);
        g.setColour (kCream);
        g.drawLine (cx + sinA * bodyR * 0.28f, cy - cosA * bodyR * 0.28f,
                    cx + sinA * bodyR * 0.80f, cy - cosA * bodyR * 0.80f, 2.0f);

        // Small centre cap.
        g.setColour (juce::Colour (0xff0d1215).withAlpha (0.85f));
        g.fillEllipse (cx - bodyR * 0.14f, cy - bodyR * 0.14f, bodyR * 0.28f, bodyR * 0.28f);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style != juce::Slider::LinearVertical)
        {
            juce::LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos,
                                                    maxSliderPos, style, slider);
            return;
        }

        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        const float top = static_cast<float> (y) + 5.0f;
        const float bottom = static_cast<float> (y + height) - 5.0f;

        // Track groove.
        const float grooveW = 9.0f;
        juce::Rectangle<float> groove (cx - grooveW * 0.5f, top, grooveW, bottom - top);
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillRoundedRectangle (groove.expanded (2.0f).translated (1.0f, 1.5f), 5.0f);
        juce::ColourGradient grooveGrad (juce::Colour (0xff1b2328), cx, top,
                                         juce::Colour (0xff3b464c), cx, bottom, false);
        g.setGradientFill (grooveGrad);
        g.fillRoundedRectangle (groove, 3.0f);

        // Scale ticks on both sides.
        for (int i = 0; i <= 10; ++i)
        {
            const float ty = top + (bottom - top) * static_cast<float> (i) / 10.0f;
            const float len = (i == 0 || i == 5 || i == 10) ? 6.0f : 3.5f;
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.drawLine (cx - grooveW * 0.5f - 4.0f - len, ty, cx - grooveW * 0.5f - 4.0f, ty, 1.0f);
            g.drawLine (cx + grooveW * 0.5f + 4.0f, ty, cx + grooveW * 0.5f + 4.0f + len, ty, 1.0f);
        }

        // Filled part below the cap.
        const float clamped = juce::jlimit (top, bottom, sliderPos);
        g.setColour (accent.withAlpha (0.75f));
        g.fillRoundedRectangle (cx - 1.8f, clamped, 3.6f, juce::jmax (0.0f, bottom - clamped), 1.8f);

        // SH-101 style fader cap.
        const float capW = juce::jmin (static_cast<float> (width) - 8.0f, 31.0f);
        const float capH = 17.0f;
        const auto cap = juce::Rectangle<float> (cx - capW * 0.5f, clamped - capH * 0.5f, capW, capH);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (cap.translated (1.5f, 2.5f), 4.0f);

        juce::ColourGradient capGrad (juce::Colour (0xff6d777c), cap.getX(), cap.getY(),
                                      juce::Colour (0xff141a1e), cap.getX(), cap.getBottom(), false);
        capGrad.addColour (0.45, juce::Colour (0xff353f45));
        g.setGradientFill (capGrad);
        g.fillRoundedRectangle (cap, 4.0f);
        g.setColour (juce::Colour (0xffb9c2c5).withAlpha (0.75f));
        g.drawRoundedRectangle (cap.reduced (0.7f), 4.0f, 1.0f);
        g.setColour (accent.brighter (0.35f));
        g.fillRect (cx - capW * 0.32f, clamped - 1.4f, capW * 0.64f, 2.8f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillRect (cx - capW * 0.32f, clamped - 4.8f, capW * 0.64f, 1.1f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
        const auto accent = box.findColour (juce::ComboBox::outlineColourId).isTransparent()
                                ? kInk
                                : box.findColour (juce::Slider::rotarySliderFillColourId);

        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.fillRoundedRectangle (bounds.reduced (1.0f).translated (1.0f, 1.5f), 4.0f);

        juce::ColourGradient grad (juce::Colour (0xff2b363d), 0.0f, 0.0f,
                                   juce::Colour (0xff131b20), 0.0f, static_cast<float> (height), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds.reduced (0.5f), 4.0f);

        g.setColour (kInk);
        g.drawRoundedRectangle (bounds.reduced (0.7f), 4.0f, 1.2f);
        g.setColour (juce::Colour (0xffc8d1d3).withAlpha (0.35f));
        g.drawHorizontalLine (1, 4.0f, static_cast<float> (width) - 4.0f);

        // Arrow.
        juce::Path arrow;
        const float ax = static_cast<float> (buttonX) + static_cast<float> (buttonW) * 0.5f;
        const float ay = static_cast<float> (buttonY) + static_cast<float> (buttonH) * 0.5f;
        arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (accent.brighter (0.55f));
        g.fillPath (arrow);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (8, 0, box.getWidth() - 26, box.getHeight());
        label.setFont (getComboBoxFont (box));
        label.setJustificationType (juce::Justification::centredLeft);
        label.setColour (juce::Label::textColourId, kCream);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
        const bool on = button.getToggleState();
        const auto accent = button.findColour (juce::ToggleButton::tickColourId).isTransparent()
                                ? juce::Colour (0xffb3472d)
                                : button.findColour (juce::ToggleButton::tickColourId);

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (bounds.translated (1.0f, 2.0f), 6.0f);

        if (on)
        {
            juce::ColourGradient grad (accent.brighter (0.22f), bounds.getX(), bounds.getY(),
                                       accent.darker (0.25f), bounds.getX(), bounds.getBottom(), false);
            g.setGradientFill (grad);
        }
        else
        {
            juce::ColourGradient grad (juce::Colour (0xff333f46), bounds.getX(), bounds.getY(),
                                       juce::Colour (0xff151c21), bounds.getX(), bounds.getBottom(), false);
            g.setGradientFill (grad);
        }
        g.fillRoundedRectangle (bounds, 6.0f);

        if (on)
        {
            g.setColour (juce::Colour (0xffffd58a).withAlpha (0.8f));
            g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.4f);
        }
        else
        {
            g.setColour (kInk);
            g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.2f);
        }

        // LED.
        const float ledR = 4.0f;
        const float ledX = bounds.getX() + 14.0f;
        const float ledY = bounds.getCentreY();
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
        g.setColour (on ? juce::Colour (0xffffb44a) : juce::Colour (0xff3d4a4f));
        g.fillEllipse (ledX - ledR + 1.0f, ledY - ledR + 1.0f, ledR * 2.0f - 2.0f, ledR * 2.0f - 2.0f);

        g.setColour (kCream);
        g.setFont (panelFont (10.5f, true));
        g.drawText (button.getButtonText(), bounds.withTrimmedLeft (24.0f).toNearestInt(),
                    juce::Justification::centred, false);

        if (shouldDrawButtonAsHighlighted)
        {
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.fillRoundedRectangle (bounds, 6.0f);
        }
        if (shouldDrawButtonAsDown)
        {
            g.setColour (juce::Colours::black.withAlpha (0.15f));
            g.fillRoundedRectangle (bounds, 6.0f);
        }
    }
};

// =============================================================================
// Header scope / level meter.
// =============================================================================
class SH101CloneAudioProcessorEditor::ScopeDisplay : public juce::Component,
                                                      private juce::Timer
{
public:
    explicit ScopeDisplay (SH101CloneAudioProcessor& p) : processor (p)
    {
        setInterceptsMouseClicks (false, false);
        startTimerHz (30);
    }

    ~ScopeDisplay() override { stopTimer(); }

    void paint (juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Screen bezel and glass.
        g.setColour (juce::Colour (0xff0c1114));
        g.fillRoundedRectangle (bounds, 6.0f);
        juce::ColourGradient glass (juce::Colour (0xff11281f), bounds.getX(), bounds.getY(),
                                    juce::Colour (0xff050d0a), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (bounds.reduced (3.0f), 4.0f);

        auto screen = bounds.reduced (3.0f);
        // Graticule.
        g.setColour (juce::Colour (0xff4e8b68).withAlpha (0.16f));
        for (int i = 1; i < 4; ++i)
            g.drawHorizontalLine (static_cast<int> (screen.getY() + screen.getHeight() * i / 4.0f),
                                  screen.getX(), screen.getRight());
        for (int i = 1; i < 8; ++i)
            g.drawVerticalLine (static_cast<int> (screen.getX() + screen.getWidth() * i / 8.0f),
                                screen.getY(), screen.getBottom());

        // Waveform window (newest 512 base-rate samples).
        const int meterW = 12;
        const auto waveArea = screen.withTrimmedRight (static_cast<float> (meterW + 6));
        const int n = juce::jmin (512, static_cast<int> (waveArea.getWidth()));
        std::array<float, 512> samples {};
        processor.getScopeBuffer().copyLatest (samples.data(), 512);

        juce::Path path;
        const float midY = waveArea.getCentreY();
        const float amp = waveArea.getHeight() * 0.43f;
        bool started = false;
        for (int i = 0; i < 512; ++i)
        {
            const float x = waveArea.getX() + waveArea.getWidth() * static_cast<float> (i) / 511.0f;
            const float y = midY - juce::jlimit (-1.0f, 1.0f, samples[static_cast<size_t> (i)]) * amp;
            if (! started) { path.startNewSubPath (x, y); started = true; }
            else            path.lineTo (x, y);
        }
        (void) n;

        g.setColour (juce::Colour (0xff58f09a).withAlpha (0.18f));
        g.strokePath (path, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved));
        g.setColour (juce::Colour (0xff7dffb2));
        g.strokePath (path, juce::PathStrokeType (1.45f, juce::PathStrokeType::curved));

        // Tiny output meter on the right.
        const auto meter = screen.removeFromRight (static_cast<float> (meterW));
        const float level = juce::jlimit (0.0f, 1.0f, processor.getOutputMeter());
        const float levelDb = juce::Decibels::gainToDecibels (level, -60.0f);
        const float norm = juce::jlimit (0.0f, 1.0f, (levelDb + 48.0f) / 48.0f);
        g.setColour (juce::Colour (0xff020605));
        g.fillRoundedRectangle (meter.reduced (1.0f), 2.0f);
        const float h = meter.getHeight() * norm;
        if (h > 0.5f)
        {
            juce::ColourGradient led (juce::Colour (0xff5ee889), meter.getX(), meter.getBottom(),
                                      juce::Colour (0xffff5b45), meter.getX(), meter.getY(), false);
            led.addColour (0.72, juce::Colour (0xffffc44d));
            g.setGradientFill (led);
            g.fillRoundedRectangle (meter.getX() + 1.5f, meter.getBottom() - h - 1.5f,
                                    meter.getWidth() - 3.0f, h, 1.5f);
        }

        // Bezel highlight and label.
        g.setColour (juce::Colour (0xff93a3aa).withAlpha (0.5f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (kCream.withAlpha (0.58f));
        g.setFont (panelFont (8.0f, true));
        g.drawText ("OSC / LEVEL", screen.withTrimmedRight (14.0f).removeFromTop (11.0f).toNearestInt(),
                    juce::Justification::topRight, false);
    }

private:
    void timerCallback() override { repaint(); }

    SH101CloneAudioProcessor& processor;
};

// =============================================================================
// Editor
// =============================================================================
SH101CloneAudioProcessorEditor::SH101CloneAudioProcessorEditor (SH101CloneAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    lookAndFeel = std::make_unique<LookAndFeel>();
    setLookAndFeel (lookAndFeel.get());

    const auto defaultAccent = kOutAccent;

    auto& lnf = *lookAndFeel;

    // ---- LFO ---------------------------------------------------------------
    addRotary (ParamIDs::lfoRate, "RATE", 44.0f, 136.0f, 64.0f, kLfoAccent);
    addChoice (ParamIDs::lfoWave, "WAVE", 128.0f, 146.0f, 108.0f, kLfoAccent);
    addRotary (ParamIDs::lfoPitch, "TO VCO", 43.0f, 218.0f, 58.0f, kLfoAccent);
    addRotary (ParamIDs::lfoFilter, "TO VCF", 141.0f, 218.0f, 58.0f, kLfoAccent);

    // ---- VCO ---------------------------------------------------------------
    addChoice (ParamIDs::vcoRange, "RANGE", 270.0f, 146.0f, 108.0f, kVcoAccent);
    addChoice (ParamIDs::pwmMode, "PWM MODE", 396.0f, 146.0f, 112.0f, kVcoAccent);
    addRotary (ParamIDs::vcoTune, "TUNE", 278.0f, 200.0f, 56.0f, kVcoAccent);
    addRotary (ParamIDs::vcoPulseWidth, "PW / PWM", 362.0f, 200.0f, 56.0f, kVcoAccent);
    addRotary (ParamIDs::drift, "DRIFT", 446.0f, 200.0f, 56.0f, kVcoAccent);

    // ---- Source mixer ------------------------------------------------------
    addFader (ParamIDs::mixPulse, "PULSE", 570.0f, 148.0f, 174.0f, 40.0f, kMixAccent);
    addFader (ParamIDs::mixSaw,   "SAW",   612.0f, 148.0f, 174.0f, 40.0f, kMixAccent);
    addFader (ParamIDs::mixSub,   "SUB",   654.0f, 148.0f, 174.0f, 40.0f, kMixAccent);
    addFader (ParamIDs::mixNoise, "NOISE", 696.0f, 148.0f, 174.0f, 40.0f, kMixAccent);
    addChoice (ParamIDs::subMode, "SUB WAVE", 740.0f, 160.0f, 112.0f, kMixAccent);
    addRotary (ParamIDs::noiseColor, "NOISE COLOR", 764.0f, 218.0f, 60.0f, kMixAccent);

    // ---- VCF ---------------------------------------------------------------
    addRotary (ParamIDs::filterCutoff, "CUTOFF", 888.0f, 138.0f, 54.0f, kFilterAccent);
    addRotary (ParamIDs::filterRes, "RESONANCE", 960.0f, 138.0f, 54.0f, kFilterAccent);
    addRotary (ParamIDs::filterEnvAmt, "ENV AMT", 1032.0f, 138.0f, 54.0f, kFilterAccent);
    addRotary (ParamIDs::filterLfoAmt, "LFO AMT", 1104.0f, 138.0f, 54.0f, kFilterAccent);
    addRotary (ParamIDs::filterDrive, "DRIVE", 912.0f, 222.0f, 54.0f, kFilterAccent);
    addRotary (ParamIDs::filterBassComp, "BASS COMP", 1004.0f, 222.0f, 54.0f, kFilterAccent);
    addRotary (ParamIDs::filterKeyTrack, "KEY TRACK", 1096.0f, 222.0f, 54.0f, kFilterAccent);

    // ---- Envelope / VCA ----------------------------------------------------
    addFader (ParamIDs::envAttack,  "ATTACK",  58.0f, 454.0f, 148.0f, 46.0f, kEnvAccent);
    addFader (ParamIDs::envDecay,   "DECAY",   120.0f, 454.0f, 148.0f, 46.0f, kEnvAccent);
    addFader (ParamIDs::envSustain, "SUSTAIN", 182.0f, 454.0f, 148.0f, 46.0f, kEnvAccent);
    addFader (ParamIDs::envRelease, "RELEASE", 244.0f, 454.0f, 148.0f, 46.0f, kEnvAccent);
    addChoice (ParamIDs::vcaMode, "VCA MODE", 298.0f, 454.0f, 124.0f, kEnvAccent);

    // ---- Glide / bend / mono ----------------------------------------------
    addRotary (ParamIDs::glideTime, "GLIDE", 486.0f, 476.0f, 64.0f, kGlideAccent);
    addChoice (ParamIDs::bendRange, "BEND RANGE", 588.0f, 454.0f, 110.0f, kGlideAccent);
    addChoice (ParamIDs::monoMode, "MONO MODE", 588.0f, 512.0f, 110.0f, kGlideAccent);

    // ---- Arpeggiator -------------------------------------------------------
    addToggle (ParamIDs::arpOn, "ARP ON", 736.0f, 436.0f, 86.0f, 28.0f);
    addChoice (ParamIDs::arpMode, "MODE", 838.0f, 454.0f, 142.0f, kArpAccent);
    addChoice (ParamIDs::arpRate, "RATE", 736.0f, 512.0f, 100.0f, kArpAccent);
    addChoice (ParamIDs::arpOctaves, "OCTAVES", 850.0f, 512.0f, 130.0f, kArpAccent);
    addRotary (ParamIDs::arpGate, "GATE", 736.0f, 568.0f, 48.0f, kArpAccent);

    // ---- Master ------------------------------------------------------------
    addRotary (ParamIDs::masterVolume, "MASTER", 1032.0f, 460.0f, 76.0f, kOutAccent);

    // Tint the arp toggle LED with the section accent.
    if (! toggles.empty())
        toggles.front()->button->setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffb3472d));

    presetLabel = std::make_unique<juce::Label> ("PRESET", "PRESET");
    presetLabel->setFont (panelFont (9.5f, true));
    presetLabel->setColour (juce::Label::textColourId, kCream);
    presetLabel->setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (*presetLabel);

    presetBox = std::make_unique<juce::ComboBox>();
    presetBox->setWantsKeyboardFocus (false);
    for (int i = 0; i < processor.getNumFactoryPresets(); ++i)
        presetBox->addItem (processor.getFactoryPresetName (i), i + 1);
    presetBox->setSelectedId (1, juce::dontSendNotification);
    presetBox->onChange = [this]
    {
        processor.loadFactoryPreset (presetBox->getSelectedId() - 1);
    };
    addAndMakeVisible (*presetBox);

    scopeDisplay = std::make_unique<ScopeDisplay> (processor);
    addAndMakeVisible (*scopeDisplay);

    (void) lnf;
    (void) defaultAccent;

    setResizable (true, true);
    setResizeLimits (840, 462, 1800, 990);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (kDesignWidth / kDesignHeight);

    setSize (1200, 660);
}

SH101CloneAudioProcessorEditor::~SH101CloneAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

// =============================================================================
// Control factories
// =============================================================================
void SH101CloneAudioProcessorEditor::addRotary (const juce::String& paramID, const juce::String& text,
                                                float x, float y, float size, juce::Colour accent)
{
    auto k = std::make_unique<Knob>();
    k->slider = std::make_unique<juce::Slider>();
    k->slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k->slider->setPopupDisplayEnabled (true, true, this);
    k->slider->setColour (juce::Slider::rotarySliderFillColourId, accent);
    k->slider->setColour (juce::Slider::textBoxTextColourId, kCream);
    k->slider->setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff141b20));
    k->slider->setWantsKeyboardFocus (false);

    if (auto* p = processor.apvts.getParameter (paramID))
    {
        k->slider->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, paramID, *k->slider);
    }

    k->label = std::make_unique<juce::Label> (text, text);
    k->label->setJustificationType (juce::Justification::centred);
    k->label->setFont (panelFont (10.0f, true));
    k->label->setColour (juce::Label::textColourId, kInk);
    k->label->setInterceptsMouseClicks (false, false);

    k->sliderBounds = { x, y, size, size };
    k->labelBounds  = { x - 15.0f, y + size + 0.5f, size + 30.0f, 15.0f };

    addAndMakeVisible (*k->slider);
    addAndMakeVisible (*k->label);
    knobs.push_back (std::move (k));
}

void SH101CloneAudioProcessorEditor::addFader (const juce::String& paramID, const juce::String& text,
                                               float centreX, float y, float height, float width,
                                               juce::Colour accent)
{
    auto f = std::make_unique<Fader>();
    f->slider = std::make_unique<juce::Slider>();
    f->slider->setSliderStyle (juce::Slider::LinearVertical);
    f->slider->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    f->slider->setPopupDisplayEnabled (true, true, this);
    f->slider->setColour (juce::Slider::rotarySliderFillColourId, accent);
    f->slider->setColour (juce::Slider::textBoxTextColourId, kCream);
    f->slider->setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff141b20));
    f->slider->setWantsKeyboardFocus (false);

    if (auto* p = processor.apvts.getParameter (paramID))
    {
        f->slider->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        f->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, paramID, *f->slider);
    }

    f->label = std::make_unique<juce::Label> (text, text);
    f->label->setJustificationType (juce::Justification::centred);
    f->label->setFont (panelFont (10.0f, true));
    f->label->setColour (juce::Label::textColourId, kInk);
    f->label->setInterceptsMouseClicks (false, false);

    f->sliderBounds = { centreX - width * 0.5f, y, width, height };
    f->labelBounds  = { centreX - 34.0f, y - 18.0f, 68.0f, 15.0f };

    addAndMakeVisible (*f->slider);
    addAndMakeVisible (*f->label);
    faders.push_back (std::move (f));
}

void SH101CloneAudioProcessorEditor::addChoice (const juce::String& paramID, const juce::String& text,
                                                float x, float y, float width, juce::Colour accent)
{
    auto c = std::make_unique<Choice>();
    c->box = std::make_unique<juce::ComboBox>();
    c->box->setWantsKeyboardFocus (false);
    c->box->setColour (juce::Slider::rotarySliderFillColourId, accent);
    c->box->setMouseClickGrabsKeyboardFocus (false);

    // The items must exist before the attachment is created: the attachment
    // maps the parameter value onto the ComboBox item index.
    if (auto* param = processor.apvts.getParameter (paramID))
    {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
            c->box->addItemList (choice->getAllValueStrings(), 1);

        c->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.apvts, paramID, *c->box);
    }

    c->label = std::make_unique<juce::Label> (text, text);
    c->label->setJustificationType (juce::Justification::centredLeft);
    c->label->setFont (panelFont (9.5f, true));
    c->label->setColour (juce::Label::textColourId, kInk.withAlpha (0.82f));
    c->label->setInterceptsMouseClicks (false, false);

    c->boxBounds   = { x, y, width, 24.0f };
    c->labelBounds = { x + 1.0f, y - 16.0f, width - 2.0f, 14.0f };

    addAndMakeVisible (*c->box);
    addAndMakeVisible (*c->label);
    choices.push_back (std::move (c));
}

void SH101CloneAudioProcessorEditor::addToggle (const juce::String& paramID, const juce::String& text,
                                                float x, float y, float width, float height)
{
    auto t = std::make_unique<Toggle>();
    t->button = std::make_unique<juce::ToggleButton> (text);
    t->button->setWantsKeyboardFocus (false);
    t->button->setColour (juce::ToggleButton::textColourId, kCream);
    t->button->setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffb3472d));
    t->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, paramID, *t->button);
    t->bounds = { x, y, width, height };
    addAndMakeVisible (*t->button);
    toggles.push_back (std::move (t));
}

// =============================================================================
// Layout
// =============================================================================
juce::Rectangle<int> SH101CloneAudioProcessorEditor::toScreen (float x, float y, float w, float h) const
{
    return juce::Rectangle<int> (juce::roundToInt (offsetX + x * scale),
                                 juce::roundToInt (offsetY + y * scale),
                                 juce::jmax (1, juce::roundToInt (w * scale)),
                                 juce::jmax (1, juce::roundToInt (h * scale)));
}

void SH101CloneAudioProcessorEditor::resized()
{
    scale = juce::jmin (static_cast<float> (getWidth()) / kDesignWidth,
                        static_cast<float> (getHeight()) / kDesignHeight);
    offsetX = (static_cast<float> (getWidth()) - kDesignWidth * scale) * 0.5f;
    offsetY = (static_cast<float> (getHeight()) - kDesignHeight * scale) * 0.5f;

    for (auto& k : knobs)
    {
        k->slider->setBounds (toScreen (k->sliderBounds.getX(), k->sliderBounds.getY(),
                                        k->sliderBounds.getWidth(), k->sliderBounds.getHeight()));
        k->label->setBounds (toScreen (k->labelBounds.getX(), k->labelBounds.getY(),
                                       k->labelBounds.getWidth(), k->labelBounds.getHeight()));
    }
    for (auto& f : faders)
    {
        f->slider->setBounds (toScreen (f->sliderBounds.getX(), f->sliderBounds.getY(),
                                        f->sliderBounds.getWidth(), f->sliderBounds.getHeight()));
        f->label->setBounds (toScreen (f->labelBounds.getX(), f->labelBounds.getY(),
                                       f->labelBounds.getWidth(), f->labelBounds.getHeight()));
    }
    for (auto& c : choices)
    {
        c->box->setBounds (toScreen (c->boxBounds.getX(), c->boxBounds.getY(),
                                     c->boxBounds.getWidth(), c->boxBounds.getHeight()));
        c->label->setBounds (toScreen (c->labelBounds.getX(), c->labelBounds.getY(),
                                       c->labelBounds.getWidth(), c->labelBounds.getHeight()));
    }
    for (auto& t : toggles)
        t->button->setBounds (toScreen (t->bounds.getX(), t->bounds.getY(),
                                        t->bounds.getWidth(), t->bounds.getHeight()));

    if (presetLabel != nullptr)
        presetLabel->setBounds (toScreen (900.0f, 24.0f, 220.0f, 14.0f));
    if (presetBox != nullptr)
        presetBox->setBounds (toScreen (900.0f, 40.0f, 220.0f, 22.0f));

    if (scopeDisplay != nullptr)
        scopeDisplay->setBounds (toScreen (872.0f, 10.0f, 312.0f, 58.0f));
}

void SH101CloneAudioProcessorEditor::timerCallback()
{
    // ScopeDisplay repaints itself at 30 Hz. Nothing else needs a timer.
}

// =============================================================================
// Painting
// =============================================================================
void SH101CloneAudioProcessorEditor::paintSection (juce::Graphics& g, juce::Rectangle<float> r,
                                                   const juce::String& title, juce::Colour fill,
                                                   juce::Colour accent)
{
    // Drop shadow.
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillRoundedRectangle (r.translated (1.5f, 2.5f), 7.0f);

    juce::ColourGradient grad (fill.brighter (0.16f), r.getX(), r.getY(),
                               fill.darker (0.10f), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 7.0f);

    // Title strip, clipped to the rounded rectangle.
    juce::Path clip;
    clip.addRoundedRectangle (r, 7.0f);
    g.saveState();
    g.reduceClipRegion (clip);
    g.setColour (fill.darker (0.40f));
    g.fillRect (r.withHeight (24.0f));
    g.setColour (accent.brighter (0.55f));
    g.fillRect (r.getX(), r.getY(), 5.0f, 24.0f);
    g.setColour (kCream);
    g.setFont (panelFont (11.5f, true));
    g.drawText (title, r.getX() + 13.0f, r.getY() + 3.0f, r.getWidth() - 20.0f, 18.0f,
                juce::Justification::centredLeft, false);
    g.restoreState();

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawLine (r.getX() + 7.0f, r.getY() + 24.0f, r.getRight() - 7.0f, r.getY() + 24.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.34f));
    g.drawRoundedRectangle (r.reduced (0.8f), 7.0f, 1.2f);
}

void SH101CloneAudioProcessorEditor::paintPanel (juce::Graphics& g)
{
    const auto full = juce::Rectangle<float> (0.0f, 0.0f, kDesignWidth, kDesignHeight);

    // Main brushed metal / silver-blue panel.
    juce::ColourGradient panelGrad (kPanelTop, 0.0f, 0.0f, kPanelBottom, 0.0f, kDesignHeight, false);
    panelGrad.addColour (0.45, juce::Colour (0xffa8b4b9));
    g.setGradientFill (panelGrad);
    g.fillRect (full);

    // Subtle brushed vertical grain.
    for (int i = 0; i < 120; ++i)
    {
        const float x = 8.0f + static_cast<float> (i) * 10.0f;
        g.setColour (juce::Colours::white.withAlpha ((i % 3 == 0) ? 0.035f : 0.018f));
        g.drawVerticalLine (static_cast<int> (x), 82.0f, kDesignHeight - 22.0f);
    }

    // Dark header band.
    juce::ColourGradient headerGrad (kHeaderTop, 0.0f, 0.0f, kHeaderBottom, 0.0f, 80.0f, false);
    g.setGradientFill (headerGrad);
    g.fillRect (0.0f, 0.0f, kDesignWidth, 80.0f);
    g.setColour (juce::Colour (0xffd27a3a));
    g.fillRect (0.0f, 78.0f, kDesignWidth, 2.0f);
    g.setColour (juce::Colour (0xffe7b16a).withAlpha (0.55f));
    g.fillRect (0.0f, 76.0f, 410.0f, 2.0f);

    // Brand and model lettering.
    g.setColour (kCream);
    g.setFont (panelFont (28.0f, true));
    g.drawText ("SH-101 CLONE", 26.0f, 10.0f, 430.0f, 34.0f, juce::Justification::centredLeft, false);
    g.setColour (juce::Colour (0xffe7b16a));
    g.setFont (panelFont (9.0f, true));
    g.drawText ("CUSTOM DSP  /  MONOPHONIC ANALOGUE MODEL  /  VST3 - AU", 29.0f, 46.0f, 620.0f, 16.0f,
                juce::Justification::centredLeft, false);

    // Small vintage badge.
    const juce::Rectangle<float> badge (690.0f, 17.0f, 152.0f, 42.0f);
    g.setColour (juce::Colour (0xff11191e));
    g.fillRoundedRectangle (badge, 5.0f);
    g.setColour (juce::Colour (0xffc7d1d3).withAlpha (0.5f));
    g.drawRoundedRectangle (badge.reduced (0.6f), 5.0f, 1.0f);
    g.setColour (juce::Colour (0xfff0c27a));
    g.setFont (panelFont (8.0f, true));
    g.drawText ("4x OVERSAMPLED", badge.withTrimmedTop (5.0f).withHeight (12.0f).toNearestInt(),
                juce::Justification::centred, false);
    g.setColour (kCream.withAlpha (0.85f));
    g.setFont (panelFont (9.0f, true));
    g.drawText ("ZDF LADDER  -  POLYBLEP VCO", badge.withTrimmedTop (18.0f).withHeight (16.0f).toNearestInt(),
                juce::Justification::centred, false);

    // Section blocks.
    paintSection (g, { 16.0f, 88.0f, 226.0f, 300.0f }, "LFO", kLfoColour, kLfoAccent);
    paintSection (g, { 254.0f, 88.0f, 272.0f, 300.0f }, "VCO", kVcoColour, kVcoAccent);
    paintSection (g, { 538.0f, 88.0f, 326.0f, 300.0f }, "SOURCE MIXER", kMixColour, kMixAccent);
    paintSection (g, { 876.0f, 88.0f, 326.0f, 300.0f }, "VCF  /  24 dB LOW PASS", kFilterColour, kFilterAccent);
    paintSection (g, { 16.0f, 398.0f, 430.0f, 248.0f }, "ENVELOPE  /  VCA", kEnvColour, kEnvAccent);
    paintSection (g, { 458.0f, 398.0f, 250.0f, 248.0f }, "GLIDE  /  BEND", kGlideColour, kGlideAccent);
    paintSection (g, { 720.0f, 398.0f, 278.0f, 248.0f }, "ARPEGGIATOR  /  TEMPO SYNC", kArpColour, kArpAccent);
    paintSection (g, { 1010.0f, 398.0f, 174.0f, 248.0f }, "MASTER", kOutColour, kOutAccent);

    // Hints and small technical legends printed on the panel.
    g.setColour (kInk.withAlpha (0.62f));
    g.setFont (panelFont (8.0f, true));
    g.drawText ("PWM: LFO OR EG, DEPTH BY PW / PWM", 30.0f, 340.0f, 200.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("TRI / SQR / S&H / NOISE", 30.0f, 354.0f, 200.0f, 13.0f, juce::Justification::centred, false);

    g.drawText ("BAND-LIMITED SAW + PULSE  /  SUB FROM VCO WRAPS", 262.0f, 340.0f, 256.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("ANALOGUE PITCH + PW DRIFT", 262.0f, 354.0f, 256.0f, 13.0f, juce::Justification::centred, false);

    g.drawText ("4013-STYLE SUB  /  4 SOURCES", 546.0f, 338.0f, 310.0f, 13.0f, juce::Justification::centred, false);

    g.drawText ("ZDF 4-POLE LADDER  /  SOFT SATURATION PER STAGE", 884.0f, 340.0f, 292.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("SELF-OSCILLATION ABOVE RES 1.00", 884.0f, 354.0f, 292.0f, 13.0f, juce::Justification::centred, false);

    g.drawText ("ONE SHARED ADSR  /  1.5 ms - 10 s", 24.0f, 614.0f, 408.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("ONE SHARED EG", 298.0f, 512.0f, 124.0f, 14.0f, juce::Justification::centred, false);
    g.drawText ("EG -> VCF CUTOFF", 290.0f, 530.0f, 140.0f, 14.0f, juce::Justification::centred, false);
    g.drawText ("ENV / GATE -> VCA", 290.0f, 548.0f, 140.0f, 14.0f, juce::Justification::centred, false);
    g.drawText ("ATTACK  /  DECAY  /  SUSTAIN  /  RELEASE", 24.0f, 630.0f, 408.0f, 13.0f, juce::Justification::centred, false);

    g.drawText ("95% GLIDE IN SET TIME", 468.0f, 594.0f, 230.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("LEGATO = SMOOTH SLIDE", 468.0f, 610.0f, 230.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("RETRIGGER = NEW ENVELOPE", 468.0f, 626.0f, 230.0f, 13.0f, juce::Justification::centred, false);

    g.drawText ("HOLD KEYS  /  CLOCK FROM HOST BPM", 806.0f, 584.0f, 180.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("UP / DOWN / UP-DN / RANDOM", 806.0f, 598.0f, 180.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("ARP OFF = NORMAL MONO PLAY", 800.0f, 620.0f, 190.0f, 13.0f, juce::Justification::centred, false);

    g.drawText ("TRUE MONO OUTPUT", 1024.0f, 574.0f, 146.0f, 13.0f, juce::Justification::centred, false);
    g.drawText ("SOFT LIMIT AT -0.3 dB", 1024.0f, 590.0f, 146.0f, 13.0f, juce::Justification::centred, false);

    // Footer rule and text.
    g.setColour (juce::Colour (0xff18232a).withAlpha (0.38f));
    g.drawHorizontalLine (650, 18.0f, kDesignWidth - 18.0f);
    g.setColour (kInk.withAlpha (0.72f));
    g.setFont (panelFont (8.0f, true));
    g.drawText ("SH-101 CLONE 1.0  /  CUSTOM DSP  /  REAL-TIME SAFE DSP  /  4x OVERSAMPLING",
                20.0f, 650.0f, 700.0f, 10.0f, juce::Justification::centredLeft, false);
    g.drawText ("NOT AFFILIATED WITH ROLAND  /  BUILT WITH JUCE 8",
                760.0f, 650.0f, 420.0f, 10.0f, juce::Justification::centredRight, false);

    // Corner screws.
    auto drawScrew = [&g] (float cx, float cy)
    {
        g.setColour (juce::Colours::black.withAlpha (0.38f));
        g.fillEllipse (cx - 5.0f, cy - 4.2f, 10.0f, 10.0f);
        juce::ColourGradient screw (juce::Colour (0xffc6d0d2), cx - 2.0f, cy - 2.0f,
                                    juce::Colour (0xff5e6b71), cx + 2.0f, cy + 2.5f, false);
        g.setGradientFill (screw);
        g.fillEllipse (cx - 4.2f, cy - 4.2f, 8.4f, 8.4f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawLine (cx - 2.8f, cy - 2.4f, cx + 2.8f, cy + 2.4f, 1.2f);
    };
    drawScrew (10.0f, 88.0f);
    drawScrew (1190.0f, 88.0f);
    drawScrew (10.0f, 650.0f);
    drawScrew (1190.0f, 650.0f);

    // Outer frame.
    g.setColour (juce::Colour (0xff0e151a));
    g.drawRect (full.reduced (0.5f), 1.0f);
}

void SH101CloneAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Fill outside the design rectangle when the window is wider than 16:9-ish.
    g.fillAll (juce::Colour (0xff141b20));

    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale (scale).translated (offsetX, offsetY));
    paintPanel (g);
}
