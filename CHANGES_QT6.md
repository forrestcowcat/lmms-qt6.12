# LMMS Qt 6.12 port — changes

Base: LMMS master dc2b71e (2026-12-06, 1.3.0-alpha), all submodules.
Rule (Forrest Cowcat, 2026-12-09): no translation / glue / compatibility layers or shims anywhere in
the tree; Qt 6 or standard C++ is used directly. Every change in the code is marked
"requested by Forrest Cowcat".

## 01

### 1. Qt 6 only
- 28 `#if QT_VERSION` branches in 18 files resolved to the Qt 6.12 branch (tools/qt6-port/lmms_resolve_qt_version.py).
- `include/DeprecationHelper.h` deleted. Its 100 calls rewritten in place (tools/qt6-port/lmms_drop_deprecationhelper.py):
  `position(e)` → `e->position().toPoint()`, `positionF(e)` → `e->position()`,
  `globalPosition(e)` → `e->globalPosition().toPoint()`, `keySequence(a, b, key)` → `QKeySequence(a | b | key)`.
  By hand: `typeId(v)` → `v.typeId()` (3), `lmms::setContent` → `QDomDocument::setContent(…, ParseOption::Default)`
  returning `ParseResult` (3; DataFile keeps the original rule that the error of the second, uncompressed parse wins).
- Two files had relied on DeprecationHelper.h for Qt includes: MidiClipView.cpp (QMouseEvent, QWheelEvent), Editor.cpp (QKeyEvent).
- CMake: `WANT_QT6` and the whole Qt 5 path removed; minimum Qt 6.8 (the code uses `QCheckBox::checkStateChanged`
  from 6.7 and `QDomDocument::ParseResult` from 6.5); tested with 6.12.0.
- qt5-x11embed submodule and VstPlugin's "xembed" embed method (Qt 5 only) removed, with the X11Extras link and the dead `handleClientEmbed` slot.
- Building with `QT_DISABLE_DEPRECATED_UP_TO=0x060C00` (every Qt API deprecated before 6.12 removed from the headers)
  found and fixed: `Q_ENUMS(KnobType)` in Knob.h (registered nothing — the enum is outside the class; generated
  moc is identical without it), `QFontDatabase` instance in ProjectNotes.cpp (static functions in Qt 6),
  `QVERIFY_EXCEPTION_THROWN` in ArrayVectorTest (→ `QVERIFY_THROWS_EXCEPTION`, arguments swapped).

### 2. Glue, compatibility layers and shims replaced by Qt 6 / standard C++
| Removed | Replaced by |
|---|---|
| `embed::logicalSize` ("temporary shim") | `QPixmap::deviceIndependentSize().toSize()` |
| `gui::ActionGroup` (QActionGroup wrapper for `triggered(int)`) | `QActionGroup`; actions made checkable where they are added; `triggered(QAction*)` + `actions().indexOf()` |
| `DataprocLauncher` (QThread::create workaround for Qt < 5.10) | `std::unique_ptr<QThread>` from `QThread::create` |
| `include/IoHelper.h` (`toWString`, `fopenUtf8`) | PathUtil: `std::filesystem::path` from `std::u8string` / `toStdU16String()`, the same on every platform; RemoteVstPlugin: `std::ifstream` / `std::ofstream` on a UTF-8 `std::filesystem::path`, `LoadLibraryW(path.c_str())`; LocalZynAddSubFx: `std::filesystem::remove` |
| `lmms::hardware_destructive_interference_size` (fallback table) | `std::hardware_destructive_interference_size`; GCC's `-Winterference-size` is answered by stating the value (`--param destructive-interference-size`, 64 on x86, 256 on ARM64) in CMakeLists.txt instead of a `#pragma` that silenced it |
| ringbuffer submodule + LocklessRingBuffer wrapper | `LocklessRingBuffer` / `LocklessRingBufferReader` reimplemented with `std::atomic`, same algorithm (half-buffer "readers left" counting) and same behaviour; Lv2Proc uses it instead of the library class. The algorithm comes from the ringbuffer library (GPL 3 or later), so `LocklessRingBuffer.h` is GPL 3 or later. |
| weakjack + jack2 submodules (JACK loaded at run time) | JACK linked directly when found; the JACK backend is not built on Windows and macOS (decided by Forrest Cowcat) |
| DummyCarla placeholder library, `CarlaConfig/config.h`, carla submodule (4,208 files, only used for headers by the placeholder) | Carla plugins built only when the system provides Carla, linked directly (decided by Forrest Cowcat) |
| Old-CMake compatibility: `enable_policy_if_exists`, the `SYSTEM` property shim, MinGW < 3.14.1, < 3.16, < 3.19, < 3.6 branches, `CreateTempFile.cmake` | CMake 3.25 minimum (CMP0092, CMP0141, CMP0087, `SYSTEM` built in) |
| `_SILENCE_CXX20_OLD_SHARED_PTR_ATOMIC_SUPPORT_DEPRECATION_WARNING` + `std::atomic_load/store` on `shared_ptr` | `std::atomic<std::shared_ptr<…>>` for Song's scales and keymaps (C++20; MSVC and libstdc++ have it, Apple's libc++ to be checked when building for macOS) |

