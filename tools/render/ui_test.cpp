/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* The window's size kept (closed and opened again, with the project, a new instance), the state with the project,
 * the presets, HOLD left alone by a preset, the audio through, and the panel checked: no part overlapping another,
 * none outside its box or off the panel.
 *   sr_ui_test                                                                                                 */
#include "../../src/PluginEditor.h"
#include <cstdio>
#include <cstdlib>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    setenv("SWTD_NO_FIT", "1", 1);   /* the CI screen is small; the size tests check the saved size */
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = sr_ui::Panel::W, H = sr_ui::Panel::H;
    juce::MemoryBlock state;
    {
        SrProcessor proc;
        { SrEditor ed(proc); ed.setSize(W, H); }
        { SrEditor ed(proc); check(ed.getWidth() == W, "opened again: the size it was left at (100 %)"); }
        { SrEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); }
        proc.setValue(P_SHIMMER, 0.44f);
        proc.setValue(P_SHIM_PITCH, (float)SP_TWO_OCT);
        proc.setValue(P_HOLD, 1.0f);
        proc.getStateInformation(state);
    }
    {
        SrProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        SrEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "a project loaded: its size (60 %)");
        check(std::abs(proc.value(P_SHIMMER) - 0.44f) < 1e-3f && (int)proc.value(P_SHIM_PITCH) == SP_TWO_OCT && proc.value(P_HOLD) > 0.5f,
              "a project loaded: its knobs, the pitch, HOLD");
        ed.setSize(W * 9 / 10, H * 9 / 10);
    }
    {
        SrProcessor proc;
        SrEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 9 / 10) <= 2, "a new instance: the size last used (90 %)");
    }
    {
        SrProcessor proc;
        proc.setValue(P_HOLD, 1.0f);
        proc.setCurrentProgram(6);
        check(std::abs(proc.value(P_SHIMMER) - 0.45f) < 1e-3f, "a preset (EISPALAST) brings its shimmer");
        check(proc.value(P_HOLD) > 0.5f, "  and leaves HOLD as it was");
        check(proc.getProgramName(11) == "GLOCKENTURM" && proc.getNumPrograms() >= SR_NPRESETS, "the presets as the host's programs");
    }
    {
        /* the audio: an impulse in, the reverb out, on both sides; CC 74 taken */
        SrProcessor proc;
        proc.setValue(P_MIX, 1.0f);
        proc.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        float pl = 0, pr = 0;
        for (int b = 0; b < 40; b++) {
            buf.clear();
            if (b == 0) { buf.setSample(0, 0, 1.0f); buf.setSample(1, 0, 1.0f); midi.addEvent(juce::MidiMessage::controllerEvent(1, 74, 30), 10); }
            proc.processBlock(buf, midi);
            if (b > 4) { pl = std::max(pl, buf.getMagnitude(0, 0, 512)); pr = std::max(pr, buf.getMagnitude(1, 0, 512)); }
        }
        check(pl > 0.001f && pr > 0.001f, "an impulse: the tail on both sides");
        /* mono in, stereo out */
        auto layout = proc.getBusesLayout();
        layout.inputBuses.getReference(0) = juce::AudioChannelSet::mono();
        check(proc.setBusesLayout(layout), "mono in, stereo out");
    }
    {
        /* the panel: nothing overlaps, everything on the panel, the knobs inside their boxes */
        SrProcessor proc;
        SrEditor ed(proc);
        auto parts = ed.getPanel().parts();
        int bad = 0;
        for (size_t i = 0; i < parts.size(); i++) {
            auto &a = parts[i];
            if (!juce::Rectangle<float>(70, 0, (float)W - 140, (float)H).contains(a.second)) { std::printf("    off the panel: %s\n", a.first.toRawUTF8()); bad++; }
            for (size_t j = i + 1; j < parts.size(); j++) {
                auto &b = parts[j];
                if (a.second.intersects(b.second) && a.second.getIntersection(b.second).getWidth() > 0.5f && a.second.getIntersection(b.second).getHeight() > 0.5f) {
                    std::printf("    overlap: %s / %s\n", a.first.toRawUTF8(), b.first.toRawUTF8());
                    bad++;
                }
            }
        }
        auto sections = ed.getPanel().zoomSections();
        for (auto &a : parts) {
            if (!a.first.startsWith("knob")) continue;
            bool in = false;
            for (auto &s : sections) if (s.area.contains(a.second)) in = true;
            if (!in) { std::printf("    outside its box: %s\n", a.first.toRawUTF8()); bad++; }
        }
        char t[120]; std::snprintf(t, sizeof t, "the panel: %d parts, none overlapping, all in place", (int)parts.size());
        check(bad == 0, t);
        check(sections.size() == 6, "six sections to zoom into");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
