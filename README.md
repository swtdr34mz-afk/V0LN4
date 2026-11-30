# V0LN4

A visual for your music: living constructions in space - one, two or four - drawn sharp like a 1980s vector
animation on an old blueprint, moved by your sound. For your live set (full screen on the projector), as the visual in
your livestream (OBS window capture), or simply to watch your sound. Part of **SWTD AUDIO** by **swtdr34mz**.
VST3 / Standalone for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.

*волна* (volna) is Russian for *wave*.

![V0LN4, four constructions](docs/four-techno.png)

## The constructions

Each construction takes one form after another - a Tatlin tower, a sphere, a lattice, gyroscope rings, a rolling
surface, a burst, a chain, a mast - each time a little different, and its nodes travel to the new form one after
another, with momentum. Every node circles its own point and breathes with its frequency band, the kick sends shock
waves through it, the hats make the small nodes tremble, loud nodes go red, the bass fills its bubble. The music
decides when it changes; **FORMS** sets how often.

Every channel has its own character (**STYLE**), so four constructions never move alike:

| RODCHENKO | MALEVICH |
| --- | --- |
| lines and rays, nodes circling fast | planes appear between the nodes |
| ![RODCHENKO](docs/one-techno.png) | ![MALEVICH](docs/style-malevich.png) |
| **TATLIN** | **LISSITZKY** |
| hatched planes, a slanted axis | dark facets, a tumbling crystal |
| ![TATLIN](docs/style-tatlin.png) | ![LISSITZKY](docs/style-lissitzky.png) |

## The organism

V0LN4 listens all the time and feels the music, over seconds, on two axes: **ENERGY** (calm ... driven) and
**HARDNESS** (soft ... hard). A soft pad: the constructions flow and glide, changing slowly. Hard techno: they jump
on the kick and change on the beat. The DIAGNOSIS card shows its mood (CALM, TENSION, FLOW, STORM); **ORGANISM** sets
how strongly it reacts.

Every channel also has its own **SOURCE**: MIX, LOW, MID, HIGH (the mix split in three), LEFT, RIGHT, SIDE, or AUX 1-3 -
extra stereo inputs (sidechains in the DAW; in the standalone the interface's inputs 3-8, so four instruments can move
four constructions). **OVERLOAD** (ПЕРЕГРУЗ) is stamped when a channel clips.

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

- **VIEW 1 / 2 / 4:** eine, zwei oder vier Konstruktionen. **Kanal anklicken:** auswählen (rote Ecken), sein STYLE und
  seine SOURCE stehen rechts. **Doppelklick:** nur dieser Kanal groß, noch ein Doppelklick: wieder alle vier.
  **Rechtsklick auf einen Kanal:** Stil, Quelle, Ansicht.
- **Regler:** ziehen (Shift: fein), Doppelklick: Grundwert, Mausrad. **Felder:** klicken = weiter, Shift-Klick =
  zurück. **Rechtsklick auf einen Regler:** MIDI Learn (in der DAW deren Menü, in der Standalone-App das eigene:
  *MIDI Learn*, dann einen Regler am Controller bewegen).
- **LEVEL** die Empfindlichkeit, **CAMERA** wie schnell sich die Konstruktionen drehen, **ORGANISM** wie stark V0LN4 auf
  die Musik reagiert, **FORMS** wie oft sie ihre Form wechseln, **CRT** die Röhre (Scanlines, dunkle Ecken; 0 = ganz
  sauber), **PATINA** wie gebraucht das Papier ist (Knicke, Kaffeering, Staub, ausgeblichene Ränder).
- **Tasten:** `1`–`4` Kanal, `Q` einer / vier, `M` nächster Stil, `S` nächste Quelle, `Leertaste` FREEZE,
  `H` Regler aus- und einblenden (für ein sauberes Bild), `F` Vollbild (Standalone-App, `ESC` beendet es).
- **PHONE:** Handy-Fernbedienung über WLAN. Einschalten, QR-Code mit der Handy-Kamera scannen – das Handy zeigt VIEW,
  FREEZE, die sechs Regler und Stil und Quelle der vier Kanäle. Praktisch auf der Bühne, wenn die Regler ausgeblendet
  sind. Nichts zu installieren, Handy und Computer nur im selben WLAN.
  Mit EDIT auf dem Handy stellst du dir die Seite selbst zusammen: Regler ausblenden, jeden anderen Regler des Plugins dazuholen, verschieben, umbenennen, Knopf/Fader/Liste wählen und eigene Tabs anlegen. DEFAULT holt die ursprüngliche Seite zurück.
- **Livestream:** in OBS „Fensteraufnahme“ auf das V0LN4-Fenster, mit `H` die Regler ausblenden.

Die Fenstergröße wird mit dem Projekt gespeichert; ein neues V0LN4 öffnet in der zuletzt benutzten Größe.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

JUCE 8 comes from GitHub. `tools/render`: V0LN4 without a DAW - `v0_test` (its checks) and `v0_render` (techno and a
soft pad played into it, every view and style drawn; `v0_render shots film` also writes a film's frames).

## License

MPL-2.0. Fonts: Anonymous Pro and Fira Sans (SIL Open Font License, `fonts/`).
