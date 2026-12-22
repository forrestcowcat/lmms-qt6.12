# LMMS Qt 6.12 port — tests and results

## Version 01 (2026-12-09), Linux: Ubuntu 24.04, GCC 13.3, Qt 6.12.0, CMake 3.28, Ninja

Three builds of the same commit (dc2b71e) were compared: **orig** = untouched LMMS built with Qt 6.12
(`-DWANT_QT6=ON`), **port** = this tree. Renders use `lmms --allowroot render <project> -f wav -a -o out.wav`
with `QT_QPA_PLATFORM=offscreen`; only the WAV `data` chunk is compared (the header carries a date).

| # | Test | Why | Result |
|---|---|---|---|
| 1 | Configure + build, all plugins (Carla, JACK, LV2, SWH, CALF, CAPS, Zyn, VST via Wine…) | everything | OK, 878 steps |
| 2 | Build with `QT_DISABLE_DEPRECATED_UP_TO=0x060C00` | no Qt API deprecated before 6.12 left | OK after 3 fixes (Knob.h `Q_ENUMS`, ProjectNotes `QFontDatabase`, ArrayVectorTest) |
| 3 | Warnings with nothing hidden (`-Wall` everywhere) | warning rule | LMMS's own code: **0** (orig with Qt 6: 26). Third-party code: 97 unique (calf 62, caps 15, ZynAddSubFx 16 — 14 of them in its generated FLTK UI, game-music-emu 2, reSID 2; 77 are `-Wdeprecated-enum-float-conversion`) — list in `tools/qt6-port/warnings-01-thirdparty.txt`, for 02 |
| 4 | Build with `-DUSE_WERROR=ON` | own code stays warning-free; third-party warnings shown but not errors | OK, 878/878 (after the ring buffer `write()` change below) |
| 4a | GCC `-Warray-bounds` in the new `LocklessRingBuffer::write` (seen through Lv2Proc's one-event write; false alarm, the split was not visible to GCC) | own-code warning | split rewritten as `n1 = min(toWrite, size − w)`, `n2 = toWrite − n1`; tests 5–8 rerun: same results |
| 5 | Unit tests (`build/tests`, `ctest`) | regressions | **9/9 programs, 110 test functions pass** (orig: 8 programs, 103) |
| 6 | New `LocklessRingBufferTest` (7 tests) | new ring buffer | pass |
| 7 | Ring buffer, old library vs new, random operations (harness) | same behaviour as the replaced library | **68,872,095 checks, 0 differences**; negative controls (deliberately broken copies) are caught |
| 8 | Ring buffer under ThreadSanitizer (1 writer, 2 reader threads, 2,000,000 objects) | data races | clean; negative control detected |
| 9 | Ring buffer under AddressSanitizer + UBSan | memory errors | clean; the **old** library's `copy()` over-read is reported (original bug, fixed) |
| 10 | Render all 41 bundled projects, port vs two runs of orig | audio unchanged | **40/40 OK** (6 bit-exact, 34 same length and RMS within the original's spread ±0.5 dB). Thaledric-Armageddon: orig crashes at load, port renders (bug fixed) |
| 11 | Same 41 renders with `MALLOC_PERTURB_=165` (garbage in freed/new memory) | uninitialised memory | **41/41 render, 0 differ, no values above 1e6**. Before the vynil fix StrictProduction-DearJonDoe blew up to ~1e18 (orig too) |
| 12 | Skiessi-Onion level, 6 orig renders vs 4 port renders | project uses random | orig −13.85 … −14.65 dB, port −13.99 … −14.61 dB: same spread |
| 13 | editing_note_volumes, 20 renders per build | seemed to differ | orig differs from its own first render 7/20 times, port 5/20: nondeterministic in the original, not a regression |
| 14 | MinGW-w64 syntax check of RemoteVstPlugin.cpp (Windows-only code: `LoadLibraryW`, `std::ifstream` on UTF-8 paths) | Windows code that does not build on Linux | OK |
| 15 | Generated moc of Knob.h with and without `Q_ENUMS` | removal changes nothing | identical |
| 16 | Unpack the delivered tar.gz, configure + build (RelWithDebInfo), ctest, render Thaledric-Armageddon | the package itself | OK: 1472 steps, 107 warning lines (93 places), all in third-party code; 9/9 tests; render OK (34,598 KB) |

Open (01; solved in 02, see 02 #11):
- **Greippi – Krem Kaakkuja**: hung once while three builds rendered at the same time under `MALLOC_PERTURB_`;
  not reproduced in 12 further runs (and 41/41 in test 11).
- Interactive GUI on Linux was not clicked through (headless machine); the checks below are for Windows.

## Version 03 (2026-12-09), Linux

| # | Test | Why | Result |
|---|---|---|---|
| 1 | Load every bundled file the way LMMS does (`tools/qt6-port/DataAuditTest.cpp`): 1,004 samples through SampleDecoder, 222 projects/templates/presets through DataFile, each of the 175 .xpf into a new instrument track, 570 images through QImage | files that silently do not load | before: 1 silent DrumSynth sound, and a crash at the 2nd OpulenZ preset (03 bug 2); after: everything loads, every preset into its own instrument (72 TripleOscillator, 22 Xpressive, 15 OpulenZ, 14 BitInvader, 10 Kicker, 10 Organic, 6 AudioFileProcessor, 6 Lb302, 6 SID, 5 Nescaline, 4 Monstro, 3 Watsyn, 2 Vibed) |
| 2 | All 764 DrumSynth files decoded before and after the fix: length, peak, sum | 03 bug 1 | exactly 4 files change (the 4 with lines of 200+ characters); the other 760 identical |
| 3 | strace of a render: wavetable and sample files actually opened | data that is never read | 4 wavetables opened; renamed samples found via the upgrade mapping; only the unused `smooth_inv_saw` / `empty.wav` references fail |
| 4 | The 2 Zyn .xmz master files through the round trip | 1.0f declaration | both load (parts "Lower lead voice", "Gospel Bright", …) |
| 5 | Build, 0 warnings; ctest 9/9; all 41 demo projects rendered (Release) vs the original | regressions | 0 warnings, 9/9; 41/41 render, 40 OK (editing_note_volumes exact this time); Skiessi-Onion −14.63 dB, inside the original's own spread −13.85 … −14.65 dB (01 #12) |
| 6 | Unpack the delivered tar.gz, configure (RelWithDebInfo, `-DUSE_WERROR=ON`) + build, ctest | the package itself | 1472 steps, **0 warnings**; 9/9 |

## Version 04 (2026-12-09), Linux: the Cowcat Blue look

Screenshots: Xvfb 1600 × 1000, 96 dpi; the system font here is "Sans Serif" 9 pt, the same N as Windows
(Segoe UI 9 pt), so the sizes are the ones Windows will show. Original = LMMS dc2b71e built the same way.
The pictures are in `png/04/` (`cmp_*.png`: original left, port right).

| # | Test | Why | Result |
|---|---|---|---|
| 1 | `gen_cowcat_blue.py` and `gen_cowcat_images.py` run twice from the original files | the generated files can be made again | same MD5 both times; the style-sheet script stops if an LMMS green or a grey has no role: none left |
| 2 | Count the colours of the style sheet, the program's own blocks and the plugins' blocks apart | how many colours | program's own: 122 → **35** (13 Cowcat Blue, 5 Ardour role colours, black, white, 15 LMMS hues kept); plugins' blocks 58, unchanged |
| 3 | Release build (GCC 13) and the strict-warnings build | warnings | **0 warnings** both |
| 4 | clang `-Wshorten-64-to-32 -Wfloat-conversion -Wimplicit-int-conversion -Wmismatched-tags` on the 13 changed files (what MSVC reports as C4244 / C4267 / C4099) | Windows warnings | none on a changed line; existing ones in Fader, Knob, Graph, Oscilloscope, LfoGraph and headers listed in `logs/04-msvclike.log` - waiting for the MSVC log to see which MSVC reports |
| 5 | Main window with a demo (Popsip-Electric Dancer), original vs port | colours, buttons, fonts | panels / tool bars flat Cowcat layers, rounded buttons, chosen tool blue, track headers navy, mute on yellow, loop blue; track names and mixer strip names larger (12 / 18 px), cut sooner (`cmp_main.png`) |
| 6 | Piano roll on a clip, then all notes selected | notes, grid, keys | notes Qt green, selected LED amber, keys #B8C2CF / #334055, grid bar / beat / step white / light grey / grey - much brighter than LMMS's dark green grid (`cmp_piano.png`, `port_piano_selected.png`) |
| 7 | Instrument window (ZynAddSubFX track) | knobs, tabs, pictures | knob track blue, pointer light grey, knob bodies #232B39, selected tab blue (`cmp_inst.png`, `cmp_knobs.png`) |
| 8 | Mixer while the demo plays | meter levels | amber at low level, grey / white near 0 dB, white peak bars (`cmp_play.png`) |
| 9 | Edit menu, settings dialog | Qt's own widgets, palette | menu bar item and menu rows selected blue with dark text, no green line; settings page selected blue (`cmp_menu.png`, `cmp_setup2.png`) |
| 10 | Classic theme chosen in the config (Settings → Paths → Theme directory) | theme switching kept, fonts converted for any sheet | loads; its own colours; no style-sheet warnings (`port_classic_theme.png`) |
| 11 | Program log of every run | a style sheet Qt cannot read prints "Could not parse stylesheet" | none (also with `border-radius: 3.5px`) |
| 12 | 3 demos rendered (Popsip, Ashore, AngryLlama) vs two original renders | this version changes drawing only | OK (level; these demos differ slightly between the original's own runs) |
| 13 | ctest | regressions | 9/9 |
| 14 | The 13 recoloured pictures, before / after (`pictures_before.png`, `pictures_after.png`) | only the green pixels change | shading kept; LCD digits and green LEDs not touched |
| 16 | File → Open, File → Save As, File → Export under Xvfb (Linux has no system dialog here, Qt draws all three) | FileDialog / useQtDrawnDialog | no crash; Save As still has the version + / - buttons and "Save Options"; Open / Export without them |
| 17 | Fresh configure four ways: a Perl without List::MoreUtils, a Perl whose XML::Parser does not load (stand-ins that fail `-M<module>`), a working Perl, no Perl | the SWH check no longer stops the configure, and catches what failed the Windows build | configure succeeds all four times: "Skipping, perl module(s) List::MoreUtils …", "Skipping, perl module(s) XML::Parser …", "OK", "Skipping, perl is missing"; full build with Perl: SWH built, 0 warnings, 9/9 |
| 18 | Configure with Qt 6's LinguistTools, build `finalize-locales`, start LMMS with language zh_CN | translations built and loaded | no "Cannot generate locales"; 39 `.qm` files (zh_CN 174 KB); menus in Chinese (`png/04/port_chinese.png`) |
| 15 | Unpack the delivered tar.gz, configure (RelWithDebInfo, `-DUSE_WERROR=ON`) + build from scratch, ctest | the package itself | 1472 steps, **0 warnings**; 9/9 |

## Version 05 (2026-12-10), Linux: the MSVC warnings of 04 fixed

| # | Test | Why | Result |
|---|---|---|---|
| 1 | Every MSVC warning place of the 04 log (24,404) looked up in the new source | nothing left out | every flagged line edited; the only ones not edited are macro uses fixed in the macro (calf `metadata.cpp`, `SET_IF_CONNECTED`), middle lines of statements cast as a whole, and the 4 lines fixed elsewhere (svf activate, tubewarmth divisors, loudness.h's µ) |
| 2 | clang (`-Wconversion` family) on all third-party plugin code before and after | edits compile and cover the conversion | 0 errors; the MSVC-flagged conversions are gone |
| 3 | Float table literals: for each of the 94,900 + 42 literals that got an `f`, the `f` value against the `double` value rounded to `float` | tables unchanged | 0 differences |
| 4 | Release build (GCC 13) | warnings | **0 warnings**, 0 errors |
| 5 | Machine code of all 903 object files, 04 against 05 (`tools/qt6-port/objcmp.sh`: `objdump -d`, addresses taken out) | the casts change nothing | **850 identical**. 53 differ: the ones with real changes (getenv / getpid users, DrumSynth, Patman, portsmf, calf / cmt / tap string functions, Zyn UI `snprintf`, the bug fixes, AudioBuffer exports) and a few where GCC only allocated registers differently (EffectRackView, SlicerT) |
| 6 | The 22 LADSPA modules whose code differs, 04 (relinked from 04's objects) against 05: every plugin in them, the same input, default controls and two random control sets, every output value bit for bit (`tools/qt6-port/ladspa_compare.c`) | the sound of the effects | identical, except: tap Tube Warmth with random controls (largest difference 1.1e-5: GCC's `-ffast-math` had turned two of the divisions into an approximate `rsqrtss`, now exact `sqrtss` + `divss`; MSVC does not use that shortcut, so on Windows no change) and 3 plugins that differ between two runs of the very same 04 file (calf PsyClipper, cmt bf2cube, cmt logistic - checked by running 04 against a copy of itself) |
| 7 | All 764 bundled `.ds` sounds rendered with the 04 and 05 DrumSynth (`tools/qt6-port/drumsynth_compare.cpp`) | sscanf / strtok / strcpy replaced | **764 identical** (frames and MD5) |
| 8 | MinGW-w64 (`x86_64-w64-mingw32-g++ -Wconversion`) syntax check of RemoteVstPlugin.cpp with a Windows config | Windows-only file | compiles; every MSVC-flagged conversion gone |
| 9 | All 41 demo projects rendered (Release) vs the two original renders | regressions | **41/41**; 40 OK (6 bit-exact, 34 level); editing_note_volumes differs as it does between the original's own runs (01 #13) |
| 10 | ctest | regressions | 9/9 |
| 11 | Unpack the delivered tar.gz, configure (RelWithDebInfo, `-DUSE_WERROR=ON`) + build from scratch, ctest | the package itself | 1511 steps, **0 warnings**, 0 errors; 9/9 |

## Version 06 (2026-12-10), Linux: the rest of the MSVC warnings, the FL Studio grid

Same machine as 01. Release build for the object and render comparisons.

| # | Test | Why | Result |
|---|---|---|---|
| 1 | Every one of the 522 places of Forrest's 05 Windows log matched with clang run with Windows' type sizes (`--target=x86_64-w64-mingw32`) | each place found, and only MSVC's conversions cast | 444 matched to a clang conversion of the same types; the other 78 (C4996, C4756, macro uses, lines MSVC put on the `#line` of a repeat) done by hand |
| 2 | clang (Windows sizes) on the 159 files again, every conversion of a type pair MSVC named in that file | nothing left | **0** in the SWH plugins (all repeats of a line included); the ones left elsewhere are lines MSVC did not flag (comparisons, which MSVC does not warn about, and the same type pair on other lines) |
| 3 | Release build (GCC 13) | warnings | **0 warnings**, 0 errors |
| 4 | Machine code of all 317 objects of the LADSPA effects, Zyn, FreeBoy and OpulenZ: compiled from the 05 package and from 06 with the same flags, `objdump -d` compared | the casts change nothing | **297 identical**. 20 differ: the C4996 rewrites (LocalZynAddSubFx, Bank, Config, Dump, Microtonal, WavFile and its 3 users, Presets ×3) as expected, and 8 where GCC ordered the same arithmetic differently (calf `audio_fx`, SWH decay, fm_osc, GSM, hermes, ls_filter, single_para, svf) → test 5 |
| 5 | Those 8 LADSPA modules linked from 05 and from 06 objects; every plugin run with defaults and 2 random settings, outputs compared bit for bit (`tools/qt6-port/ladspa_compare.c`) | same sound | **identical**; only calf PsyClipper differs, and it differs the same way between two copies of the same 05 module (not deterministic) |
| 6 | Zyn tuning files with the 05 and 06 Zyn core: 4 `.scl` (cents, ratios, a 600-character name, blank lines), 3 `.kbm`, the text parsers, the note dump, a mono and a stereo WAV with `0x0A` bytes | the `sscanf` / `fopen` / `ctime` rewrites | same output except the intended fixes: a blank map line → -1 (05: the previous key), a blank header line → error (05: an unset value), the mono WAV's RIFF size (05: 60, 06: 48 for 6 frames); dump text identical except the time; stereo WAV identical |
| 7 | Same, missing `.scl` / `.kbm` | 06 bug 3 | 05: **crash** (fseek on NULL); 06: returns 2 |
| 8 | Zyn presets (05's test, 120 presets: preset files, clipboard copy/paste, gzip) with the 05 and 06 cores | `presettypecopy` | **840 files identical** |
| 9 | Zyn banks in a non-ASCII folder (05's test) | `qEnvironmentVariable` in Bank | 13/13 pass with both |
| 10 | All 41 demos rendered as 32-bit float vs the 05 renders | regressions | **41/41**; 5 bit-exact, 36 within ±0.06 dB except Saber-FinalStep (−0.46) and Skiessi-Onion (−0.47); rendered 3 more times: Saber −24.68 … −25.08 dB (05 −24.62), Onion −13.94 … −14.69 (05 −14.22): the demos' own run-to-run spread |
| 11 | Song-Editor screenshot (Linux build, Saber-FinalStep) | FL Studio grid | `png/06/grid_fl.png`: mid-tone cells, groups of 4 bars, dark beat / bar lines |
| 12 | `gen_cowcat_blue.py` run on the original LMMS source: the made `style.css` against 05's | only the grid changes | 5 lines differ, all in `TrackContentWidget` |
| 13 | SWH `.c` files made again by `makestub.pl` from every `.xml` (with the new first-line comment) | the generator still reads them | 98/98 made, all compile |
| 14 | Unpack the delivered tar.gz, configure (RelWithDebInfo, `-DUSE_WERROR=ON`) + build, ctest | the package itself | **1511 steps, 0 warnings**, 9/9 tests, SWH built (120 LADSPA modules) |

## Version 07 (2026-12-10), Linux

| # | Test | Why | Result |
|---|---|---|---|
| 1 | Forrest's Windows build of 06 (W39) | 06's fixes | step 1 / configure checks right; **5 warning lines, 4 places**, 0 errors (05: 758 / 522) |
| 2 | Release build (GCC 13) | warnings | 0 warnings |
| 3 | Machine code of the 4 changed files against 05 | the casts change nothing | Master, dyson compressor, gong beater **identical**; Bank differs by 06's own change only |

## Version 08 (2026-12-10), Linux

| # | Test | Why | Result |
|---|---|---|---|
| 1 | `gen_cowcat_blue.py` run again; `style.css` diffed against 07 | only the grid lines should change | 10 lines (5 per editor), nothing else |
| 2 | Build (Release, existing build folder) | CowcatBlue.h changed | 0 warnings |
| 3 | Screenshot: Ashore demo, Pad clip opened in the piano roll | piano roll grid | cells / every-other-bar / key rows / C rows / beat and bar lines as the table in CHANGES 08; notes, keys and velocity bars readable (`png/08/piano_roll.png`) |
| 4 | Screenshot: Ashore demo, "Master" automation clip in the automation editor | automation editor grid | same grid; curve and points readable (`png/08/automation_editor.png`) |
| 5 | Package: 07 package + the 9 files of 08, compared file by file with the tested source tree | the package itself | identical (only `png/04`, kept from 07, is extra). Not rebuilt from scratch: 08 changes one header constant and `style.css`, and 07 built from scratch with 0 warnings on Linux and Windows |

## Windows checks for 01-08 (to do on the build machine)

| # | Test | Covers |
|---|---|---|
| W1 | Configure + build log: count of `warning C####`, `error` | MSVC build, `/W3` with nothing switched off |
| W2 | `ctest` in `build\tests`: 9/9 | unit tests incl. ring buffer |
| W3 | Render Thaledric-Armageddon from the command line (README step 7) | headless message-box fix |
| W4 | Start lmms.exe, open a demo (File → Open), play, stop | main window, audio |
|  | (correction in 04: 01-03 said "Windows' own dialog" here, but the dialog was Qt's drawn one until 04, see CHANGES 04 #9) | |
| W5 | Song Editor, Piano Roll, Automation Editor: switch Draw / Erase / Select / Pitch-bend modes with the toolbar and the keyboard shortcuts; only one stays checked | `QActionGroup` replacing ActionGroup |
| W6 | Automation Editor: change progression type (discrete / linear / cubic) | same |
| W7 | Add a Spectrum Analyzer effect to Master, play | QThread::create replacing DataprocLauncher, ring buffer |
| W8 | Load an LV2 plugin with MIDI input (if any installed), play notes | ring buffer write path |
| W9 | Load a VST (e.g. a free 64-bit VST2), open its window, save and reopen the project | RemoteVstPlugin `std::ifstream`/`ofstream`, `LoadLibraryW` |
| W10 | Project/sample file whose path has Chinese characters: open, save, load a sample from it | PathUtil `std::filesystem` UTF-8/UTF-16 |
| W11 | ZynAddSubFx: load a preset, play, save project, reload | Zyn file removal via `std::filesystem` |
| W12 | Knobs and faders on a 125 %/150 % display scale: crisp, right size | `deviceIndependentSize()` replacing `logicalSize` |
| W13 | Edit → Settings: change and save something, restart | ConfigManager `ParseResult` |
| W14 | Microtuner: load a scale and a keymap, play | `std::atomic<std::shared_ptr>` in Song |

| W15 | ZynAddSubFX: in the instrument browser pick a preset from Collection, olivers-100 or the_mysterious_bank_4, play | 02 bug 1: these never loaded before |
| W16 | ZynAddSubFX window → Instrument → bank: make a new bank (also with a Chinese name), save the part into it, reload | 02 bug 2, std::filesystem in Bank |
| W17 | ZynAddSubFX: an envelope's / filter's / voice's "C" (copy) then "P" (paste) on another one; also save one as a named preset and load it | clipboard and preset files after the XML rewrite |
| W18 | Project with ZynAddSubFX: change sounds, save the project, close, reopen: sounds the same | XML rewrite, Master save/load |
| W19 | ZynAddSubFX Microtonal: load a .scl / .kbm and save the settings | Microtonal |
| W21 | AudioFileProcessor: load `drumsynth/misc_fx/multi-ping.ds` and play | 03 bug 1 (was silent) |
| W22 | Instrument browser: click through OpulenZ / LB302 / ZynAddSubFX presets quickly (preview), and drag several onto tracks in a row | 03 bug 2 |
| W20 | Open demo "Greippi - Krem Kaakkuja", play it through, also with other programs busy; Lb302 sounds as before | 02 bug 6 (Lb302 queue) |
| W23 | Start lmms.exe, open a demo: windows, tool bars, menus dark blue (Cowcat Blue), no LMMS green except the LCD digits and green LEDs; buttons rounded; the text is Segoe UI | 04 colours, font |
| W24 | Click tools in the Song Editor / Piano Roll tool bar: the chosen one bright blue, others dark blue; hover lighter; pressed bright blue | 04 buttons |
| W25 | Font sizes: menus and most text 9 pt as before; knob labels 8 pt; the mixer strip names 13.5 pt; nothing cut off in the main window that was not cut before, apart from longer track and mixer names | 04 four sizes |
| W26 | Piano Roll on a clip: notes green, selected notes amber; grid lines: are they too bright for you? | 04 grid (Ardour's values) |
| W27 | Mixer while playing: meter amber below -18 dB, grey to -3, white to 0, red above; peak bars white | 04 meter |
| W28 | Instrument window: knobs readable (light pointer, blue ring); tabs: the open one bright blue | 04 knobs, tabs |
| W29 | Edit → Settings → Paths → Theme directory: pick `data\themes\classic` (Windows' own folder dialog), restart; then back to `data\themes\default` | 04 themes kept |
| W30 | Windows display at 125 % and 150 % (if you try it): rounded corners and text sharp | 04 radius / fonts with scaling |
| W31 | File → Open, File → Export, Import, a sample in AudioFileProcessor, Settings → Paths folders: all Windows' own dialogs | 04 #9 native dialogs |
| W32 | File → Save As: LMMS's dialog with the + / - version buttons and "Save Options" (Discard MIDI connections, Project Bundle); + / - change the number; saving works | 04 #9 Save As kept |
| W33 | Edit → Settings → General → Language: the list has 39 languages; pick 中文 (简体), restart: menus in Chinese; then back to English | 04 #11 translations |
| W34 | Build 05: count of `warning C####` and `error` in `logs\lmms-05-build.log`; expected **0 warnings**, 0 errors (any left: send `logs\lmms-05-warnings.txt`) | 05 all |
| W35 | Add a TAP Tube Warmth, a calf Equalizer and a SWH State Variable Filter (LADSPA) to a track, play: sound, no silence or bursts | 05 bugs 1, 6, 8 |
| W36 | Patman instrument: load a `.pat` from a folder whose name has Chinese letters: loads and plays (did not open before) | 05 bug 5 |
| W37 | AudioFileProcessor: load several `.ds` sounds from `drumsynth\`: same sounds as before | 05 DrumSynth |
| W38 | Load a 32-bit and a 64-bit VST2 (if you have one): opens, plays | 05 RemoteVstPlugin32 / 64 |
| W39 | Build 06/07/08 from a new folder with README steps 1-5: step 1 shows Visual Studio's cl / cmake / ninja; the configure check shows `MSVC 19.5x` twice and no `Strawberry/c/share`; **0 warnings**, 0 errors (any left: send `logs\lmms-06-warnings.txt`) | 06 all |
| W40 | Song-Editor: open a project; the grid has mid-tone cells, alternating every 4 bars, with dark beat and bar lines (no white lines) | 06 grid |
| W41 | A downloaded community project (Forrest, 05: Armin van Buuren – Communication 9/11 Remembrance) opens and plays | done on 05: **OK** |
| W42 | ZynAddSubFX: Scales → load a `.scl` and a `.kbm` (if you have some; one from a folder with Chinese letters) | 06 bugs 3, 6 |
| W43 | ZynAddSubFX PADsynth: export samples, open one in an audio editor: plays, right length | 06 bugs 1, 2 |
| W44 | Piano roll: double-click a note clip; the grid looks like the Song-Editor's (mid-tone cells, dark lines, no white lines); notes and keys readable | 08 grid |
| W45 | Automation editor: double-click an automation clip; same grid; curve readable | 08 grid |

Results for W1–W43: (fill in after the Windows run). Done so far: W41 OK (05); W39 on 06: configure checks OK, 5 warning lines (4 places) → fixed in 07; **W39 on 07: OK - configure checks OK, 1490/1490, 0 warnings, 0 errors, ctest 9/9** (2026-12-10).

## Version 02 (2026-12-09), Linux: same machine as 01

| # | Test | Why | Result |
|---|---|---|---|
| 1 | Clean build from scratch, RelWithDebInfo, `-Wall` everywhere, `-DUSE_WERROR=ON` | third-party warnings, XML rewrite | **0 warnings** (01: 97 unique in third-party code); 1472/1472 steps |
| 2 | Render all 41 projects after the calf / caps / reSID / gme / Zyn changes (no XML rewrite yet) | values of the enum/constexpr changes unchanged | 40/40 OK (6 bit-exact, 34 level), same as 01 |
| 3 | Zyn round trip (`tools/qt6-port/zynxml_roundtrip.cpp`): load each of 954 bundled presets into part 0, and each of the 147 ZynAddSubFX instances embedded in the demos, then save the whole master; port vs original. Run before and after the XML rewrite | Zyn file handling, the XMLwrapper → QDomElement rewrite | presets and projects: **byte-identical** to the original, except exactly the 184 presets that now load (bug 1) |
| 4 | Same round trip with parameter lookup limited to direct children (Zyn's original rule) instead of LMMS's whole-subtree search | does the search depth matter for real data | **0 differences** on all 1,101 data sets |
| 5 | Zyn Bank test (`tools/qt6-port/bank_test.cpp`) with a Chinese bank folder name: new bank, refuse existing, load bank, slots, rescan, rename, load/save/clear slot | std::filesystem in Bank | port **12/12 pass**; original 10/12 (new bank fails: bug 2) |
| 6 | Zyn preset files and clipboard (`tools/qt6-port/presets_test.cpp`), first 120 bundled presets: ADsynth, SUBsynth, PADsynth, envelope, filter and ADsynth-voice (array section) saved as named presets (minimal XML); the same copied to the clipboard (full XML) and pasted into part 1; part 0 saved gzip-compressed (level 9) and loaded into part 2; master saved | `minimal` parameter, PresetsStore, gzip in memory, clipboard as std::string | 720 preset files + 120 masters: **identical** to the original except for the 12 presets of the 184 that now load |
| 7 | Bank test again after the XML rewrite, plus "PADsynth used" detection on a PADsynth and a non-PADsynth preset | `zynxml::hasPadSynth` | 12/12; PADsynth 1/0, same as the original |
| 8 | valgrind memcheck: round trip of 10 presets (5 gzip-compressed with the bad declaration) and the presets/clipboard/gzip test on 3 | ZynXml memory handling | no errors |
| 9 | Unit tests (`ctest` in build/tests) | regressions | 9/9 |
| 10 | Scala file with a 150-character description loaded with `Microtonal::loadscl`, port vs original | Microtonal bounded copy | same name, comment (cut at 119 characters) and 12 notes |
| 11 | Greippi rendered 16× (original 8, port 8) with two busy loops, then 12× under gdb, then 4× with AddressSanitizer + UndefinedBehaviorSanitizer | the 01 "hang" | Release: 0 failures in 28; ASan/UBSan: crash in 2 of 4 (`Invalid channel count`, also an Oscillator segfault) → traced with a per-note-handle history to Lb302's note queue (02 bug 6) |
| 12 | Same ASan/UBSan Greippi render with the Lb302 fix, 10× with a busy loop | bug 6 fix | **10/10 clean**, no sanitizer report |
| 13 | ASan/UBSan reports met on the way | | thumbnail over-read (bug 9), Mixer `m_muted` (bug 7), caps 12AX7 table (bug 8): fixed, report gone |
| 14 | RelWithDebInfo vs Release | sv-Trance-Startup bit-different in a RelWithDebInfo build | the Release build of the port is bit-identical to the (Release) original; the difference is the optimiser (-O2 vs -O3), not the code. Render comparisons are done with Release builds |
| 15 | All 41 projects rendered with the final 02 (Release) build, vs two original renders | everything in 02 | **41/41 render**; 40 OK (6 bit-exact, 34 level); editing_note_volumes differs as it does between the original's own runs (01 #13) |
| 16 | Unpack the delivered tar.gz, configure (RelWithDebInfo, `-DUSE_WERROR=ON`) + build, ctest, render Greippi | the package itself | OK: 1472 steps, **0 warnings**; 9/9; render OK (46,041 KB) |
