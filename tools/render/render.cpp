/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHALL&RAUM) */
/* The panel as a picture (for the README, the website and checking the look without a DAW):
 *   sr_render out.png [preset number] [scale] [gain reduction dB] [hold 0/1]                                     */
#include "../../src/PluginEditor.h"
#include <iostream>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "panel.png";
    int preset = argc > 2 ? juce::String(argv[2]).getIntValue() : 0;
    float scale = argc > 3 ? juce::String(argv[3]).getFloatValue() : 1.0f;
    float gr = argc > 4 ? juce::String(argv[4]).getFloatValue() : 4.0f;
    bool hold = argc > 5 && juce::String(argv[5]).getIntValue() != 0;
    {
        SrProcessor proc;
        proc.setCurrentProgram(preset);
        /* (a shot as it is played: the meter moving, the overtones glowing, the levels in) */
        if (proc.value(P_COMP) < 0.01f) proc.setValue(P_COMP, 0.35f);
        if (proc.value(P_HARM) < 0.01f) proc.setValue(P_HARM, 0.3f);
        proc.grDb.store(gr);
        proc.harm.store(0.35f);
        proc.inLevel.store(0.4f);
        proc.outLevel.store(0.5f);
        if (hold) { proc.setValue(P_HOLD, 1.0f); proc.hold.store(1.0f); }
        sr_ui::Panel::clock = [] { return (juce::uint32)100000; };
        SrEditor ed(proc);
        auto &panel = ed.getPanel();
        panel.setTransform({});
        for (int i = 0; i < 60; i++) panel.refresh();
        auto img = panel.createComponentSnapshot(panel.getLocalBounds(), true, scale);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
        f.deleteFile();
        juce::FileOutputStream os(f);
        juce::PNGImageFormat png;
        if (!png.writeImageToStream(img, os)) { std::cerr << "could not write " << out << "\n"; return 1; }
        std::cout << "wrote " << out << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
    }
    return 0;
}
