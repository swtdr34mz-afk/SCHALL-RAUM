# SCHALL&RAUM – changes

The newest first. To release a new version: raise the number in VERSION and put its notes here under
"## <the new number>", each point on one line (the notes go into the Discord post as they are). After the merge into main the release is made by itself (auto-release.yml), the
downloads are built into it, and the website and the Discord post follow.

## 0.1.0
- First version: a stereo reverb with a fixed chain, every part automatable - PRE FILTER (low cut, high cut, predelay) > ROOM > POST FILTER (low cut, high cut) > HARMONICS > COMPRESSOR > OUTPUT (mix, output, width).
- ROOM: size, decay (0.2 to 40 s), damping, modulation. SHIMMER climbs (or falls) by -12, +7, +12, +19 or +24 semitones each time round the room; HOLD freezes the room under its red jewel lamp.
- HARMONICS adds instead of cutting: the band round FOCUS split into its own overtones (COLOR: even and warm, or odd and bright), and RING lets a comb tuned to FOCUS ring along on its harmonic series. A neon bulb glows with what it adds.
- COMPRESSOR: one COMPRESSION dial (threshold, ratio and make-up together) and SPEED, with a gain-reduction meter.
- MIDI CC 74 moves the post filter's high cut around its knob; right-click any control for the host's menu (MIDI learn, automation).
- 16 presets (KATHEDRALE, KELLERLOCH, EISPALAST, HIMMELSLEITER, EINGEFROREN, GLOCKENTURM, OBERTONSAENGER, DRUCKKAMMER ...); save your own.
- The panel: grey-green hammertone enamel between oak cheeks, an engraved name plate, an amber display, each knob its own; section zoom, the window's size kept.
- VST3 for Windows, VST3 / AU / Standalone for the Mac (with an installer), VST3 / LV2 / Standalone for Linux.
- Built on an idea from a user of the plugins - thank you!
