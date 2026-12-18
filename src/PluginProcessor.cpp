/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include "SwtdFolder.h"

/* ------------------------------------------------------------------------------- parameters --- */
juce::String srValueText(int i, float v)
{
    char t[40];
    sr_value_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}
juce::String srParamName(int i) { return juce::String(sr_param_info(i)->name); }

/* the ids the host keeps in its automation (never to change) */
juce::String SrProcessor::paramId(int i)
{
    static const char *const ids[SR_NPARAM] = { "pre_low", "pre_high", "predelay", "room", "decay", "damping", "modulation",
                                                "shimmer", "shimmer_pitch", "hold", "post_low", "post_high", "width",
                                                "harmonics", "focus", "color", "ring", "compression", "comp_speed", "mix", "output", "bypass" };
    return ids[i];
}

juce::AudioProcessorValueTreeState::ParameterLayout SrProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < SR_NPARAM; i++) {
        const sr_param_t *d = sr_param_info(i);
        juce::ParameterID id{ paramId(i), 1 };
        auto name = srParamName(i);
        if (d->kind == PK_CHOICE) {
            juce::StringArray ch;
            for (int k = 0; k < d->count; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, name, ch, (int)d->def));
        } else if (i == P_BYPASS) {
            layout.add(std::make_unique<juce::AudioParameterBool>(id, name, false));
        } else if (d->kind == PK_SWITCH) {
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray{ "OFF", "ON" }, d->def > 0.5f ? 1 : 0));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, name, juce::NormalisableRange<float>(0.0f, 1.0f), d->def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return srValueText(i, v); })));
        }
    }
    return layout;
}

SrProcessor::SrProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SCHALLRAUM", createLayout())
{
    sent.assign((size_t)SR_NPARAM, -100.0f);
    for (int i = 0; i < SR_NPARAM; i++) {
        params.push_back(apvts.getParameter(paramId(i)));
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
    }
    engine = sr_new(44100.0f);
    uiScale.store(lastScale());
    loadUserPresets();
}

SrProcessor::~SrProcessor() { sr_free(engine); }

/* the size last used, in Documents/SCHALL&RAUM/settings.xml: a new instance opens at it */
static juce::File settingsFile() { return SrProcessor::userFolder().getChildFile("settings.xml"); }
juce::File SrProcessor::userFolder()
{
    return swtd::folder::of("SCHALL&RAUM");
}
float SrProcessor::lastScale()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile()))
        if (xml->hasAttribute("uiScale"))
            return (float)juce::jlimit(0.35, 1.5, xml->getDoubleAttribute("uiScale"));
    return -1.0f;
}
void SrProcessor::rememberScale(float s)
{
    if (s <= 0.0f) return;
    juce::XmlElement xml("SRSETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    xml.setAttribute("uiScale", (double)juce::jlimit(0.35f, 1.5f, s));
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

bool SrProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto out = layouts.getMainOutputChannelSet(), in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    if (in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono()) return false;
    return !(in == juce::AudioChannelSet::stereo() && out == juce::AudioChannelSet::mono());
}

void SrProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sendParams(true);
    sr_set_rate(engine, (float)(sampleRate > 0 ? sampleRate : 44100.0));
    monoL.assign((size_t)juce::jmax(1, samplesPerBlock), 0.0f);
    monoR.assign((size_t)juce::jmax(1, samplesPerBlock), 0.0f);
    std::fill(sent.begin(), sent.end(), -100.0f);
    sendParams(true);
}

void SrProcessor::reset() { sr_reset(engine); }

void SrProcessor::sendParams(bool all)
{
    for (int i = 0; i < SR_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[(size_t)i]) { sr_param(engine, i, v); sent[(size_t)i] = v; }
    }
}

void SrProcessor::setValue(int i, float v)
{
    auto *p = params[(size_t)i];
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.0f, sr_param_max(i), v)));
}

void SrProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels();
    if ((int)monoL.size() < n) { monoL.resize((size_t)n); monoR.resize((size_t)n); }
    sendParams(false);
    float *l = buffer.getWritePointer(0);
    float *r = outs > 1 ? buffer.getWritePointer(1) : monoR.data();
    const float *il = buffer.getReadPointer(0);
    const float *ir = ins > 1 ? buffer.getReadPointer(1) : il;
    /* the MIDI between the samples it arrives at (CC 74) */
    int pos = 0;
    auto renderTo = [&](int end) {
        if (end <= pos) return;
        sr_process(engine, il + pos, ir + pos, l + pos, r + pos, end - pos);
        pos = end;
    };
    for (const auto meta : midi) {
        auto m = meta.getMessage();
        if (!m.isController()) continue;
        renderTo(juce::jlimit(0, n, meta.samplePosition));
        sr_cc(engine, m.getControllerNumber(), (float)m.getControllerValue() / 127.0f);
    }
    renderTo(n);
    if (outs == 1) for (int i = 0; i < n; i++) l[i] = 0.5f * (l[i] + r[i]);
    for (int c = 2; c < outs; c++) buffer.clear(c, 0, n);
    midi.clear();

    grDb.store(sr_gr_db(engine));
    harm.store(sr_harm_level(engine));
    inLevel.store(sr_in_level(engine));
    outLevel.store(sr_out_level(engine));
    tank.store(sr_tank_level(engine));
    hold.store(sr_hold_amount(engine));
}

/* -------------------------------------------------------------------------------- programs --- */
void SrProcessor::applyPreset(const std::vector<float> &v)
{
    for (int i = 0; i < SR_NPARAM; i++) {
        if (i == P_HOLD || i == P_BYPASS) continue;   /* (a preset never freezes the tank, nor switches the pedal) */
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
}

void SrProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    program = index;
    std::vector<float> v((size_t)SR_NPARAM);
    if (index < SR_NPRESETS) sr_preset(index, v.data());
    else v = userPresets[(size_t)(index - SR_NPRESETS)].v;
    applyPreset(v);
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

const juce::String SrProcessor::getProgramName(int index)
{
    if (index >= 0 && index < SR_NPRESETS) return SR_PRESETS[index].name;
    if (index >= SR_NPRESETS && index < getNumPrograms()) return userPresets[(size_t)(index - SR_NPRESETS)].name;
    return {};
}

void SrProcessor::loadUserPresets()
{
    userPresets.clear();
    auto files = userFolder().getChildFile("Presets").findChildFiles(juce::File::findFiles, false, "*.srp");
    files.sort();
    std::vector<float> def((size_t)SR_NPARAM);
    sr_preset(0, def.data());
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f)) {
            if (!xml->hasTagName("SCHALLRAUMPRESET")) continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize((size_t)SR_NPARAM);
            for (int i = 0; i < SR_NPARAM; i++)
                u.v[(size_t)i] = juce::jlimit(0.0f, sr_param_max(i), (float)xml->getDoubleAttribute(paramId(i), def[(size_t)i]));
            userPresets.push_back(std::move(u));
        }
}

int SrProcessor::savePreset(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, 18);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("SCHALLRAUMPRESET");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    for (int i = 0; i < SR_NPARAM; i++) xml.setAttribute(paramId(i), (double)value(i));
    auto folder = userFolder().getChildFile("Presets");
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".srp"))) return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = SR_NPRESETS + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
void SrProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", program);
    xml->setAttribute("uiScale", (double)uiScale.load());
    copyXmlToBinary(*xml, dest);
}

void SrProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    program = juce::jlimit(0, getNumPrograms() - 1, xml->getIntAttribute("program", 0));
    double v = xml->getDoubleAttribute("uiScale", (double)lastScale());
    uiScale.store(v > 0.0 ? (float)juce::jlimit(0.35, 1.5, v) : -1.0f);
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<sr_ui::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *SrProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new SrEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new SrProcessor(); }
