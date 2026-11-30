# SCHALL&RAUM

A stereo reverb by **swtdr34mz** with a fixed chain – and every part of it automatable:
**PRE FILTER → ROOM (with SHIMMER and HOLD) → POST FILTER → HARMONICS → COMPRESSOR → OUTPUT**.
HARMONICS adds overtones instead of cutting frequencies away: a band round FOCUS is split into its own 2nd to 5th
harmonics, and a comb tuned to FOCUS rings along on its harmonic series – a comb filter's peaks added to the sound,
not its notches cut out of it. Built on an idea from a user of the plugins.
VST3 for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.

![SCHALL&RAUM](docs/panel.png)

## Download

[Releases](https://github.com/swtdr34mz-afk/SCHALL-RAUM/releases) → the newest → **SCHALL-RAUM-…-Windows.zip**,
**SCHALL-RAUM-…-macOS.pkg** (or .zip) or **SCHALL-RAUM-…-Linux.tar.gz**.

## Installieren

- **Windows:** Zip entpacken, den Ordner `SCHALL-RAUM.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren, in
  der DAW die Plugins neu einlesen. Hersteller: swtdr34mz; in der DAW heißt es **SCHALL&RAUM**.
- **Mac:** die `.pkg` doppelklicken – VST3, AU und die App landen in den richtigen Ordnern, kein Terminal-Schritt.
  Beim ersten Mal fragt macOS einmal nach: Systemeinstellungen → Datenschutz & Sicherheit → *Trotzdem öffnen*.
- **Linux:** `tar xzf SCHALL-RAUM-…-Linux.tar.gz`; `SCHALL-RAUM.vst3` nach `~/.vst3/`, `SCHALL-RAUM.lv2` nach
  `~/.lv2/`. `SCHALL-RAUM` ist die Standalone-App.

## Die Kette

- **PRE FILTER:** LOW CUT und HIGH CUT vor dem Hall (z. B. kein Bass-Matsch im Raum), PREDELAY (0–500 ms).
- **ROOM:** ROOM (die Größe), DECAY (0,2–40 s), DAMPING (wie schnell die Höhen verklingen), MODULATION (lässt den
  Hall leicht schweben). **SHIMMER** schiebt den Nachhall bei jedem Umlauf um SHIMMER PITCH nach oben oder unten
  (−12, +7, +12, +19, +24 Halbtöne) – er klettert so immer weiter.
- **POST FILTER:** LOW CUT und HIGH CUT nach dem Hall. MIDI CC 74 verschiebt den HIGH CUT um die Knopfstellung herum
  (64 = so wie der Knopf steht).
- **HARMONICS:** HARMONICS (wie viel), FOCUS (wo: 60 Hz – 8 kHz), COLOR (gerade Obertöne, warm ↔ ungerade, hell),
  RING (ein Kamm auf FOCUS' Obertonreihe klingt mit). Die OVERTONES-LED leuchtet mit dem, was dazukommt.
- **COMPRESSOR:** COMPRESSION (je weiter, desto tiefer die Schwelle und höher die Ratio, Pegel wird ausgeglichen),
  SPEED (langsam ↔ schnell). Die LED-Leiter zeigt die Pegelreduktion (1–20 dB).
- **OUTPUT:** MIX (trocken ↔ nass), OUTPUT (−24 bis +12 dB), WIDTH (mono ↔ breit, nur der Hall).

## Die Fußschalter

- **ON:** schaltet das Pedal ein und aus (es ist auch der Bypass der DAW). Aus: das trockene Signal geht unverändert
  durch, der Hall dessen, was vorher hineinging, klingt aber natürlich aus (Trails).
- **HOLD:** friert den Raum ein – kein neuer Ton kommt hinein, nichts verklingt; die LED leuchtet. Wieder aus: der Raum
  klingt normal aus.

## Allgemein

- **Regler:** ziehen (Shift: fein), Doppelklick: Grundwert, Mausrad. **Rechtsklick:** das Menü der DAW (MIDI Learn,
  Automation …), auch auf den Fußschaltern. Jeder Regler und beide Fußschalter lassen sich automatisieren.
- **Tooltips:** mit der Maus über einem Regler stehen bleiben: sein Name und eine Zeile, was er tut. Das **?** öffnet das Handbuch und schaltet die Tooltips aus und wieder an (für alle swtdr34mz-Plugins).
- **Presets:** PREV / NEXT, ein Klick aufs Display öffnet die Liste (Rooms, Shimmer, Hold, Harmonics, Compressed und
  deine eigenen); SAVE speichert (`Dokumente/SCHALL&RAUM/Presets`). Ein Preset lässt HOLD und ON, wie sie sind.
- **Fenster:** an der Ecke ziehen (bleibt gespeichert); ein Klick auf einen Sektionsnamen zoomt die Sektion heran.

## The engine

- `dsp/schallraum.h` — the interface: one `sr_t` per instance (no globals, no allocation while it plays).
- `dsp/schallraum.c` — the chain: an 8-line feedback delay network behind four diffusers a side, the shimmer in its
  feedback, the harmonics (Chebyshev overtones of the band round FOCUS, a comb on its harmonic series), the compressor.
- `dsp/params.c` — the parameters; `dsp/presets.c` — the presets.

Test it: `cd tests && mkdir -p out && cc -O2 -o demo demo.c ../dsp/schallraum.c ../dsp/params.c ../dsp/presets.c -lm && ./demo`

Questions, bugs or ideas: the Discord – the link is on [swtdr34mz-afk.github.io](https://swtdr34mz-afk.github.io).
