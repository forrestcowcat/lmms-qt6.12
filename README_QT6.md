# LMMS on Qt 6.12 — build steps (version 08)

Source: `lmms-qt_1.3.0.08` = LMMS master dc2b71e (2026-12-06) with all submodules, ported to Qt 6 only,
with no compatibility layers or shims (see `CHANGES_QT6.md`). Tests and results: `TESTS_QT6.md`.

New in 08: the piano roll and the automation editor get the same FL Studio grid as the Song-Editor (they still
had 04's white lines); `README_FOR_LMMS.md` added for the LMMS developers. No other code changed.

From 07: the last 4 warning places of the 06 Windows build (5 lines: Zyn `Master.cpp`, `Bank.cpp`, SWH dyson
compressor, gong beater) fixed; nothing else changed.

From 06: the 522 warning places the first full Windows build of 05 still showed fixed in the code (files 04's
build had not recompiled - ZynAddSubFX's core, OpulenZ, FreeBoy, SWH's GSM code - and the SWH effects' XML, which
05's scan missed), again with nothing switched off; 7 bugs of the original found through them (`CHANGES_QT6.md`
06). The Song-Editor grid in FL Studio's playlist look: mid-tone cells, lines darker than the cells. The build steps
below now keep Strawberry Perl from supplying the compiler (see step 1).

From 05: every MSVC warning of the 04 Windows build fixed in the code (24,404 places), and 8 bugs of the original.

From 04: the look of Ardour Florida Edition (Cowcat Blue colours, the system font in four sizes, rounded flat
buttons, Ardour's meter levels). Screenshots original vs port: `png/04/` (original left, port right).
The generated files are in the package already; to make them again from an original LMMS source:
`python3 tools/qt6-port/gen_cowcat_blue.py <lmms> .` and `python3 tools/qt6-port/gen_cowcat_images.py <lmms> .`
(the second needs Pillow). Not needed for building.

## Windows (VS 2026, Qt 6.12.0 msvc2022_64, vcpkg)

Plain Windows PowerShell. Every block can be pasted as it is.

### 1. Developer shell, clean PATH

Do this in every new PowerShell window before steps 4-6; without it CMake finds no `cl` ("not a full path and
was not found in the PATH"). If configure already failed that way: run step 1, delete the `build` folder, configure again.

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64
# MSYS2's compilers and libraries must not be picked up by mistake
$env:PATH = ($env:PATH -split ';' | Where-Object { $_ -notmatch 'msys64' }) -join ';'
# Strawberry Perl (step 3) brings its own gcc, cmake and ninja: keep it at the END of PATH, behind Visual Studio
$env:PATH = (($env:PATH -split ';' | Where-Object { $_ -notmatch 'Strawberry' }) -join ';') + ";C:\Strawberry\c\bin;C:\Strawberry\perl\site\bin;C:\Strawberry\perl\bin"
(Get-Command cl).Source
(Get-Command cmake).Source
(Get-Command ninja).Source
```

All three lines must show a folder under `C:\Program Files\Microsoft Visual Studio\18\`. (In 05's first build
Strawberry's folders stood in front: CMake took Strawberry's gcc and Strawberry's older CMake.)

### 2. Unpack

```powershell
New-Item -ItemType Directory -Force G:\dev | Out-Null
Copy-Item D:\BaiduNetdiskDownload\lmms-qt_1.3.0.08.tar.gz G:\dev\
cd G:\dev
tar -xzf lmms-qt_1.3.0.08.tar.gz
cd G:\dev\lmms-qt_1.3.0.08
New-Item -ItemType Directory -Force logs | Out-Null
```

### 3. vcpkg (only the first time — its own copy, pinned, so other projects are not affected)

```powershell
git clone https://github.com/microsoft/vcpkg G:\dev\vcpkg-lmms
git -C G:\dev\vcpkg-lmms checkout 4702e381dbbd9b54d3f7e1eb565cd8981c1814cd
G:\dev\vcpkg-lmms\bootstrap-vcpkg.bat -disableMetrics
```

The libraries in `vcpkg.json` (fftw3, fltk, fluidsynth, libsndfile, lilv, portaudio, sdl2, …) are built during the
first configure; that takes a while (expect 20–60 minutes) and is reused afterwards.

Optional: the Steve Harris (SWH) LADSPA effects — including the vynil fix from 01 — are only built with a Perl
that has the module `List::MoreUtils`. Otherwise the configure summary says `Skipping, …` and everything else is
built. Cygwin's or Git's Perl usually lack the module; Strawberry Perl has it. To include SWH:

```powershell
winget install StrawberryPerl.StrawberryPerl
& C:\Strawberry\perl\bin\perl.exe -MList::MoreUtils -MXML::Parser -e "print 'SWH modules ok'"
```

Step 1 already put Strawberry's folders on PATH (at the end); without `C:\Strawberry\c\bin` Perl's XML::Parser
cannot load its Expat DLL. Never put them in front of Visual Studio's: that folder also has a gcc and a CMake.

If the last line prints an error instead of `SWH modules ok`, install the module with
`& C:\Strawberry\perl\bin\cpanm.bat List::MoreUtils` and check again. Then
configure again (step 4 names this Perl; if you have already configured once, delete the build folder first:
`Remove-Item -Recurse -Force build`). Without Strawberry Perl, leave out the `-DPERL_EXECUTABLE=...` line.

### 4. Configure (log: logs\lmms-08-configure.log)

```powershell
cd G:\dev\lmms-qt_1.3.0.08
cmake -S . -B build -G Ninja `
  --toolchain G:/dev/vcpkg-lmms/scripts/buildsystems/vcpkg.cmake `
  -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl `
  -DCMAKE_BUILD_TYPE=RelWithDebInfo `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/msvc2022_64 `
  -DPERL_EXECUTABLE=C:/Strawberry/perl/bin/perl.exe `
  -DVCPKG_TARGET_TRIPLET=x64-windows `
  -DVCPKG_HOST_TRIPLET=x64-windows 2>&1 | Tee-Object logs\lmms-08-configure.log
if ($LASTEXITCODE -ne 0) { "CONFIGURE FAILED - do not build; send logs\lmms-08-configure.log" } else { "configure ok" }
Select-String -Path logs\lmms-08-configure.log -Pattern 'compiler identification|Strawberry/c/share|SWH LADSPA'
```

The last command must show `MSVC 19.5x` twice, no line with `Strawberry/c/share` (that would be Strawberry's
CMake), and `SWH LADSPA plugins : OK`. `-DCMAKE_C_COMPILER=cl` names Visual Studio's compiler, so a gcc found
first on PATH cannot be taken.

Go on to step 5 only after `configure ok`. If a configure failed half-way, delete the build folder before the
next try: `Remove-Item -Recurse -Force build` (the libraries vcpkg already built come back from its cache).
If vcpkg stops on a download with an SSL / network error, run the same configure again - it continues where it
stopped (finished libraries come back from vcpkg's cache).

At the end CMake prints which parts are built (`Supported audio interfaces`, `Optional plugins`). JACK and
Carla are not built on Windows (decided for this port).

### 5. Build (log: logs\lmms-08-build.log)

```powershell
cmake --build build 2>&1 | Tee-Object logs\lmms-08-build.log
"warnings: " + (Select-String -Path logs\lmms-08-build.log -Pattern 'warning C\d{4}' | Measure-Object).Count
"errors:   " + (Select-String -Path logs\lmms-08-build.log -Pattern 'error C\d{4}|error LNK\d{4}|FAILED:' | Measure-Object).Count
Select-String -Path logs\lmms-08-build.log -Pattern 'warning C\d{4}' |
  ForEach-Object { (($_.Line -replace '^.*?lmms-qt_1\.3\.0\.08[\\/]','') -replace '\\','/') -replace '\s*\[[^\]]*\]\s*$','' } |
  Sort-Object -Unique | Out-File logs\lmms-08-warnings.txt
"unique places: " + (Get-Content logs\lmms-08-warnings.txt | Measure-Object).Count
```

No warning is switched off (`/W3` everywhere, third-party code included). The aim is `warnings: 0`,
`errors: 0`. If any are left, send `logs\lmms-08-warnings.txt` (each line has the file with its folder - with
`/` whichever way MSVC wrote it, so the SWH effects' `.xml` lines are counted too - the line
and the warning; zip it with the build log if both are wanted).

### 6. Tests (log: logs\lmms-08-tests.log)

```powershell
$env:PATH = "C:\Qt\6.12.0\msvc2022_64\bin;G:\dev\lmms-qt_1.3.0.08\build\vcpkg_installed\x64-windows\bin;" + $env:PATH
cd G:\dev\lmms-qt_1.3.0.08\build\tests
ctest --output-on-failure 2>&1 | Tee-Object ..\..\logs\lmms-08-tests.log
cd G:\dev\lmms-qt_1.3.0.08
```

Expected: `100% tests passed, 0 tests failed out of 9`.

### 7. Run

```powershell
$env:PATH = "C:\Qt\6.12.0\msvc2022_64\bin;G:\dev\lmms-qt_1.3.0.08\build\vcpkg_installed\x64-windows\bin;" + $env:PATH
.\build\lmms.exe
```

Render test without the window (the demo that crashed the original at load):

```powershell
.\build\lmms.exe render data\projects\demos\Thaledric-Armageddon.mmpz -f wav -o logs\armageddon.wav 2>&1 | Tee-Object logs\lmms-08-render.log
"{0:N0} KB" -f ((Get-Item logs\armageddon.wav).Length / 1KB)
```

The manual checks to do in the window are listed in `TESTS_QT6.md`, section "Windows".

## Linux (how versions 01 and 02 were tested)

Qt 6.12.0 under `/opt/qt612`, GCC 13, CMake ≥ 3.25, Ninja; Ubuntu 24.04 packages from
`.github/workflows/deps-ubuntu-24.04-gcc.txt` minus the Qt 5 ones, plus `carla carla-dev` if Carla is wanted.

```bash
tar -xzf lmms-qt_1.3.0.08.tar.gz && cd lmms-qt_1.3.0.08 && mkdir -p logs
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_PREFIX_PATH=/opt/qt612 2>&1 | tee logs/lmms-08-configure.log
cmake --build build 2>&1 | tee logs/lmms-08-build.log
grep -c 'warning:' logs/lmms-08-build.log
(cd build/tests && ctest --output-on-failure) 2>&1 | tee logs/lmms-08-tests.log
```

The scripts used for the comparisons (render all demos, compare WAV data, Qt version resolver, DeprecationHelper
rewriter) are in `tools/qt6-port/`.
