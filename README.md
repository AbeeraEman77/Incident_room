# Incident Room

**Incident Room** is an offline, single-player Capture the Flag (CTF) desktop game built in **C++17** and **Qt 6 Widgets** with **SQLite** persistence. You play as a security analyst investigating a simulated server breach (`app-srv-01`) across five connected story chapters and two practice challenges using five built-in investigation tools.

All logs, IP addresses, steganography images, wordlists, and credentials are deterministic, self-contained, and invented for training. The application never accesses external systems or networks.

---

## Key Features

- **5 Connected Story Chapters + 2 Practice Challenges:** Sequential story progression (`ch1-recon` through `ch5-report`, up to `1000` points) plus open practice challenges (`practice-1`, `practice-2`).
- **5 Built-in Investigation Toolbox Tools:**
  - **Log Viewer (`LogViewer`):** Filter `.log` files by text, exact/prefix IP, or `All` / `Failure` / `Success` / `Other`, with a **Failed Logins per IP** summary table.
  - **Decoder (`DecoderWidget`):** Chain **Base64**, **Caesar** (letters only, case-preserving), and **XOR with Key** transformations across raw bytes (`Use Output as Input`).
  - **Stego Extractor (`StegoExtractorWidget`):** Extract UTF-8 payloads hidden in `.png` RGB least significant bits (MSB-first bit order with a 32-bit big-endian length header).
  - **Hex Viewer (`HexViewerWidget`):** Inspect raw binary files in **Offset**, **Hex**, and **ASCII** columns (refuses files larger than 5 MB).
  - **Wordlist Tester (`WordlistTesterWidget`):** Test candidate passwords against a 64-character SHA-256 hex target off the UI thread (`QtConcurrent`) with live progress and cancellation.
- **Scoring, Hints, Timer & Scoreboard:**
  - Flag verification trims leading/trailing whitespace, is **case-sensitive**, and compares lowercase hex SHA-256 digests (`FlagChecker`) so plain answers are never stored in `src/` or `challenge.json`.
  - Up to 3 layered hints per challenge; revealing a new hint requires confirmation and deducts `points / 5` (20% of base points). Wrong flag guesses cost `0` points.
  - Persistent per-challenge elapsed timer (does not reduce score) and ranked local scoreboard (highest points first; ties broken by earliest final solve time).
- **Live Challenge Editor:** Instructors can validate, preview, and save new **practice** challenges (`ChallengeCreator`) directly into `AppDataLocation/challenges/<id>/` with automatic SHA-256 flag hashing and immediate Case Map reload—no recompilation needed.
- **Standalone Single-File Executable (`IncidentRoom.exe`):** Self-contained Windows GUI launcher with a custom application icon and bundled Qt runtime + built-in challenges.

---

## Built-in Challenges

| ID | Type | Title | Points | Evidence Files | Primary Tool |
|---|---|---|---|---|---|
| `ch1-recon` | Story (1) | Chapter 1: Suspicious Knock | 100 | `auth.log` | Log Viewer |
| `ch2-decode` | Story (2) | Chapter 2: Nightowl's Cipher | 150 | `note.txt`, `intercepted.txt` | Decoder |
| `ch3-hidden` | Story (3) | Chapter 3: Picture Imperfect | 200 | `office.png` | Stego Extractor |
| `ch4-password` | Story (4) | Chapter 4: Weak Links | 250 | `clue.txt`, `target_hash.txt`, `wordlist.txt` | Decoder + Wordlist Tester |
| `ch5-report` | Story (5) | Chapter 5: Final Incident Report | 300 | `auth.log`, `file_transfer.log` | Log Viewer |
| `practice-1` | Practice | Base64 Warm-Up | 50 | `encoded.txt` | Decoder |
| `practice-2` | Practice | Raw Memory Dump | 50 | `dump.bin` | Hex Viewer |

*(Walkthroughs and spoiler answers are documented separately in [docs/solution_guide.md](docs/solution_guide.md).)*

