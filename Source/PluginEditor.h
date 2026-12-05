#pragma once
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include "FLDarkMetalLookAndFeel.h"

class ConsoleLinkAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ConsoleLinkAudioProcessorEditor(ConsoleLinkAudioProcessor&);
    ~ConsoleLinkAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void parentHierarchyChanged() override;
private:
    consoleSkin::Look look;
    juce::Component canvas;
    class OutputMeter final : public juce::Component
    {
    public:
        explicit OutputMeter(ConsoleLinkAudioProcessor& p) : processor(p)
        {
            setTooltipText(); displayRms = { p.getOutputRmsDb(0), p.getOutputRmsDb(1) };
        }
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        void tick();
    private:
        void setTooltipText() { setTitle("Output RMS and clip meter"); setDescription("RMS 300 ms, reference -18 dBFS. Click CLIP to reset."); }
        ConsoleLinkAudioProcessor& processor;
        std::array<float, 2> displayRms { -60, -60 };
        std::array<float, 2> displayPeak { -60, -60 };
        float correlation = 0;
        uint64_t lastSequence = 0;
        uint32_t lastActivity = juce::Time::getMillisecondCounter();
    } meter;
    class HeatDensityMeter final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        void paint(juce::Graphics&) override;
        float activity = 0;
    } heatMeter;
    void timerCallback() override;
    void updateMode();
    void showSetupMenu();
    void setParameter(const char*, float);
    void useSoftwareRenderer();
    ConsoleLinkAudioProcessor& processor;
    juce::ComboBox mode, channelId, group, quality;
    juce::Slider trim, tolerance, globalTolerance, heatDrive, heatTone;
    juce::ToggleButton heatAutoGain { "AUTO GAIN" };
    juce::ToggleButton heatBypass { "BYPASS" }, heatExclude { "HEAT BYPASS" };
    juce::ToggleButton bypassAll { "BYPASS ALL" }, lrLink { "L/R LINK" }, phase { juce::String::charToString(0x00d8) };
    juce::ToggleButton delta { juce::String::charToString(0x0394) }, hpf { "HPF 22 Hz" }, slew { "SLEW" }, cross { "CROSSTALK" }, mono { "MONO" };
    juce::TextButton randomise { "RND" };
    juce::ToggleButton follow { "FOLLOW" };
    juce::TooltipWindow tooltips { this, 700 };
    juce::Label modeLabel, idLabel, groupLabel, trimLabel, toleranceLabel, qualityLabel, globalToleranceLabel, effectiveLabel;
    juce::Label heatDriveLabel, heatToneLabel, heatGainLabel;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ComboAttachment> modeAttachment, idAttachment, groupAttachment, qualityAttachment;
    std::unique_ptr<SliderAttachment> trimAttachment, toleranceAttachment, globalToleranceAttachment;
    std::unique_ptr<SliderAttachment> heatDriveAttachment, heatToneAttachment;
    std::array<std::unique_ptr<ButtonAttachment>, 12> buttonAttachments;
    static constexpr int designHeight() noexcept { return 714; }
    juce::String lastStatus;
    bool buss = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConsoleLinkAudioProcessorEditor)
};
