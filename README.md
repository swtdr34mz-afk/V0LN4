# V0LN4

An oscilloscope that is a visual: one channel or four, drawn on a used blueprint in white chalk and red pencil -
Soviet lab instruments and constructivism, in a new way. For your live set (full screen on the projector), as the
indicator in your livestream (OBS window capture), or simply to look at your sound. Part of **SWTD AUDIO** by
**swtdr34mz**. VST3 / Standalone for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.

*волна* (volna) is Russian for *wave*.

![V0LN4, four channels](docs/quad-techno.png)

## The organism

V0LN4 listens all the time and feels the music, over seconds, on two axes: **ENERGY** (calm ... driven: how dense
the hits come, how loud and busy it is) and **HARDNESS** (soft ... hard: how sharp the attacks are, how bright the
sound). It draws as it feels:

- **soft pads** (a Juno 106 chord): thick soft chalk, long afterglow, the wave breathes and sways, the construction
  drifts like plankton, the camera glides
- **hard techno**: thin sharp lines, short afterglow, the camera jumps on the kick, the rays flash, the construction
  contracts on the beat, echoes in red pencil, the sheet strobes on hard hits

It does not switch: it calms down and gets excited like a living thing. The DIAGNOSIS card shows its mood wandering
over ENERGY x HARDNESS (CALM, TENSION, FLOW, STORM). **ORGANISM** sets how strongly it reacts (0: a fixed drawing).

| soft pad | hard techno |
| --- | --- |
| ![wave, pad](docs/wave-pad.png) | ![wave, techno](docs/wave-techno.png) |
| ![construct, pad](docs/construct-pad.png) | ![construct, techno](docs/construct-techno.png) |

## The modules

- **WAVE** (ВОЛНА) - the oscilloscope: the wave in chalk, held still by its trigger; its spectrum as hatched bars on
  the diagonal; the red wedge and the red pencil at its peak, the peak and the time measured on the drawing
- **X/Y** (ФИГУРА) - left against right (a goniometer) in a drafted protractor, the correlation measured
- **CONSTRUCT** (КОНСТРУКЦИЯ) - a living construction in space. It changes its form again and again (a Tatlin
  tower, a sphere, a lattice, gyroscope rings, a rolling surface, a burst, a chain, a mast - each time a little
  different), its nodes travel to the new form one after another; they breathe with six bands, the kick sends shock
  waves through it, the bass fills its bubble. The music decides when it changes; a camera goes round it

Every channel has its own module and its own **SOURCE**: MIX, LOW, MID, HIGH (the mix split in three), LEFT, RIGHT,
SIDE, or AUX 1-3 - extra stereo inputs (sidechains in the DAW; in the standalone the interface's inputs 3-8, so four
instruments can be drawn at once). **OVERLOAD** (ПЕРЕГРУЗ) is stamped when a channel clips.

## Download

[Releases](https://github.com/swtdr34mz-afk/V0LN4/releases) → the newest → **V0LN4-Windows.zip**,
**V0LN4-macOS.zip** or **V0LN4-Linux.tar.gz**.

## Installieren

- **Windows:** Zip entpacken, den Ordner `V0LN4.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren, in der
  DAW die Plugins neu einlesen. Hersteller: swtdr34mz. V0LN4 ist ein Effekt: auf eine Spur oder den Master legen.
  `V0LN4.exe` ist die Standalone-App (für Auftritte ohne DAW, irgendwo ablegen und starten). Windows Defender bzw.
  SmartScreen kann sie beim ersten Start als „unbekannt“ melden, weil sie nicht signiert ist: *Weitere Informationen*
  → *Trotzdem ausführen*.
- **Mac:** Zip entpacken. `V0LN4.vst3` nach `~/Library/Audio/Plug-Ins/VST3/`, `V0LN4.component` nach
  `~/Library/Audio/Plug-Ins/Components/`; `V0LN4.app` ist die Standalone-App (für Auftritte ohne DAW). Beim ersten
  Start meldet macOS ggf., dass der Entwickler nicht verifiziert ist: Systemeinstellungen → Datenschutz & Sicherheit
  → *Trotzdem öffnen*. Die App fragt nach dem Mikrofon: das sind die Eingänge deines Interfaces.
- **Linux:** `tar xzf V0LN4-Linux.tar.gz`; `V0LN4.vst3` nach `~/.vst3/`, `V0LN4.lv2` nach `~/.lv2/`. `V0LN4` ist die
  Standalone-App (JACK oder ALSA).

## Bedienung

- **Kanal anklicken:** auswählen (rote Ecken), seine MODULE und SOURCE stehen rechts. **Doppelklick:** nur dieser
  Kanal groß, noch ein Doppelklick: wieder alle vier. **Rechtsklick auf einen Kanal:** Modul, Quelle, Ansicht.
- **Regler:** ziehen (Shift: fein), Doppelklick: Grundwert, Mausrad. **Felder:** klicken = weiter, Shift-Klick =
  zurück. **Rechtsklick auf einen Regler:** MIDI Learn (in der DAW deren Menü, in der Standalone-App das eigene:
  *MIDI Learn*, dann einen Regler am Controller bewegen).
- **LEVEL** wie stark das Signal gezeichnet wird, **TIME** wie viel Zeit ein Bild zeigt, **TRAIL** das Nachleuchten,
  **CAMERA** wie schnell die Kamera um die Konstruktion fährt, **ORGANISM** wie stark V0LN4 auf die Musik reagiert,
  **PATINA** wie gebraucht das Papier ist (Knicke, Kaffeering, Staub, ausgeblichene Ränder).
- **Tasten:** `1`–`4` Kanal, `Q` einer / vier, `M` nächstes Modul, `S` nächste Quelle, `Leertaste` FREEZE,
  `H` Regler aus- und einblenden (für ein sauberes Bild), `F` Vollbild (Standalone-App, `ESC` beendet es).
- **Livestream:** in OBS „Fensteraufnahme“ auf das V0LN4-Fenster, mit `H` die Regler ausblenden.

Die Fenstergröße wird mit dem Projekt gespeichert; ein neues V0LN4 öffnet in der zuletzt benutzten Größe.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

JUCE 8 comes from GitHub. `tools/render`: V0LN4 without a DAW - `v0_test` (its checks) and `v0_render` (techno and a
soft pad played into it, every module drawn; `v0_render shots film` also writes a film's frames).

## License

MPL-2.0. Fonts: Anonymous Pro and Fira Sans (SIL Open Font License, `fonts/`).
