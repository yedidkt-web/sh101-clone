#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

class SH101CloneAudioProcessor;

class SH101CloneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit SH101CloneAudioProcessorEditor (SH101CloneAudioProcessor&);
    ~SH101CloneAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class LookAndFeel;
    class ScopeDisplay;

    struct Knob
    {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::Rectangle<float> sliderBounds;
        juce::Rectangle<float> labelBounds;
    };

    struct Fader
    {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::Rectangle<float> sliderBounds;
        juce::Rectangle<float> labelBounds;
    };

    struct Choice
    {
        std::unique_ptr<juce::ComboBox> box;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
        juce::Rectangle<float> boxBounds;
        juce::Rectangle<float> labelBounds;
    };

    struct Toggle
    {
        std::unique_ptr<juce::ToggleButton> button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
        juce::Rectangle<float> bounds;
    };

    void timerCallback() override;

    void addRotary (const juce::String& paramID, const juce::String& text,
                    float x, float y, float size, juce::Colour accent);
    void addFader (const juce::String& paramID, const juce::String& text,
                   float centreX, float y, float height, float width, juce::Colour accent);
    void addChoice (const juce::String& paramID, const juce::String& text,
                    float x, float y, float width, juce::Colour accent);
    void addToggle (const juce::String& paramID, const juce::String& text,
                    float x, float y, float width, float height);

    juce::Rectangle<int> toScreen (float x, float y, float w, float h) const;
    void paintPanel (juce::Graphics&);
    void paintSection (juce::Graphics&, juce::Rectangle<float>, const juce::String& title,
                       juce::Colour fill, juce::Colour accent);

    SH101CloneAudioProcessor& processor;

    std::unique_ptr<LookAndFeel> lookAndFeel;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<Fader>> faders;
    std::vector<std::unique_ptr<Choice>> choices;
    std::vector<std::unique_ptr<Toggle>> toggles;
    std::unique_ptr<juce::ComboBox> presetBox;
    std::unique_ptr<juce::Label> presetLabel;
    std::unique_ptr<ScopeDisplay> scopeDisplay;

    static constexpr float kDesignWidth = 1200.0f;
    static constexpr float kDesignHeight = 660.0f;

    float scale = 1.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SH101CloneAudioProcessorEditor)
};