---

## System Architecture & Data Flow Pipeline

Game logic lives entirely in `src/core/` (`incident_core`, zero Qt Widgets headers) and is decoupled from the Qt Widgets interface in `src/ui/` (`incident_ui`).

### End-to-End Runtime & Data Pipeline

![End-to-End Runtime and Data Flow Pipeline](docs/diagrams/pipeline.svg)

<details>
<summary>Text version of the Runtime &amp; Data Flow Pipeline</summary>

```text
+------------------------------------------------------------------------------+
| 1. LAUNCH & PACKAGING PIPELINE                                               |
|                                                                              |
|  [IncidentRoom.exe]  --(1st run: zlib extract + .ready)-->  [LocalAppData    |
|   Win32 Stub + Icon     (Next runs: .ready cache hit)       Runtime Cache]   |
|         |                                                          |         |
|         +-------------------- CreateProcessW ----------------------+         |
|                                      |                                       |
|                                      v                                       |
|                          [incident_room.exe (Qt 6 GUI)]                      |
+------------------------------------------------------------------------------+
                                       |
                                       v
+------------------------------------------------------------------------------+
| 2. CHALLENGE LOADING PIPELINE                                                |
|                                                                              |
|  [Built-in: exe_dir/challenges/] ---+                                        |
|                                     +--> [ChallengeLoader]                   |
|  [Custom: AppData/challenges/]  ----+     (Validates JSON, paths, flagHash)  |
|                                                  |                           |
|                                     Valid challenges + non-fatal warnings    |
|                                                  |                           |
|                                                  v                           |
|                                         [GameManager]                        |
+------------------------------------------------------------------------------+
                 ^                                             ^
                 |                                             |
                 v                                             v
+--------------------------------------+   +-----------------------------------+
| 3. INVESTIGATION & SCORING PIPELINE  |   | 4. PERSISTENCE & EDITOR PIPELINE  |
|                                      |   |                                   |
| [MainWindow Screens]                 |   | [DatabaseManager]                 |
|  (Start, CaseMap, Challenge, Board)  |   |  (Prepared SQLite Queries)        |
|       |                  ^           |   |        ^                          |
|  Open evidence      Clues/flags      |   |        |  Read / Write            |
|       v                  |           |   |        v                          |
| [ToolboxPanel] ----------+           |   | [incident_room.db]                |
|  - .log         -> LogViewer         |   |  (players, progress, solves)      |
|  - .png         -> StegoExtractor    |   |                                   |
|  - *wordlist*   -> WordlistTester    |   | [ChallengeEditorScreen]           |
|  - .txt / .b64  -> Decoder           |   |        |                          |
|  - other (.bin) -> HexViewer         |   |  ChallengeCreator (SHA-256 hash)  |
|                                      |   |        |                          |
| Submit Flag -> [FlagChecker]         |   |        v                          |
|                 (Trim + SHA-256)     |   | Writes custom challenge.json      |
|                      |               |   | & triggers live ChallengeLoader   |
|                      v               |   | reload (no rebuild required)      |
|                [ScoreManager]        |   |                                   |
|                 (Points - Hints*20%) |   |                                   |
|                 Unlocks Chapter N+1  |   |                                   |
+--------------------------------------+   +-----------------------------------+
```

</details>

### Evidence Auto-Routing in `ToolboxPanel`

When a player opens an evidence file from `ChallengeScreen`, `ToolboxPanel::openFileInAppropriateTool` routes it automatically:
1. `.log` -> **Log Viewer**
2. `.png` -> **Stego Extractor**
3. Filename containing `wordlist` or `hash` -> **Wordlist Tester**
4. `.txt` or `.b64` -> **Decoder**
5. Any other file (e.g., `.bin`) -> **Hex Viewer**

### SQLite Persistence Schema (`incident_room.db`)

Stored in `QStandardPaths::AppDataLocation` (on Windows: `%LOCALAPPDATA%\IncidentRoomProject\Incident Room\incident_room.db`) with `PRAGMA foreign_keys = ON`:

