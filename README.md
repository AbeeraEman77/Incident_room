# Incident Room

**Incident Room** is an offline, single-player Capture the Flag (CTF) desktop game built in **C++17** and **Qt 6 Widgets** with SQLite persistence. You play as a security analyst investigating a simulated company server breach across five connected story chapters and two practice challenges, using built-in investigation tools.

All logs, IP addresses, images, wordlists, and credentials are invented and self-contained. The application never accesses external systems or networks.

---

## Requirements

- **Compiler:** C++17 (tested with MinGW GCC 15.1.0; also supports MSVC with `/W4`)
- **Build system:** CMake 3.21+ (tested with 3.30.5) and Ninja (or Visual Studio / MSBuild)
- **Qt 6:** `Core`, `Gui`, `Widgets`, `Sql` (SQLite), `Concurrent`, `Test` (tested with Qt 6.12.1)

---

## Project Structure

```text
CMakeLists.txt
README.md
src/
  core/                    Game logic static library (incident_core, no Qt Widgets)
  ui/                      Qt Widgets interface and tools (incident_ui)
  main.cpp                 Application entry point
tools/
  asset_generator/         Deterministic C++ generator for all challenge assets
challenges/                Generated built-in challenges (ch1-recon..ch5-report, practice-1..2)
tests/                     13 Qt Test executables registered with CTest
docs/                      Proposal, master prompt, user guide, solution guide, test report
```

---

## Build Steps (Windows / MinGW + Ninja)

Ensure Qt, MinGW, CMake, and Ninja are on `PATH` (adjust paths if your Qt installation differs):

```powershell
$env:PATH = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:PATH
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64" -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1510_64/bin/g++.exe" -DCMAKE_MAKE_PROGRAM="C:/Qt/Tools/Ninja/ninja.exe"
cmake --build build
```

*(If using a multi-config generator such as Visual Studio, build with `cmake --build build --config Debug` and run CTest with `ctest --test-dir build -C Debug --output-on-failure`.)*

The build automatically copies `challenges/` next to `incident_room.exe`.

---

## Regenerating Challenge Assets (Optional)

All challenge files, PNG steganography images, wordlists, and SHA-256 hashes are already generated in `challenges/`. To regenerate them deterministically:

```powershell
.\build\asset_generator.exe --out C:\Project\challenges
cmake --build build
```

---

## Running the Game

```powershell
.\build\incident_room.exe
```

*(Run from a terminal with `C:\Qt\6.12.1\mingw_64\bin` and `C:\Qt\Tools\mingw1510_64\bin` in `PATH`, or launch directly from Qt Creator.)*

Player profiles, progress, solve timestamps, and custom editor challenges are saved offline in your OS `AppDataLocation` (`incident_room.db` and `challenges/`).

---

## Running the Test Suite

```powershell
ctest --test-dir build --output-on-failure
```

UI tests run automatically with `QT_QPA_PLATFORM=offscreen`.
