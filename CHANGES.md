# SCHALL&RAUM – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 1.5
- Fix: closing the window while the save dialog is open no longer crashes the DAW <!-- no-announce -->

## 1.4
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner one picture is stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.3
- Sound: a new, denser start of the reverb - a hit is a smooth wash at once instead of single grains, most of all in big rooms; the decay times, the levels and the place of a sound in the stereo picture stay as they were. <!-- no-announce -->

## 1.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.3
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.2.15
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.2.14
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.2.13
- Mac: the download is back (the previous version was released without it). <!-- no-announce -->

## 0.2.12
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.2.11
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.2.10
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.2.9
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.2.8
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.2.7
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.2.6
- New: Cmd/Ctrl-click a knob and type its value (Enter sets it, Esc or a click elsewhere cancels).

## 0.2.5
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.2.4
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 0.2.3
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 0.2.2
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 0.2.1
- Larger small print on the pedal (the hints under ON, HOLD and MIDI CC 74, the scales), easier to read, also on a 1080p screen.

## 0.2.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 0.1.1
- New footswitches: real nickel 3PDT switches - washer, hex nut, threaded bushing and the cylinder cap, its top dulled and scratched by shoes.
- New knobs: machined aluminium, black anodized, with a knurled side, a diamond-cut edge and an engraved pointer; each one worn its own way, the ones nearer your feet more.
- Shoe marks and scratches round the footswitches, chips and heel marks along the front edge.
- Fix: HOLD now freezes the room for good when SHIMMER is up too (it slowly faded before).
- SHIMMER much stronger: every line of the room is shifted on its own now, so the tail really climbs (and loses nothing on the way).
- HARMONICS rebuilt: the overtones are shifted copies of the band round FOCUS (x2, x3, x4, x5) - clean on chords and pads, no more crackle.

## 0.1.0
- First version: a stereo reverb with a fixed chain, every part automatable - PRE FILTER (low cut, high cut, predelay) > ROOM > POST FILTER (low cut, high cut) > HARMONICS > COMPRESSOR > OUTPUT (mix, output, width).
- ROOM: size, decay (0.2 to 40 s), damping, modulation. SHIMMER climbs (or falls) by -12, +7, +12, +19 or +24 semitones each time round the room.
- Two footswitches: ON (the bypass, also the DAW's - the tail rings out when it is off) and HOLD (freezes the room).
- HARMONICS adds instead of cutting: the band round FOCUS split into its own overtones (COLOR: even and warm, or odd and bright), and RING lets a comb tuned to FOCUS ring along on its harmonic series. The OVERTONES LED glows with what it adds.
- COMPRESSOR: one COMPRESSION dial (threshold, ratio and make-up together) and SPEED, with an LED ladder for the gain reduction.
- MIDI CC 74 moves the post filter's high cut around its knob; right-click any control for the host's menu (MIDI learn, automation).
- 16 presets (KATHEDRALE, KELLERLOCH, EISPALAST, HIMMELSLEITER, EINGEFROREN, GLOCKENTURM, OBERTONSAENGER, DRUCKKAMMER ...); save your own.
- The look: a big stereo pedal on the pedalboard - matte black die-cast box in the swtdr34mz colours (cyan on black), chrome footswitches, cyan LEDs and display, each knob its own; section zoom, the window's size kept.
- VST3 for Windows, VST3 / AU / Standalone for the Mac (with an installer), VST3 / LV2 / Standalone for Linux.
- Built on an idea from a user of the plugins - thank you!