![SQLite Persistence Schema ER Diagram](docs/diagrams/er_diagram.svg)

| Table | Primary Key | Columns & Constraints |
|---|---|---|
| `players` | `id` | `id` (`INTEGER AUTOINCREMENT`), `name` (`TEXT NOT NULL UNIQUE`), `created_at` (`INTEGER`) |
| `progress` | `(player_id, challenge_id)` | `player_id` (`FK -> players.id ON DELETE CASCADE`), `challenge_id`, `status`, `hints_used` (`0`), `attempts` (`0`), `started_at` |
| `solves` | `(player_id, challenge_id)` | `player_id` (`FK -> players.id ON DELETE CASCADE`), `challenge_id`, `points`, `solved_at` |

---

## Project Structure

![Project Structure and Build Dependency Architecture](docs/diagrams/project_structure.svg)

<details>
<summary>Expand text directory listing</summary>

```text
Incident_room/
|-- CMakeLists.txt                       CMake build configuration (core, ui, app, tools, 13 tests)
|-- IncidentRoom.exe                     Standalone single-file Windows GUI executable (with icon)
|-- README.md                            Project overview, architecture diagrams, and setup guide
|-- src/
|   |-- main.cpp                         Application entry point (sets AppInfo and window icon)
|   |-- core/                            Headless game logic static library (incident_core)
|   |   |-- AppInfo.*                    Application name, organization, version, directory constants
|   |   |-- Challenge.*                  Challenge model (schema, story, hints, files, flagHash)
|   |   |-- ChallengeLoader.*            Strict JSON validation, path traversal checks, error isolation
|   |   |-- ChallengeCreator.*           Challenge Editor backend (hashes plain flags to SHA-256)
|   |   |-- DatabaseManager.*            SQLite schema and prepared statements (players, progress, solves)
|   |   |-- Decoder.*                    Base64, Caesar shift, and raw-byte XOR operations
|   |   |-- FlagChecker.*                Whitespace trimming and SHA-256 flag digest comparison
|   |   |-- GameManager.*                Session orchestration, chapter unlocking, hints, timer
|   |   |-- HexInspector.*               Offset/Hex/ASCII formatting with 5 MB file guard
|   |   |-- LogAnalyzer.*                Auth/transfer log parser, filters, and per-IP failure counts
|   |   |-- ScoreManager.*               Hint cost calculation (points / 5) and solve scoring
|   |   |-- StegoExtractor.*             PNG RGB LSB embedder and extractor (32-bit big-endian length)
|   |   +-- WordlistTester.*             Threaded SHA-256 wordlist cracker with cancel support
|   |-- ui/                              Qt 6 Widgets layer (incident_ui)
|   |   |-- MainWindow.*                 Screen stack, Dark/Light Fusion theme, toolbox splitter
|   |   |-- StartScreen.*                Analyst profile creation, selection, and scoreboard shortcut
|   |   |-- CaseMapScreen.*              Chapter/practice cards, lock/solve badges, warning banner
|   |   |-- ChallengeScreen.*            Briefing, evidence list, hint confirmation, flag input, timer
|   |   |-- ChallengeEditorScreen.*      Instructor UI for creating/previewing/saving practice cases
|   |   |-- ScoreboardScreen.*           Ranked analyst table
|   |   |-- ToolboxPanel.*               5-tool tabbed dock + automatic evidence file routing
|   |   |-- Tool.*                       Abstract Tool widget base class
|   |   |-- LogViewer.*                  Interactive log search, IP filter, and failure count table
|   |   |-- DecoderWidget.*              Multi-step Base64/Caesar/XOR cipher chainer
|   |   |-- StegoExtractorWidget.*       PNG LSB hidden text extraction UI
|   |   |-- HexViewerWidget.*            Offset/Hex/ASCII inspector UI
|   |   +-- WordlistTesterWidget.*       Off-thread SHA-256 wordlist tester with progress & cancel
|   +-- resources/                       App icon (incident_room.png, .ico), resources.qrc, .rc
|-- tools/
|   |-- asset_generator/main.cpp         Deterministic C++ generator for all built-in challenge files
|   +-- single_exe/                      Single-file Windows bundler (launcher.cpp, pack.py, .rc, .ps1)
|-- challenges/                          Built-in challenge directories (ch1-recon..ch5-report, practice-1..2)
|-- tests/                               13 Qt Test executables registered with CTest
+-- docs/
    |-- diagrams/                        Visual SVG diagrams (pipeline, ER diagram, project structure)
    |-- Incident Room Proposal.md        Original semester project proposal
    |-- Incident Room Master Prompt.md   Detailed technical specification and 13-module build plan
    |-- user_guide.md                    Gameplay, toolbox, scoring, and editor guide
    |-- solution_guide.md                Walkthroughs and flags for built-in challenges (spoilers)
    +-- test_report.md                   Build verification, test suite coverage, and integrity checks
```

