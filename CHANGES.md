# SCHALL&RAUM – changes

The newest first. To release a new version: raise the number in VERSION and put its notes here under
"## <the new number>", each point on one line (the notes go into the Discord post as they are). After the merge into main the release is made by itself (auto-release.yml), the
downloads are built into it, and the website and the Discord post follow.

## 0.1.0
- First version: a stereo reverb with a fixed chain, every part automatable - PRE FILTER (low cut, high cut, predelay) > ROOM > POST FILTER (low cut, high cut) > HARMONICS > COMPRESSOR > OUTPUT (mix, output, width).
- ROOM: size, decay (0.2 to 40 s), damping, modulation. SHIMMER climbs (or falls) by -12, +7, +12, +19 or +24 semitones each time round the room.
- Two footswitches: ON (the bypass, also the DAW's - the tail rings out when it is off) and HOLD (freezes the room).
- HARMONICS adds instead of cutting: the band round FOCUS split into its own overtones (COLOR: even and warm, or odd and bright), and RING lets a comb tuned to FOCUS ring along on its harmonic series. The OVERTONES LED glows with what it adds.
- COMPRESSOR: one COMPRESSION dial (threshold, ratio and make-up together) and SPEED, with an LED ladder for the gain reduction.
- MIDI CC 74 moves the post filter's high cut around its knob; right-click any control for the host's menu (MIDI learn, automation).
- 16 presets (KATHEDRALE, KELLERLOCH, EISPALAST, HIMMELSLEITER, EINGEFROREN, GLOCKENTURM, OBERTONSAENGER, DRUCKKAMMER ...); save your own.
- The look: a big stereo pedal on the pedalboard - matte black die-cast box in the swtdr34mz colours (cyan on black), nickel 3PDT footswitches with shoe-worn caps, machined black anodized knobs with diamond-cut edges (each worn its own way), cyan LEDs and display; section zoom, the window's size kept.
- VST3 for Windows, VST3 / AU / Standalone for the Mac (with an installer), VST3 / LV2 / Standalone for Linux.
- Built on an idea from a user of the plugins - thank you!
