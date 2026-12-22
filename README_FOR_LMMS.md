# A Qt 6.12 port of LMMS - a note for the LMMS developers

Hello LMMS team,

this is my port of LMMS to Qt 6.12 (version `lmms-qt_1.3.0.08`). I am sending it as it is, in one piece. It is not
a pull request and not split into one. If any part is useful to you (a bug fix, a test, a warning fix), please
take it. If none of it is, that is fine too.

Forrest Cowcat
GitHub: https://github.com/forrestcowcat

## What it is based on

- LMMS master **dc2b71e** (2026-12-06, 1.3.0-alpha), cloned with `--recursive`, all submodules included.
- Every change in the code carries a comment that says "requested by Forrest Cowcat". `diff -r` against dc2b71e
  shows all of it.
- `CHANGES_QT6.md` describes every change, version by version (01-08).
- `TESTS_QT6.md` lists every test and its result.
- `README_QT6.md` has the build steps for Windows and Linux.

## Where it was built and tested

| Platform | Compiler | Result |
|---|---|---|
| Linux (Ubuntu 24.04) | GCC 13.3, Qt 6.12.0, `-Wall` everywhere, `-DUSE_WERROR=ON` | 0 warnings, ctest 9/9, all 41 demo projects render |
| Windows 10 x64 | MSVC 19.52 (VS 2026), Qt 6.12.0 msvc2022_64, vcpkg, `/W3` everywhere | 1490/1490 steps, **0 warnings**, 0 errors, ctest 9/9; the program opens and plays projects |
| macOS | - | **not built or tested** |

- No warning is switched off anywhere: no `/wd`, no `#pragma warning`, no `-w` or `/W0` for third-party code,
  no `_CRT_SECURE_NO_WARNINGS`.
- The first Windows build (04) printed 103,925 warning lines. All of them are fixed in the code. Most of them
  were in the bundled LADSPA effects. For each type of change, `CHANGES_QT6.md` (05-07) says how we checked
  that the result stays the same:
  - machine code compared object file by object file
  - LADSPA outputs compared bit for bit
  - ZynAddSubFX presets and banks compared before and after
  - demo renders compared

## Bugs of the original that were fixed

These are bugs in dc2b71e itself, not in the port. The section of `CHANGES_QT6.md` gives the details and how each
one was found.

**01 - "Bugs of the original fixed"**
1. SWH vynil: one element of the click table was never set; a demo blew up to ~1e18.
2. A command-line render crashed when a project used a problematic LADSPA plugin, because a message box was shown
   without a GUI.
3. ringbuffer `copy()` read past the buffer for a range that wraps past the end.

**02 - "Bugs of the original fixed"**
1. 184 of the 954 bundled ZynAddSubFX presets never loaded: `<?xml version="1.0f"?>` is rejected by QtXml.
2. ZynAddSubFX "New bank" always failed once the bank root folder existed.
3. ZynAddSubFX `legalizeFilename`: `isalpha` / `isdigit` called on a negative `char`.
4. calf distortion: the meter read `out[1]`, which is never written in the mono branch.
5. ZynAddSubFX `Bank::newbank`: the result of `fopen` was not checked.
6. Lb302's note queue could write into another instrument's note data (crash, "Invalid channel count").
   Found with ASan / UBSan.
7. Mixer `m_muted` was read before it was set, and could be read stale.
8. caps 12AX7 table: read one past the end.
9. SampleThumbnailCache: read one peak past the end.

**03 - "Bugs of the original fixed"** (every bundled data file loaded the way LMMS loads it; the test is `tools/qt6-port/DataAuditTest.cpp`)
1. DrumSynth: 4 bundled `.ds` sounds lost their settings after a line longer than 200 characters
   (`multi-ping` was silent).
2. Crash when an instrument with its own play handle is created and removed before the next audio period
   (for example presets loaded back to back).

**05 - "Bugs of the original fixed"**
1. calf Orfanidis EQ: the product in `std::accumulate` was kept in an `int`, because the start value was `1`.
2. calf analyzer: the `sinc` macro was missing parentheses, so the Lanczos window was wrong.
3. DrumSynth: an envelope number was copied into `char[8]` with no limit.
4. DrumSynth: `ver[11]` was read but never written.
5. Patman: `.pat` paths with non-ASCII letters did not open on Windows.
6. SWH SVF: `activate` divided 0 by 0, so the filter held NaN.
7. calf `get_gui_xml`: `sprintf` into `char[64]` could overflow.
8. tap Tube Warmth: possible division by 0.

**06 - "Bugs of the original fixed"** (all in ZynAddSubFX)
1. WAV files were written in text mode, which corrupts them on Windows.
2. The RIFF size of mono WAV files was wrong.
3. `fseek(NULL)` crash when a `.scl` / `.kbm` file does not open.
4. Tuning files were left open on early returns.
5. A blank line in a `.kbm` file used an uninitialised value.
6. Non-ASCII file names did not open on Windows.
7. `snprintf("%s", NULL)` when `HOME` is not set.

## Choices that differ from LMMS (made on purpose, for my version)

- **Qt 6 only.** The Qt 5 code paths are removed. The minimum is Qt 6.8, tested with 6.12.0. The minimum CMake
  is 3.25.
- **No compatibility layers or shims.** Each one was replaced with Qt 6 or standard C++ directly:
  - DeprecationHelper, IoHelper, ActionGroup, DataprocLauncher
  - the ringbuffer submodule (now `std::atomic`, same algorithm)
  - `hardware_destructive_interference_size` (the fallback table)
  - ZynAddSubFX's XMLwrapper (now `QDomElement` directly)

  The full table is in `CHANGES_QT6.md` 01 and 02.
- **JACK and Carla are linked directly when they are found**, without weak loading. JACK is not built on
  Windows or macOS. The DummyCarla placeholder library is removed.
- **The look is my own theme** ("Cowcat Blue", taken from my Qt port of Ardour):
  - its own colours, the system font in four sizes, flat rounded buttons
  - the Song-Editor, piano roll and automation editor grids follow FL Studio's look
  - native file dialogs everywhere except "Save As"

  The colours have one source, `include/CowcatBlue.h`, and `tools/qt6-port/gen_cowcat_blue.py` regenerates
  `style.css`.
- **CI and the wiki are NOT PORTED YET.** The Linux and MinGW jobs in `.github/workflows/build.yml` still install
  Ubuntu's Qt 5 packages. Ubuntu 24.04 ships Qt 6.4, which is below the 6.8 minimum. `doc/wiki` still describes
  Qt 5 builds.
- ZynAddSubFX's own CxxTest tests are not ported and not built.

## Tools that may be useful on their own

They are in `tools/qt6-port/`.

| Tool | What it does |
|---|---|
| `DataAuditTest.cpp` | Loads every bundled sample, preset, project, image and wavetable the way LMMS does |
| `zynxml_roundtrip.cpp`, `presets_test.cpp`, `bank_test.cpp` | ZynAddSubFX file-handling tests, run against the original |
| `lmms_render_all.sh`, `wav_compare.py`, `ladspa_compare.c`, `objcmp.sh` | Render comparisons and bit-exact checks |

Thank you for LMMS.