</details>

---

## Installation & Setup

### Option 1: Quick Play (Recommended for Players — No Setup Required)

1. Locate or download **`IncidentRoom.exe`** (`C:\Projects\Incident_room\IncidentRoom.exe`).
2. Double-click **`IncidentRoom.exe`** from Windows Explorer, or run it from PowerShell (no `PATH` or Qt setup required):
   ```powershell
   cd C:\Projects\Incident_room
   .\IncidentRoom.exe
   ```
   - No Qt installation or external `challenges/` folder is required.
   - On first launch, it unpacks its bundled Qt runtime and built-in challenges into `%LOCALAPPDATA%\IncidentRoomProject\Incident Room\runtime\<tag>\`.
   - Your analyst profiles, progress, scores, and custom editor challenges are saved offline in `%LOCALAPPDATA%\IncidentRoomProject\Incident Room\incident_room.db` and `challenges\`.

---

### Option 2: Developer & Build Setup (Windows)

#### Prerequisites
- **Compiler:** C++17 — MinGW GCC **15.1.0** (also supports MSVC with `/W4`)
- **Build System:** **CMake 3.21+** (tested with `3.30.5`) and **Ninja** (tested with `1.12.1`)
- **Qt 6:** `Core`, `Gui`, `Widgets`, `Sql`, `Concurrent`, `Test` (tested with **Qt 6.12.1**)
- **Python 3.x** *(only required when repackaging `IncidentRoom.exe` via `tools/single_exe/pack.py`)*

#### Step 1: Install Qt 6 and MinGW Toolchain
1. Download and run the **Qt Online Installer** from https://www.qt.io/download-qt-installer.
2. Install to **`C:\Qt`** using **Custom Installation** and select:
   - **Qt -> Qt 6.12.1 -> MinGW 64-bit** *(installs `C:\Qt\6.12.1\mingw_64`)*
   - **Developer and Designer Tools -> MinGW 15.1.0 64-bit** *(installs `C:\Qt\Tools\mingw1510_64`)*
   - **Developer and Designer Tools -> CMake** *(installs `C:\Qt\Tools\CMake_64`)*
   - **Developer and Designer Tools -> Ninja** *(installs `C:\Qt\Tools\Ninja`)*

#### Step 2: Configure and Build from Source
Open PowerShell in `C:\Projects\Incident_room`:

```powershell
$env:PATH = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:PATH
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64" -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1510_64/bin/g++.exe" -DCMAKE_MAKE_PROGRAM="C:/Qt/Tools/Ninja/ninja.exe"
cmake --build build
```

*(If using a multi-config generator such as Visual Studio, build with `cmake --build build --config Release` and pass `-C Release` to `ctest`.)*

The build automatically compiles `incident_core`, `incident_ui`, `incident_room.exe`, `asset_generator.exe`, and all 13 test executables, and copies `challenges/` into `build/challenges/`.

#### Step 3: Run the Developer Binary or Repackage `IncidentRoom.exe`

- **Run `build\incident_room.exe` directly from PowerShell:**
  ```powershell
  cd C:\Projects\Incident_room
  $env:PATH = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;" + $env:PATH
  .\build\incident_room.exe
  ```

- **Rebuild the standalone single-file `IncidentRoom.exe`:**
  ```powershell
  .\tools\single_exe\build_single_exe.ps1
  ```
  This script performs a Release build, deploys Qt + MinGW dependencies with `windeployqt.exe` into `build/stage/`, packs them with `tools/single_exe/pack.py`, compiles the resource icon + compressed payload (`windres.exe`), and statically links `tools/single_exe/launcher.cpp` into `IncidentRoom.exe`.

- **Regenerate Challenge Assets (Optional):**
  All built-in files, PNG steganography images, wordlists, and SHA-256 hashes are already generated deterministically in `challenges/`. To regenerate them:
  ```powershell
  .\build\asset_generator.exe --out C:\Projects\Incident_room\challenges
  cmake --build build
  ```

---

## Running the Automated Test Suite

Ensure the Qt and MinGW `bin` directories are in `PATH`, then run CTest:

```powershell
$env:PATH = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;" + $env:PATH
ctest --test-dir build --output-on-failure
```

UI tests execute automatically with `QT_QPA_PLATFORM=offscreen`. The suite covers **13 test targets**:

1. `smoke_test` (`test_smoke`) — `AppInfo`, `MainWindow` construction, theme switching
2. `flag_decoder_test` (`test_flag_decoder`) — SHA-256 hashing, trimming, case sensitivity, Base64/Caesar/XOR round trips
3. `challenge_loader_test` (`test_challenge_loader`) — `challenge.json` validation, path traversal/missing-file/duplicate-ID rejection
4. `database_manager_test` (`test_database_manager`) — Player creation, progress upsert, duplicate solve guards, scoreboard tie-breaking
5. `game_score_test` (`test_game_score`) — Sequential story unlocking, `points / 5` hint costs, timer persistence
6. `log_analyzer_test` (`test_log_analyzer`) — Log filtering, failure counts per IP, Chapter 1 deterministic solve
7. `ui_chapter1_test` (`test_ui_chapter1`) — Start screen, Case Map lock states, Log Viewer solve, Chapter 2 unlock & restart persistence
8. `decoder_ui_test` (`test_decoder_ui`) — `DecoderWidget` raw-byte chaining, `practice-1` and `ch2-decode` solves
9. `stego_hex_test` (`test_stego_hex`) — PNG LSB embed/extract round trip, 5 MB hex guard, `ch3-hidden` and `practice-2` solves
10. `wordlist_tester_test` (`test_wordlist_tester`) — Threaded SHA-256 cracking, cancellation, UI responsiveness, `ch4-password` solve
11. `scoreboard_ch5_test` (`test_scoreboard_ch5`) — `ch5-report` solve and `ScoreboardScreen` ranking/tie-breaking
12. `challenge_editor_test` (`test_challenge_editor`) — Editor validation, flag hashing (no plaintext saved), live Case Map reload
13. `end_to_end_test` (`test_end_to_end`) — Full 5-chapter UI playthrough (`1000` pts), restart persistence, damaged-challenge isolation

---

## Documentation

- [User Guide](docs/user_guide.md) — Gameplay walkthrough, toolbox guide, scoring rules, and Challenge Editor instructions
- [Solution Guide](docs/solution_guide.md) — Complete walkthroughs and flags for all built-in challenges *(spoilers)*
- [Test Report](docs/test_report.md) — Build check, test suite coverage, and security/integrity verification
- [Project Proposal](docs/Incident%20Room%20Proposal.md) — Original scope, objectives, and module breakdown
- [Master Prompt](docs/Incident%20Room%20Master%20Prompt.md) — Detailed technical specification and incremental build plan
