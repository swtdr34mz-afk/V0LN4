# V0LN4 – changes

The newest first. To release a new version: raise the number in VERSION and put its notes here under
"## <the new number>", each point on one line (the notes go into the Discord post as they are). After the merge into
main the release is made by itself (auto-release.yml), the downloads are built into it, and the website and the
Discord post follow.

## Unreleased
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->

## 1.1
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.5
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.4.2
- New: a small Ko-fi button beside the title. <!-- no-announce -->

## 0.4.1
<!-- no-announce -->

- Back to the blueprint look (the glass colours of 0.4.0 are undone).

## 0.4.0
<!-- no-announce -->

- **New look:** dark glass panels with glowing edges and lit dot-matrix headings, the same style as the other SWTD AUDIO tools.

## 0.3.2
<!-- no-announce -->
Mac: the installer now puts the VST3 into VST3/SWTDR34MZ, next to the other swtdr34mz plugins, and removes an older copy lying directly in VST3.

## 0.3.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 0.3.0
New: PHONE REMOTE. Click PHONE under the mood plot, switch it on and scan the QR code with your phone (same Wi-Fi).
The phone gets VIEW, FREEZE, the six knobs and the style and source of the four channels - for a show with the controls hidden. Nothing to install.
Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 0.2.2
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 0.2.1
- Fix: V0LN4 could crash Ableton Live. It now draws without OpenGL on every system (the picture is the same), and it no longer leaves anything behind that could crash a DAW when it quits or removes V0LN4.
- The audio part is leaner (no lookups or allocations while the sound runs).

## 0.2.0
- V0LN4 is all about the constructions now: one, two or four living constructions in space, drawn sharp like a 1980s vector animation (thin white lines, red rays, square nodes - no blur, no afterglow). WAVE and X/Y are gone.
- The constructions change their form again and again (a Tatlin tower, a sphere, a lattice, gyroscope rings, a rolling surface, a burst, a chain, a mast - each time a little different); the nodes travel to the new form one after another, circle their own points and breathe with six bands; the kick sends shock waves through them.
- Four characters (STYLE per channel): RODCHENKO (lines and rays), MALEVICH (planes appear), TATLIN (hatched planes, a slanted axis), LISSITZKY (a tumbling crystal) - four constructions never move alike.
- VIEW 1 / 2 / 4 (one by default). New: FORMS (how often they change shape) and CRT (the tube: scanlines, a faint second image, dark corners). TIME and TRAIL are gone.
- New posts in V0LN4's Discord channel by themselves: every release, and news.

## 0.1.0
- First version: an oscilloscope as a visual, drawn on a used blueprint in white chalk and red pencil. One channel or four, each with its own module and source.
- Three modules: WAVE (the wave, its hatched spectrum, the red wedge at its peak), X/Y (left against right in a drafted protractor, the correlation) and CONSTRUCT (a construction in space whose rays light with six bands, a camera going round it).
- ORGANISM: V0LN4 feels the music (energy and hardness) and draws as it feels - soft pads in thick chalk that breathes, hard techno in sharp lines that jump and strobe on the kick. The DIAGNOSIS card shows its mood.
- Sources: the mix, its lows, mids and highs, left, right, side, or three extra stereo inputs (sidechains; in the standalone the interface's inputs 3-8).
- Live: full screen in the standalone (F), the controls hidden (H) for a clean picture or OBS, FREEZE, MIDI learn on every control.
- VST3 / Standalone for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.