Kept (not shims): LocaleHelper (reads old project files' German-comma numbers, uses QLocale), FontHelper,
ColorHelper, Rubberband, `busyWaitHint` / `disableDenormals` (CPU instructions, no standard equivalent),
`include/fenv.h` (macOS `feenableexcept` for the WANT_DEBUG_FPE debug option; no Qt or standard equivalent — kept, decided by Forrest Cowcat).

### 3. Warnings are no longer hidden
- `cmake/modules/ErrorFlags.cmake`: third-party code was built with `-w` (GCC/Clang) / `/W0` (MSVC); LMMS's own code with
  `/W2`, `/wd4251` and `/external:W0 /external:anglebrackets` on MSVC, and `-Wno-array-bounds -Wno-stringop-overread` on GCC.
  Now everything gets `-Wall` (GCC/Clang) or `/W3` (MSVC), nothing switched off.
- Qt 6 deprecations fixed: `QSortFilterProxyModel::invalidateFilter` → `beginFilterChange/endFilterChange`,
  `QMenu::addAction` old argument order, `QMouseEvent::x()/y()` → `position().toPoint()` (same `qRound`).
- `QFile::open` is `[[nodiscard]]` in Qt 6; all 12 unchecked calls now check it (VstPlugin throws like the following
  map would, BandLimitedWave regenerates an unreadable table like a missing one, `lmms dump/compress` exit with an
  error, DrumSynth reads an unreadable file as empty — as before, keeping its stop-at-NUL copy, the others print a warning).
- Lv2Worker: `size` initialised (GCC `-Wmaybe-uninitialized` once the ring buffer read became visible to it).
- `USE_WERROR` turns warnings into errors in LMMS's own code only; third-party code gets the same `-Wall` / `/W3`
  and its warnings are printed, but they do not stop the build until they are fixed (02).
- CI (`.github/workflows/build.yml`): `-DWANT_QT6=ON` removed from the three jobs that had it.
  **NOT PORTED YET**: the Linux and MinGW CI jobs still install Ubuntu's Qt 5 packages (Ubuntu 24.04's Qt 6 is 6.4,
  below the 6.8 minimum), and `doc/wiki` still describes Qt 5 builds — a note at the top of `doc/wiki/Compiling.md`
  points to `README_QT6.md`.

### 4. Bugs of the original fixed
1. **SWH vynil (vynil_1905.xml)**: the click table's middle element was copied onto itself and never set
   (`click_buffer[2048] = click_buffer[2048]`). Whatever was in that memory reached the filters when a click played;
   the demo "StrictProduction-DearJonDoe" blew up to ~1e18 in the port and does the same in the original with
   `MALLOC_PERTURB_=165`; valgrind on the original points at the same allocation. Set to the peak value 1.0.
2. **Command-line render crash** ("Cannot create a QWidget without QApplication"): `DataFile::findProblematicLadspaPlugins`
   showed a message box without checking for a GUI; the demo "Thaledric-Armageddon" crashed the original at load.
   Same pattern in LadspaEffect's four instantiation warnings. Now a message box with a GUI, a console warning without.
3. **ringbuffer library `copy()`**: for a range wrapping past the end of the buffer it returned the whole range as
   the first half and read past the buffer (Lv2Worker uses it). The new LocklessRingBuffer reads through the mask.

### 5. Tests added
- `README_QT6.md` (build steps), `TESTS_QT6.md` (what was tested and the results), `tools/qt6-port/` (the scripts
  used for this version: Qt version resolver, DeprecationHelper rewriter, render-all and WAV comparison scripts).
- `tests/src/core/LocklessRingBufferTest.cpp` (7 tests: capacity, read/read_max, copy across the end, two readers
  limiting the writer, one writer + two reader threads with 2,000,000 objects).

