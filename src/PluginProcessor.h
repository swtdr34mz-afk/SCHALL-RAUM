/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* SCHALL&RAUM as a plugin (VST3, AU on the Mac, LV2 and VST3 on Linux) and a standalone app: the engine
 * (dsp/schallraum.h), its parameters for the host (every one automatable, saved with the project), the presets as the
 * host's programs and the user's own (SAVE), MIDI in (CC 74 moves the post filter's high cut around its knob). */
#pragma once
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "schallraum.h"
#include "presets.h"

class SrProcessor : public juce::AudioProcessor
{
public:
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    SrProcessor();
    ~SrProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    void reset() override;

    juce::AudioProcessorParameter *getBypassParameter() const override { return params[P_BYPASS]; }
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SCHALL&RAUM"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override { return SR_NPRESETS + (int)userPresets.size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the user's own presets (SAVE): files in Documents/SCHALL&RAUM/Presets, after the factory ones */
    struct UserPreset { juce::String name; std::vector<float> v; };
    std::vector<UserPreset> userPresets;
    static juce::File userFolder();
    void loadUserPresets();
    int savePreset(const juce::String &name);

    juce::AudioProcessorValueTreeState apvts;
    static juce::String paramId(int i);
    juce::RangedAudioParameter *param(int i) const { return params[(size_t)i]; }
    float value(int i) const { auto *p = params[(size_t)i]; return p->convertFrom0to1(p->getValue()); }
    void setValue(int i, float v);          /* (from the panel: notifies the host) */

    std::atomic<float> uiScale{ -1.0f };     /* the window's size, saved with the project; -1: never set */
    static float lastScale();
    static void rememberScale(float s);

    /* for the panel (written each block) */
    std::atomic<float> grDb{ 0.0f }, harm{ 0.0f }, inLevel{ 0.0f }, outLevel{ 0.0f }, tank{ 0.0f }, hold{ 0.0f };

private:
    sr_t *engine = nullptr;
    std::vector<juce::RangedAudioParameter *> params;
    std::vector<std::atomic<float> *> raw;
    std::vector<float> sent;
    std::vector<float> monoL, monoR;
    int program = 0;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void sendParams(bool all);
    void applyPreset(const std::vector<float> &v);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SrProcessor)
};

juce::String srValueText(int i, float v);
juce::String srParamName(int i);