### Added after 01 was packaged (goes out with 02)
- Forrest Cowcat file header (the Consed one, "Based on" line written for LMMS's GPL) on the port's own files:
  `tests/src/core/LocklessRingBufferTest.cpp`, `tools/qt6-port/*.py`, `*.sh`, `ringbuffer_diff.cpp`.
  Not on files that exist in LMMS (they keep LMMS's headers) and not on third-party code.

## 02 (2026-12-09)

### ZynAddSubFX's XMLwrapper removed: QDomDocument / QDomElement used directly (decided by Forrest Cowcat, option B)
- `Misc/QtXmlWrapper.h/.cpp` (LMMS's class that stood in for Zyn's through `#define QtXmlWrapper XMLwrapper`
  and kept a hidden "current node"), Zyn's unused mxml `Misc/XMLwrapper.h/.cpp` and Zyn's copy of
  `IoHelper.h` are deleted.
- New `Misc/ZynXml.h/.cpp`: free functions in namespace `zynxml`, each one QDom step (`addbranch`, `addpar`,
  `branch`, `getpar127`, …) plus document load/save. No class, no state.
- All ~1,000 wrapper calls in 34 files rewritten (848 `zynxml::` calls now; the ~200 `endbranch`/`exitbranch`
  calls are gone, the end of a branch is the end of its variable's scope) (`tools/qt6-port/zyn_xml_to_qdom.py`, then by hand where needed):
  every branch is now a `QDomElement` variable in the code that writes or reads it —
  `add2XML*(QDomElement &xml, …, bool minimal)` / `getfromXML*(const QDomElement &xml, …)`.
  `minimal` (save only what differs from the defaults; off for the clipboard) was a member of the wrapper
  object and is now a parameter. Presets, PresetsArray, PresetsStore, Master, Part, Microtonal, Config and
  Bank build or load a `QDomDocument` themselves.
- Parameter lookup is by direct child, as Zyn's own XMLwrapper did; LMMS's version searched the whole
  subtree. No difference on any bundled preset or demo project (TESTS_QT6.md, 02 #4).
- Files: read with `std::ifstream` on a UTF-8 `std::filesystem::path`, gzip detected and inflated with zlib in
  memory; written with `std::ofstream` (gzip deflated in memory). Same format as before.
- `ZynXml.h` only forward-declares the QDom classes: Zyn's FLTK interface includes these headers after X11's,
  whose macros break Qt headers. Eight files that got `<cstring>` through the old header include it now.
- Bugs that went with it: the XMLwrapper object leaked on every "branch missing" early return (Presets, PresetsArray,
  Master, Part, Microtonal); the clipboard text came from `new[]` and was released with `free()`; with gzip
  compression on, files were written through a text-mode handle (on Windows every 0x0A byte of the compressed data
  became 0x0D 0x0A); `getparbool` read `val[0]` of an empty string.
- NOT PORTED YET: ZynAddSubFX's own CxxTest files in `zynaddsubfx/src/Tests` (not built by LMMS) still use
  XMLwrapper; marked at the top of each.

### Shims removed (ZynAddSubFX)
- `ThreadShims.h` (only three standard includes left of a former MinGW thread shim) deleted; the nine files
  include `<mutex>`, `<thread>`, `<condition_variable>` themselves.
- `ZynSema`: one standard-C++ semaphore (std::mutex + std::condition_variable) on every platform; the POSIX
  `sem_t` branch for Linux is gone. `getvalue()` now reads the count under the lock (it was a data race).
- Zyn's file handling on `std::filesystem` with UTF-8 paths, the same on every platform: Bank (opendir/readdir,
  mkdir/_wmkdir + toWString, rename, remove), PresetsStore (opendir/readdir, remove), `fileexists` (stat).
  Directory iteration uses `increment(error_code)`, so nothing throws.
- BSD `err.h` (`errx`, `warnx`, `warn`, Linux only) replaced by `fprintf(stderr, …)` everywhere, so the
  `#ifndef WIN32` branches and the MSVC `add_compile_definitions(WIN32)` workaround are gone.
- `-fpermissive` (nonconforming code accepted with warnings) removed from Zyn's GCC flags; it builds without it.

### Bugs of the original fixed
1. **184 of the 954 bundled ZynAddSubFX presets never loaded** (all of Collection, olivers-100,
   the_mysterious_bank_4): they declare `<?xml version="1.0f" …?>`, which QtXml rejects, and the part silently
   kept its defaults. The declaration is dropped before parsing (the data is UTF-8, the default).
2. **Zyn "New bank" always failed** once the bank root folder existed (`mkdir` of the root returned EEXIST and
   was treated as an error). Root is created if missing; the new bank folder itself must still be new.
3. Zyn `legalizeFilename`: `isalpha`/`isdigit` of a negative `char` (every UTF-8 byte) is undefined behaviour
   (MSVC's debug runtime asserts). Uses `unsigned char`; non-ASCII still becomes `_` as before.
4. calf distortion modules: the meter read `out[1]`, never written in the mono branch (stack garbage on the meter).
5. Zyn `Bank::newbank` closed the result of `fopen` without checking it (crash if the marker file can't be made).
6. **Crash "Invalid channel count" / Oscillator segfault under load (the Greippi "hang" of 01)**: Lb302 queues the
   notes it gets and starts them in its own play(). When that ran before a note's playNote() in a period, the note
   stayed queued; if it finished in that period it went back to NotePlayHandleManager and the next period gave the
   same memory to a note of another instrument — and Lb302 then wrote `m_pluginData = this` into it.
   AudioFileProcessor / TripleOscillator read Lb302 as their own note data. Found with AddressSanitizer +
   UndefinedBehaviorSanitizer and a per-handle history. Lb302 now marks notes it has queued but not started, so
   their release reaches `deleteNotePluginData()`, which takes them out of the queue (entries made atomic).
7. Mixer: a channel's `m_muted` was read before it was first set (uninitialised on the first period) and, for
   receivers later in the list, from the previous period while worker threads could already read it. All mute
   states are now updated before any channel is processed.
8. caps Preamp/Amp (12AX7 tube table): read one float past the table for inputs just below its end.
9. SampleThumbnailCache: building the waveform thumbnail read one peak past the end (AddressSanitizer,
   every project with samples).

### Third-party warnings fixed (GCC: 97 → 0)
- C++20 enum/float arithmetic (77): constant-only anonymous enums turned into `static constexpr int`
  (calf monosynth/metadata/organ/osc, game-music-emu Gb_Apu); explicit casts where the enum has other members
  (caps Amp/Clip/VCO/Chorus/SweepVF/TwelveAX7, reSID, calf compressor `sc_mode`). Values unchanged.
- calf `frequency_crosshair_label`: string built with bounded `snprintf` per line instead of `sprintf`/`strcpy`
  into 1 KB buffers. Same text.
- Zyn FLTK UI (`.fl`): label buffers sized for any `int`, one-line `if`s split. Microtonal: bounded copy of the
  description instead of a truncating `snprintf`, and the length scan can no longer run past the buffer.

## 03 (2026-12-09): audit of every bundled data file

Asked by Forrest Cowcat after the Zyn presets that never loaded: are there more like that? Every file in
`data/` was loaded the way LMMS loads it (`tools/qt6-port/DataAuditTest.cpp`, results in TESTS_QT6.md 03).

### Bugs of the original fixed
1. **DrumSynth: 4 bundled sounds did not load as made** (`drumsynth/misc_fx/multi-ping` came out silent;
   `frequency_revolution`, `my_atari_memory`, `new_sweep` lost the settings after their long envelope line).
   The .ds reader read lines into a 200-character array; on a longer line `getline()` failed, the loop stopped,
   and that key and every key after it in the file fell back to its default. Lines are read into `std::string`.
2. **Crash when an instrument with its own play handle (OpulenZ, Lb302, ZynAddSubFX, Sf2/Gig player, VST, …)
   is created and removed before the next audio period**, e.g. presets loaded back-to-back:
   `AudioEngine::removePlayHandlesOfTypes()` only looked at the running handles, not at the ones added since the
   last period, so the next period played the handle of a deleted instrument. Found loading all presets in a row.
   Those handles are now removed too, as `removePlayHandle()` already did.
3. The two bundled ZynAddSubFX master files (`olivers-100/lead-combi.xmz`, `organ-combi.xmz`) carry the same
   `version="1.0f"` declaration and also load now (02 bug 1).

### Checked and fine (no change)
- All 175 LMMS presets (.xpf) load into the instrument they were made for (13 instruments, old formats included).
- All 1,004 samples (ogg, flac, wav, DrumSynth) decode; all 570 images (png, svg) load; the 4 wavetables
  (`data/wavetables/*.bin`) are opened at start-up and match their size (20,475 doubles each).
- Sample files referenced by the demo projects and presets resolve (old names are mapped by the project
  upgrade, e.g. `jungle01.ogg` → `jungle01 - 168 BPM.ogg`) — except `samples/shapes/smooth_inv_saw.ogg` and
  `empty.wav` in a few demos. Those sit in TripleOscillator oscillators that are not set to "user-defined
  wave", so nothing plays from them; left as they are.

### Not done yet (next versions)
- The MSVC build on Windows (01 and 02 not built there yet) and fixing its warnings.
- CI's Linux / MinGW jobs and `doc/wiki` still describe Qt 5 (NOT PORTED YET, see 01).
- ZynAddSubFX's CxxTest files (NOT PORTED YET, see above).
- Apple libc++ `std::atomic<std::shared_ptr>` check when building for macOS.
- Greippi render hang seen once under heavy load in 01 (not reproduced since).

## 04 (2026-12-09): the look of Ardour Florida Edition (Cowcat Blue)

Asked by Forrest Cowcat: "把界面风格跟ardour那边对齐 ardour那边用了多少种颜色 和字号还有字体 这边也要用同款方案".
Source of the scheme: `ardour-qt_9.10.0.51` (Original Mix 9.10.0.31 / .36 / .37) - `qt6_ardour/cowcat_blue_theme.cc`,
`libs/gtkmm2ext/ytk_text.cc` (`system_font`), `qt6_ardour/ui_config.cc` (`reset_gtk_theme`).

### What Ardour uses
- **Colours**: the theme has 58 named colours (47 different values; 430 names point to them, 41 of them with a
  transparency). Cowcat Blue sets 15 of its own: the layers #0F131B (deepest), #161B24 (panels), #1C2330,
  #232B39 (buttons, the Cowcat blue), #2B3443, #304057 (navy: track headers, mixer strips), #334055 (hover);
  text #E6EDF5, dimmer text #B8C2CF, grey text #68707C; #46A0FF pressed / selected; Qt green #41CD52
  (waveforms); LED amber #FFC400 (selected, meters below -18 dB); meter grey #D0D0D0 and white. The other 32
  are the original's alert / content colours, kept.
- **Font**: one family, the system's own (Segoe UI on Windows); the system's fixed font only where columns must
  line up; no bundled fonts; digits of one width.
- **Sizes**: four, from the system's size N: small N - 1, normal N, large 1.5 N, huge 3 N (Windows 100 %:
  8 / 9 / 13.5 / 27 pt).
- Buttons: rounded corners (3.5 px), flat; pressed #46A0FF.

### What LMMS used (the original)
- `data/themes/default/style.css`: **204** different colours (191 without counting transparency): 109 greys, 26
  greens (LMMS's green used for selection, focus, notes, clips, loop, meters, the menu line), the rest other
  hues; gradients on every button, tool bar and title bar. Plus colours written in the GUI code (15 of them are
  changed here, see 5 and 6) and 23 pictures in LMMS green.
- Font: Qt's default (already the system's), with sizes in pixels: 10 / 11 / 12 / 14 px and 7 / 8 pt in the
  style sheet, 10 / 12 / 14 px as named sizes in the code, and sizes computed to fit (piano keys, notes,
  graphs).

### Changes
1. **include/CowcatBlue.h** (new, the port's own): the colours, with Ardour's names. The style sheet generator
   and the C++ code read them from here.
2. **data/themes/default/style.css** is generated by **tools/qt6-port/gen_cowcat_blue.py** from the original
   sheet (as Ardour's `cowcat_blue_theme.cc` is from `dark-ardour.colors`). Counted without transparency, the
   program's own parts (everything but the plugins' blocks) went from **122 colours to 35**: the 13 Cowcat
   Blue colours, 5 of Ardour's role colours, black and white, and 15 LMMS hues kept on purpose. The instrument /
   effect plugins' blocks keep their **58** colours (their knobs go with their background pictures: NOT PORTED
   YET, they change with the plugins' own look - Cowcat Bundle). By role:
   - greys -> the layer of their role (windows / panels / editors #161B24, entries / tool tips / work area
     #0F131B, buttons #232B39, track headers and mixer strips navy #304057, hover #334055, text #E6EDF5 /
     #B8C2CF / #68707C);
   - LMMS's green, by what it meant there: selection, focus, selected tab, chosen tool, open window, side-bar
     page -> #46A0FF with dark text; notes, note clips, the sample clip waveform, envelope / LFO graph line,
     the oscilloscope's left channel -> Qt green #41CD52; selected notes and selected clips -> LED amber
     #FFC400; the loop -> Ardour's loop colour #526D94; the menu's green top line -> no colour ("colour only
     shows state");
   - Ardour's role colours where LMMS has the same thing: mute on #E0E000, solo on #3DCC4C, piano keys
     #B8C2CF / #334055 and a pressed key #BB2828, grid lines bar #FFFFFF / beat #B8C2CF / step #68707C
     (piano roll, automation editor, song editor), knob track #526D94 (the pointer and value light grey -
     LMMS draws both in one colour, and the blue could not be read on the knob), bar sliders #526D94;
   - kept: automation purple, pattern teal, record / step-note red, the oscilloscope's right and other channels,
     clip text and marker colours;
   - all LMMS buttons (tool buttons, "btn" buttons, track buttons, mute / solo, track names, plugin list
     entries, window buttons): flat, rounded 3.5 px (Qt rounds to 4 px), outline #0F131B; hover #334055;
     pressed / on #46A0FF with dark text. Tool bars, side bar, title bars: flat layers instead of gradients.
   - Line widths unchanged (as the Ardour port keeps the original's widths).
3. **Fonts** (`include/FontHelper.h`): Ardour's four sizes. LMMS's named sizes pick the size: 10 px -> small,
   12 px -> normal, 14 px -> large (on Windows 100 %: 8 / 9 / 13.5 pt; before 7.5 / 9 / 10.5 pt). Sizes made to
   fit a shape stay in pixels, as in Ardour. 7.5 pt itself counts as small (LMMS's small size is exactly 7.5 pt;
   Ardour's limit is "below 7.5"). Digits of one width everywhere (`tnum`, also set on the program font in
   GuiApplication). `LmmsStyle` converts every `font-size` of the loaded style sheet the same way (10 px,
   7 pt -> small; 11 / 12 px, 8 pt -> normal), so the classic theme and users' themes follow the rule too.
   No monospace text in LMMS, so the fixed font is not used. Larger text means longer names are cut sooner
   (track names, the mixer strips' names: 14 px -> 13.5 pt).
4. **The mixer meter** (`Fader`): Ardour's levels - amber below -18 dB, grey to -3 dB, white to 0 dB, red above
   (was green below -12, green to yellow -12..-6, yellow to 0, red); new style property `peakHot` (white). The
   peak hold bar is white at every level (Ardour 9.10.0.36).
5. **The palette** (`LmmsPalette`): window text was LMMS's green -> #E6EDF5; buttons #161B24; highlight
   #46A0FF with dark text (was the window colour); plus, as Ardour sets them: alternate rows, place-holder
   text, tool tips; new style property `disabledText` -> insensitive text grey #68707C (only when the theme
   names it). `LmmsStyle`'s frame drawing took its light edge from the highlight, which is now blue: it takes
   the button layer #2B3443. The window title bar and MDI button colours -> Cowcat Blue.
6. **Colours in the code** -> `CowcatBlue.h`: project notes (background, text), track background, combo box
   and LED check box text and shadow, LFO graph text, the oscilloscope's "Click to enable", the graph cursor.
7. **Pictures** (**tools/qt6-port/gen_cowcat_images.py**, from the original pictures; only the green pixels
   change, shading kept): knob bodies (knob01/02/03/05) -> #232B39; pressed keys of the instrument window's
   keyboard -> #BB2828; SEND / LFO multiplier "on" labels -> #46A0FF; slider grips and the mixer fader
   handle -> #B8C2CF / #68707C. **Kept green on purpose**: the LCD digits (Ardour's clocks are green,
   #78CD2F) and the green LEDs (Ardour's active LED, #3DCC4C). Not touched: the LMMS logo pictures (icon,
   splash - Beetmatics later). Unused, left: `pr_*_key_*_pressed.png`, `loop_point.png`.
8. The classic theme is kept and can still be chosen (Edit -> Settings), as Ardour keeps its other themes.
9. **The system's own file dialogs** (`FileDialog`): the original forced Qt's drawn dialog everywhere
   (`DontUseNativeDialog`; found in 04 - TESTS W4 of 01-03 wrongly said Windows' dialog). Now every open /
   export / import / folder choice is the system's own (Windows' on Windows). **File → Save As keeps Qt's drawn
   dialog** (decided by Forrest Cowcat): `VersionedSaveDialog` puts LMMS's version + / - buttons and "Save
   Options" inside it, which the system's dialog cannot hold. LMMS's file icons and side-bar places only exist in
   Qt's drawn dialog, so they moved from the constructor into `FileDialog::useQtDrawnDialog()` (new, protected),
   which Save As calls first. (On Linux without a desktop file-dialog service Qt draws its own anyway.)

10. **Configure: SWH is skipped unless Perl can really run its generator** (found on Forrest's Windows build of 04).
    SWH's `ladspa/makestub.pl` needs Perl with `List::MoreUtils` and `XML::Parser`. The original checked only
    List::MoreUtils, inside `plugins/LadspaEffect/swh/CMakeLists.txt`, and stopped the whole configure when it was
    missing (Cygwin's Perl), while a missing Perl just skipped SWH; and a Perl whose XML::Parser cannot load
    (Strawberry Perl in a window opened before its install: its Expat DLL folder `C:\Strawberry\c\bin` was not on
    PATH) passed the configure and then failed the build at the first SWH file. Now the top-level `CMakeLists.txt`
    loads both modules: SWH is built only if both load, otherwise the summary says
    `Skipping, perl module(s) <names> missing or not loading (<perl>)`. README step 3 has the PATH line.
    (Also seen on that build: vcpkg's pcre2 first failed once with an SSL error on `api.github.com`; on the next
    try it built normally. An override of the pcre2 recipe made for it in between is not in the package - not needed.)

11. **Translations are built again** (`data/locale/CMakeLists.txt`; found on Forrest's Windows configure of 04,
    "Cannot generate locales", and the same on Linux). The original reads `Qt6_LUPDATE_EXECUTABLE` /
    `Qt6_LRELEASE_EXECUTABLE`, which Qt 6 does not set (Qt 5 had `Qt5_...`), so with Qt 6 no `.qm` file was ever
    built and Edit -> Settings offered only English. Now the tools are Qt 6's own targets `Qt6::lupdate` /
    `Qt6::lrelease`: all 39 languages are built with the program (zh_CN.qm 174 KB) and LMMS starts in Chinese when
    chosen. (The "Found ...: .../debug/..." lines of that configure are only the messages of LMMS's find modules,
    which print the first library they see; the build links the Release libraries - vcpkg maps RelWithDebInfo to
    Release.)

### Not done yet
- The instrument and effect plugins' own looks (knob colours in the style sheet, background pictures).
- The MSVC build of 01-04 on Windows and its warnings (clang's narrowing checks show a few existing ones in
  the files touched here - Fader, Knob, Graph, Oscilloscope, LfoGraph and some headers; not changed until the
  MSVC log shows which ones MSVC reports).

## 05 (2026-12-10): the MSVC warnings of the Windows build of 04

Forrest's Windows build of 04 (VS 2026, MSVC 19.52, `/W3`): 0 errors, **103,925 warning lines**; without the
repeats (one header line counted once) **24,404 places**: C4305 22,544, C4244 1,487, C4996 265, C4267 69,
C4805 8, C4251 7, C4018 6, C4273 3, C4334 2, C4723 2, C4756 2, C4099 1, C4101 1, C4828 1, and one C4244 inside
MSVC's own `<numeric>` (a call in calf). 99 % of them were in the bundled third-party LADSPA effects (SWH,
caps, calf, tap, cmt). Every one is fixed in the code; nothing is switched off (no `_CRT_SECURE_NO_WARNINGS`, no
`/wd`, no `#pragma warning`). Each changed file says so in its first line, or at the change.

How: the MSVC log gives file and line; clang on Linux (`-Wconversion` family, with source ranges) gives the exact
expression and the type it is converted to at those lines; the fix goes there. Checked afterwards by comparing the
machine code of every object file with 04's (TESTS 05).

### 1. Float literals in data tables (C4305, 22,141 lines)
The amp-cabinet impulse responses of SWH (`ladspa/impulses/*.h`, 19 files), caps' `waves/money.h`,
`waves/click.h`, `dsp/r12ax7.h`, `Cabinet-Models32.h`: `float` arrays written with `double` literals
(`0.000226`). Each of the 94,900 literals on a flagged line got an `f`; for every one it was checked that the
`f` literal is the same `float` as the `double` literal rounded (0 differences). calf's parameter tables
(`metadata.cpp`, inside its macros): 42 literals, same check.

### 2. Conversions written out (C4244 / C4305 / C4267, about 1,900 places)
- `double` → `float`, `int` / `size_t` → `float`, `float` → `int`, 64 → 32 bit: an explicit `static_cast<T>(…)`
  (C files: `(T)(…)`) around the converted expression, T the type it was converted to anyway; a `double` literal
  that is exactly a `float` gets `f` instead. Compound assignments (`x *= d` with `x` float, `d` double; 98) are
  written `x = static_cast<float>(x * (d))`, which is what `*=` does, so the arithmetic stays in `double`.
- `float` → integer with a constant: `asc_led = 0.f` (an `uint32_t`) → `= 0`; tap's integer `rms_t` / `dyn_t` /
  `rev_t` set from `0.0f` → `0`; `? 1 : 0` into a float → `? 1.f : 0.f`.
- In templates the cast names the template's type (`T`, `U`, `Coeff`), not the type of one use.
- LMMS's own code (about 80 places): container sizes to `int` / `unsigned` (Mixer, Microtuner, RenderManager,
  Sample, Track, PianoRoll, SetupDialog, MidiEvent, ComboBoxModel, …), `uint64_t` / `intptr_t` to `long` / `int`
  where the API takes those (AudioResampler for libsamplerate, Lv2, RemoteVstPlugin's VST calls).
- 18 casts from 02 (GCC fixes) had their two types the wrong way round (`static_cast<float>(static_cast<uint32_t>
  (srate) * x)` where the outer one must be `uint32_t`): same values, but MSVC still warned; turned round.
- Zyn's FLTK UI: fixed in the `.fl` files (the `.cxx` are generated): 47 places, plus 11 `sprintf` → `snprintf`
  into the same buffers.

### 3. C library functions MSVC calls unsafe (C4996, 265)
- `getenv` (LMMS, 11): `qEnvironmentVariable` / `qEnvironmentVariableIsSet` / `qEnvironmentVariableIsEmpty`.
  Also a bug fix on Windows: `getenv` gives the variable in the ANSI code page, so a path in `LMMS_DATA_DIR`,
  `LMMS_PLUGIN_DIR`, `LADSPA_PATH`, `LMMS_THEME_PATH` with other than ASCII letters came out wrong; Qt reads it
  as Unicode.
- `getpid` (4): `QCoreApplication::applicationPid()` (same number).
- `strdup` (210, tap and calf): `tap_strdup` in `tap_platform.h`, `calf_utils::duplicate_string` in `calf/utils.h`
  - `malloc` + `memcpy`, what `strdup` does; the strings are freed with `free` as before.
- `sprintf` → `snprintf` with the buffer's size (calf, cmt, Zyn UI); `strcpy` → `memcpy` of a known length
  (cmt, RemoteVstPlugin's vendor / product strings) or a `const char*` (DrumSynth's section names);
  `strncpy` → `memcpy` (portsmf, length known); `strerror` → `std::generic_category().message()` (calf);
  `fopen` → `std::ifstream` (calf `load_file`) and `QFile` (Patman, see bug 5); `sscanf` / `strtok` in
  DrumSynth → `strtof` / `strtol` and a `strtok`-rule tokenizer with the position kept by the caller, each giving
  the same answers as before (the `sscanf` return values -1 / 0 / 1 included).

### 4. The rest
- C4251 (7): `AudioBuffer`, `AudioResampler`, `ValueBuffer` were exported as whole classes, so MSVC wanted their
  standard-library members exported too. Now the functions defined in the `.cpp` are exported one by one
  (`LMMS_EXPORT` on each); everything else is inline in the header.
- C4273: SWH declared `lrintf` itself, without the C library's `dllimport`; it comes from `<math.h>`.
- C4805 (8): calf compared `float` parameters with `bool` members: `static_cast<float>(bool)`, same result.
- C4018 (6): SWH `iir.h` loops compare an `unsigned long` with a `long`: the `long` cast, as the comparison did.
- C4334 (2): calf FFT `1 << order` into a `size_t` → `size_t(1) << order`.
- C4099: calf `buffer_traits` declared `struct`, used as `class` → `struct`.
- C4101: calf unused exception name dropped.
- C4828: calf `loudness.h` had a Latin-1 `µ` in a comment → `us`.
- C4756: tap de-esser used `INFINITY`, which MSVC defines as a constant multiplication that overflows (and its
  fallback divided by zero) → `HUGE_VAL`, the same infinity.
- C4723: see bugs 6 and 8.

### Bugs of the original fixed (found through these warnings)
1. **calf Orfanidis EQ** (`orfanidis_eq.h`): `std::accumulate(…, 1, multiplies<double>)` - the start value was the
   `int` 1, so the product of the elliptic-integral series was kept in an `int` and cut to a whole number at every
   step (MSVC's C4244 in `<numeric>`). The `Kprime` line next to it already used `1.0`. Now `eq_double_t(1.0)`.
   Affects the elliptic filter design of calf's graphic EQs.
2. **calf analyzer**: `#define sinc(x) (x == 0) ? 1 : sin(M_PI * x)/(M_PI * x);` - called with
   `(2.f * i) / (points - 1) - 1`, `M_PI * x` became `M_PI * (2.f * i) / (points - 1) - 1`: the Lanczos window was
   wrong. Now an inline function. (Display window of the analyzer, not the sound.)
3. **DrumSynth** (`.ds` sounds): an envelope point's number was copied into `char s[8]` without a limit; a number
   longer than 7 characters (the envelope text can be 255) wrote past the end. Now cut at 7 characters.
4. **DrumSynth**: `ver[11]` was read when the version text was only "DrumSynth" (9 characters), i.e. memory
   never written. `ver` starts zeroed now.
5. **Patman** (`.pat` instruments): `fopen` was given the file name in UTF-8; on Windows `fopen` reads names in
   the ANSI code page, so a patch whose path has Chinese (or other non-ASCII) letters did not open. Now `QFile`.
6. **SWH State Variable Filter** (`svf_1214`): `activate` set the filter up with sample rate 0, i.e. 0 / 0, and
   left NaN in the filter until the first `run` set it again (MSVC C4723). Now the plugin's own rate.
7. **calf** `get_gui_xml`: `sprintf` of two strings into `char[64]` could overflow; `snprintf`.
8. **tap Tube Warmth**: three divisions by `D(x)`, which is 0 near 0 (MSVC C4723). In the plugin's range of
   drive the divisors are far from 0; they now never are 0 (`D_divisor`).
Not changed, noted: calf monosynth calls `waves[wave_sqr].make(bl, data, 4)` - the 4 goes to a `bool foldover`
(so `true`); written `true` now, which is what it was. calf's analyzer windows use `(4.f * M_PI * i) / points - 1`
(probably meant `/ (points - 1)`); left as they are.

### Not done yet
- The 32-bit RemoteVstPlugin (VST2 32-bit bridge) is only built on Windows; its MSVC-flagged lines are fixed,
  checked with MinGW here (it compiles; the flagged conversions are gone), MSVC will tell.
- The plugins' own looks (from 04).

## 06 (2026-12-10): the rest of the MSVC warnings, and the grid in FL Studio's look

Forrest's first full Windows build of 05 (from an empty build folder): 0 errors, **758 warning lines, 522 places**:
C4244 / C4305 / C4018 / C4267 in SWH's effects (357, all in the `.xml` sources), ZynAddSubFX's core (≈110),
OpulenZ's `fmopl.c`, FreeBoy's `Multi_Buffer.cpp`, SWH's GSM code, calf, caps, and C4996 (41, Zyn) and C4756 (2).
Why 05 did not catch them: 04's Windows build was incremental (1387 steps, not 1490), so Zyn's core, OpulenZ,
FreeBoy and SWH's GSM code were never compiled in the log 05 was made from; and MSVC writes the SWH lines with
`/` (`G:/dev/.../allpass_1895.xml(59)`), which 05's scripts (and README's warnings list) did not read. Both fixed:
the scripts read both, and the README's list command keeps both.

How, as in 05, plus: clang run with Windows' type sizes (`--target=x86_64-w64-mingw32`: `long` is 32 bits, so
`ptrdiff_t → long` shows), and a cast only where clang's conversion has the same from / to types as MSVC's
message at that line - so no casts MSVC did not ask for. Each changed file says so in its first line (an XML
comment in the `.xml`), or at the change.

### 1. SWH effects (`plugins/LadspaEffect/swh`)
- The generator `makestub.pl`: the port ranges (`LowerBound = 0.0001;` into a `float`, 72 places in every
  plugin) and `buffer_write` (`b = v` with `v` a `double`) now write the cast (`(LADSPA_Data)…`), the same
  conversion as before. CMake now remakes the `.c` files when `makestub.pl` changes too (before only when the
  `.xml` changed, so a generator change was not picked up by an incremental build).
- The code in the `.xml` files: casts as in 05. Each plugin's code is repeated in the `.xml` for its variants
  (allpass_n / _l / _c …) and MSVC reported each repeat under one line number; every repeat is fixed.
- Statements over several lines (dyson compressor, fast lookahead limiter, vocoder, giant flange, harmonic
  generator, ringmod) wrapped whole; `x += d` written `x = (T)(x + (d))`.
- Macros fixed where they are defined: `f_exp(x)` → `f_pow2((float)((x) * LN2R))` (also puts `x` in
  brackets - no caller passed an expression where it mattered), hermes filter's `SETUP_F`, GSM's `STEP`.
- `int`/`unsigned long` comparisons (C4018): the `int` cast to the unsigned type, as the comparison did.
- `long read_space = lastptr - readptr;` (pointer difference = 64 bits on Windows, `long` = 32): `(long)(…)`.
- `? 1 : -1` into a float → `? 1.0f : -1.0f`, `CLAMP(x, 0.0, 1.0)` → `0.0f, 1.0f`, `= 0.0f` into an `unsigned` → `= 0`.

### 2. ZynAddSubFX
- Conversions as in 05; `RND` (`prng() / (INT32_MAX * 1.0f)`) converts explicitly in the macro.
- C4996, replaced, no `_CRT_SECURE_NO_WARNINGS`:
  - `strdup` (LocalZynAddSubFx, 4): Zyn's load / save take `const char*`, so the copies were not needed;
    `config.workingDir` is a `std::string` instead of a `strdup`ed `char*`.
  - `getenv("HOME")` (Bank, Config): `qEnvironmentVariable` (Zyn's core already links Qt Core; as 05 did for LMMS).
  - `strcpy` / `strcat` of the preset type names (Presets, PresetsArray, PresetsStore): `presettypecopy`, which
    copies into the 30-character array and cuts what does not fit (`strcpy` would have run past it).
  - `sscanf` / `fopen` / `fgets` in the tuning files (Microtonal): `std::ifstream` and `strtol` / `strtof`,
    giving what `sscanf` returned (1 / 0 / -1); the `fgets` line rule (at most 499 characters, the new line
    kept) is kept.
  - The note dump (Dump): `std::ofstream` instead of `fopen` / `fprintf`; `ctime` → `QDateTime` (same text form).
  - WavFile: a binary `std::ofstream` instead of `fopen` / `fwrite`.
- C4267: `out_off += smps` (`size_t` into `off_t`) → `out_off = static_cast<off_t>(out_off + smps)`.

### 3. The rest
- calf: `SHELF_PARAMS` / `EQ_BAND_PARAMS` macros (two literals 05 missed: `0.707`, `0.1` → `f`, exact as floats);
  the envelope's `att_level` / `rel_level`: 05 cast one side of `? :` only, so the result was still `double`.
- caps `Chorus.cc`, FreeBoy `Multi_Buffer.cpp`, OpulenZ `fmopl.c`, SWH GSM: casts as in 05.
- tap de-esser, C4756 again: 05's `(float)HUGE_VAL` is a constant overflow too (every constant float infinity
  is, for MSVC). The infinity is now made from its bit pattern (`tap_infinity()`, the optimiser folds it), and
  `mant == INFINITY` is `isinf(mant)` (`mant` is an absolute value, so the same test).

### Bugs of the original fixed (found through these warnings)
1. **Zyn WAV files written in text mode**: `fopen(name, "w")` - on Windows every `0x0A` byte of the samples or
   header gets a `0x0D` before it, so PADsynth's "export samples" and Zyn's recorder wrote broken WAV files.
   Now binary.
2. **Zyn mono WAV size**: the RIFF size took 4 bytes per frame whatever the channels; a mono file (PADsynth's
   sample export) said it was longer than it is. Now `frames * 2 * channels + 36`.
3. **Zyn tuning files that do not open** (`.scl` / `.kbm` missing or unreadable): `fopen` gave NULL and the
   next line was `fseek(NULL, …)`: a crash (tested: 05 crashes, 06 returns the error).
4. **Zyn tuning files left open**: every early `return 2` (a short or wrong file) left the `FILE` open. The
   stream closes itself.
5. **Zyn `.kbm` with a blank line**: `sscanf` returned EOF, not 0, so the check missed it and the value used was
   whatever was in `x` - never set for a header line, the previous key for a map line. Now a blank header line is
   an error (as a wrong one was) and a blank map line is "not mapped" (-1), as `x` is.
6. **Zyn file names with non-ASCII letters** (tuning files, note dump, WAV export): the names are UTF-8 (FLTK),
   `fopen` on Windows reads them in the ANSI code page. Now opened as UTF-8 (`std::filesystem::path`).
7. **Zyn config file name without `HOME`** (Windows usually has no `HOME`): `snprintf("%s", getenv("HOME"))` got
   a null pointer (undefined; the path became `(null)/.zynaddsubfxXML.cfg`). LMMS sets Zyn's working folder, so
   that branch is rarely taken; now an empty `HOME` gives `/.zynaddsubfxXML.cfg`.

### Song-Editor grid: FL Studio's playlist look (requested by Forrest Cowcat: "白线太抢眼了")
04 drew the bar lines white and the beat lines light grey on near-black cells. FL Studio draws the lines darker
than the cells: mid-tone cells, alternating every 4 bars, beat lines darker, bar lines darkest. Measured from
Forrest's FL screenshot and turned to Cowcat Blue's hue (215°), keeping FL's lightness and saturation:
cells `#343F4E` / `#2E3948` (FL `#34444E` / `#2E3E48`), beat lines `#101B2A` (FL `#10202A`), bar lines `#000206`
(FL `#000006`), track separator `#00060F`. In `include/CowcatBlue.h` (`Grid…`) and the generator
`gen_cowcat_blue.py`; `style.css` made again with it (only these 5 lines change).

### Not done yet / noted for Beetmatics
- The piano roll and automation editor still use the 04 grid (white bar lines); FL's look for them later, if wanted.
- Mixer: FL Studio's "Wide" layout and its fader / knob sizes are the target for the Beetmatics stage
  (Forrest's FL screenshots, 2026-12-10).

## 07 (2026-12-10): the last 4 places of the 06 Windows build

Forrest's Windows build of 06 (from an empty folder, 1490 steps): 0 errors, **5 warning lines, 4 places** (from 758 / 522):
- Zyn `Master.cpp` `return text.size() + 1;` into an `int`, and `Bank.cpp` `int i = name.size() - 1` (C4267): clang
  names the type `size_type`, MSVC `size_t`, and 06's matching did not see they are the same; now it does.
  `static_cast<int>(…)` around each.
- SWH dyson compressor `calloc(ndelay, …)` with `ndelay` a `float`, and gong beater `running = strike_duration * fs`
  into an `unsigned int` (C4244): these never showed in 05's log (MSVC put them under another line of the
  repeated code), so 06 had no MSVC message for them. `(size_t)` / `(unsigned int)` casts.
Machine code: Master, dyson compressor and gong beater identical to 05 (Bank differs only by 06's `getenv` change).

Windows result of 07 (Forrest, 2026-12-10, from an empty folder): 1490/1490 steps, **0 warnings, 0 errors**,
ctest 9/9. All 103,925 warning lines of the 04 Windows build are fixed in the code; nothing is switched off.

## 08 (2026-12-10): piano roll and automation editor grid in FL Studio's look; a note for the LMMS developers

### Piano roll / automation editor grid (requested by Forrest Cowcat)
06 changed only the Song-Editor; these two editors still had 04's grid (white bar lines, light grey beat lines on
near-black). Now the same FL look, from the same colours (`include/CowcatBlue.h`, `gen_cowcat_blue.py`;
`style.css` made again - only these 10 lines change):

| Property (both editors) | 07 | 08 |
|---|---|---|
| `background-color` (cells) | `#161B24` | `#2E3948` GridDarker |
| `qproperty-backgroundShade` (every other bar) | white, alpha 10 / 15 | white, alpha 8 - over the cells gives about `#343F4E` GridLighter |
| `qproperty-lineColor` (quantization lines; piano roll: key rows) | `#68707C` | `#1F2A39` GridStep (new: halfway between the cells and the beat lines) |
| `qproperty-beatLineColor` (beats; piano roll: C rows) | `#B8C2CF` | `#101B2A` GridBeat |
| `qproperty-barLineColor` | `#FFFFFF` | `#000206` GridBar |

The Song-Editor has no quantization or key-row lines, so they get a step of their own (`GridStep`), lighter than
the beat lines. No drawing code changed. Notes, piano keys, the automation curve and the value column keep their
colours. The note-velocity area under the piano roll shows the same background (it did before too).

### README_FOR_LMMS.md
A page for the LMMS developers at the top of the package: what this version is, what it is based on, what was
tested where, the bugs of the original that were fixed (with the section of this file for each), and the choices
that differ from LMMS (Qt 6 only, JACK / Carla, the look, the CI).
