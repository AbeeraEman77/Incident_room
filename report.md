# Incident Room — Comprehensive Project Report & Technical Dossier

> **Purpose of this document:** Complete technical and presentable specification of the **Incident Room** project—covering background, architecture, every core and UI module, database schema, challenge design, tooling/single-EXE packaging, incremental development history, verification results, and setup instructions—structured for direct synthesis into a final semester report or presentation.

---

## 1. Executive Summary

**Incident Room** is an offline, single-player Capture the Flag (CTF) desktop training application written in **C++17** and **Qt 6 Widgets** with **SQLite** persistence. Players assume the role of a junior security analyst investigating a simulated breach on a company server (`app-srv-01`) across **five connected story chapters** (`1,000` total story points) and **two standalone practice challenges** (`100` additional practice points), using **five built-in investigation tools** without needing external utilities or internet access.

| Attribute | Verified Specification |
|---|---|
| **Project Name** | Incident Room (`AppInfo::appName() = "Incident Room"`) |
| **Organization / Version** | `IncidentRoomProject` / `0.1.0` |
| **Language & Standard** | C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_EXTENSIONS OFF`) |
| **GUI & Framework** | Qt 6.12.1 (`Core`, `Gui`, `Widgets`, `Sql`, `Concurrent`, `Test`) |
| **Compiler & Build System** | MinGW `g++.exe` 15.1.0 (`-Wall -Wextra`, also supports MSVC `/W4`), CMake 3.30.5, Ninja |
| **Persistence** | SQLite via Qt SQL (`QSQLITE`) with `PRAGMA foreign_keys = ON` |
| **Core Architecture** | 13 headless classes in `src/core/` (`libincident_core.a`, zero Qt Widgets headers) |
| **UI Architecture** | 13 classes in `src/ui/` (`libincident_ui.a`) + `src/main.cpp` (`WIN32` GUI + embedded icon) |
| **Built-in Content** | 5 connected story chapters + 2 practice challenges generated deterministically by `asset_generator` |
| **Extensibility** | Built-in **Challenge Editor** creates, hashes, previews, and hot-reloads new practice challenges without rebuilding |
| **Standalone Distribution** | `IncidentRoom.exe` (~18.12 MB / `18,996,811` bytes): self-contained Win32 single-file launcher with custom icon and zero external DLL dependencies |
| **Automated Verification** | **13 / 13 CTest suites passing** (headless UI tests run via `QT_QPA_PLATFORM=offscreen`), 0 compiler warnings |
| **Repository Footprint** | 101 source, test, challenge, tool, and documentation files |

---

## 2. Background, Problem Statement & Objectives

### 2.1 Problem Statement
Beginner cybersecurity students often struggle with traditional CTF platforms because:
1. Most platforms require constant internet access and browser-based infrastructure.
2. Beginners must install and configure fragmented third-party tools (log parsers, decoders, hex editors, steganography extractors, password crackers) before solving even basic exercises.
3. Most introductory puzzles are isolated one-offs, preventing learners from seeing how clues from reconnaissance connect to lateral artifacts, credential recovery, and final incident reporting.

### 2.2 Project Objectives
1. **Unified Narrative Investigation:** Deliver a five-chapter, single-incident storyline tracing an attack from initial SSH brute-force detection through final exfiltration reporting.
2. **All-in-One Built-in Toolbox:** Ship five integrated analysis tools directly inside the application so learners can open evidence files in one click.
3. **Immediate Feedback & Structured Progression:** Validate flags locally via SHA-256 digests, unlock chapters sequentially, support layered hints with score penalties, and provide post-solve remediation explanations.
4. **Offline Persistence & Multi-Analyst Management:** Save profiles, progress, timers, hints, attempts, and solves in SQLite; support creating, resuming, renaming, and deleting profiles, plus viewing a ranked scoreboard.
5. **No-Rebuild Instructor Extensibility:** Allow instructors to author and live-load new practice challenges through a built-in Challenge Editor.
6. **Clean OOP & Automated Testing:** Enforce strict separation between headless core logic (`incident_core`) and UI (`incident_ui`), tested across normal, edge, and malformed-input scenarios.

### 2.3 Scope & Safety Boundaries
- **Strictly Offline & Simulated:** All hostnames (`app-srv-01`), IPs (`203.0.113.45`, RFC 5737 TEST-NET-3), user accounts, logs, images, and passwords are invented and deterministic.
- **No Real Exploitation or Network Calls:** The application never touches external networks, never attacks real systems, and never executes player-supplied code.
- **Out of Scope:** Multiplayer/online servers, attack-defense matches, and binary exploitation.

---

## 3. System Architecture & Data Flow

### 3.1 Layered Software Architecture
The codebase is split into two static libraries and two executables (plus 13 test executables):

1. **`incident_core` (`src/core/`, static library):** Links `Qt6::Core`, `Qt6::Gui`, `Qt6::Sql`, and `Qt6::Concurrent`. Contains all domain models, file/JSON validators, SQLite persistence, cipher/log/hex/stego/wordlist engines, flag hashing, scoring, and session orchestration. Contains **zero Qt Widgets headers**, enabling isolated headless unit testing.
2. **`incident_ui` (`src/ui/`, static library):** Links `incident_core` and `Qt6::Widgets`. Implements the `MainWindow` screen stack, Fusion Dark/Light QSS theme engine, six screens, splitter-docked `ToolboxPanel`, and five interactive `Tool` subclasses.
3. **`incident_room` (`src/main.cpp` + `src/resources/`):** `WIN32` GUI executable embedding `resources.qrc` (`:/icons/incident_room.png`) and `incident_room.rc` (`incident_room.ico`). Automatically copies `challenges/` alongside the binary post-build.
4. **`asset_generator` (`tools/asset_generator/main.cpp`):** CLI tool linking `incident_core` to deterministically regenerate all 7 built-in challenge folders (`challenges/`).
5. **Single-Executable Bundler (`tools/single_exe/`):** Packages `incident_room.exe`, Qt 6.12.1 runtime DLLs/plugins (`windeployqt`), MinGW runtime DLLs, and `challenges/` into a compressed payload embedded in `IncidentRoom.exe`.

### 3.2 End-to-End Runtime & Data Pipeline
Visual diagrams are stored in `docs/diagrams/`:
- `docs/diagrams/pipeline.svg` — Runtime & Data Flow Pipeline
- `docs/diagrams/er_diagram.svg` — SQLite Entity-Relationship Diagram
- `docs/diagrams/project_structure.svg` — Project Structure & Build Dependencies

1. **Launch & Extraction (`IncidentRoom.exe` -> `incident_room.exe`):**
   - Double-clicking `IncidentRoom.exe` checks `%LOCALAPPDATA%\IncidentRoomProject\Incident Room\runtime\<16-hex-tag>\.ready`.
   - On first run (protected by a Win32 named mutex), it decompresses the embedded `IRBDL001` zlib payload (`45` files, `42.50 MB` raw / `17.31 MB` compressed) into that cache directory and writes `.ready`.
   - On subsequent runs, it skips extraction and immediately spawns `incident_room.exe` via `CreateProcessW`.
2. **Challenge Ingestion (`ChallengeLoader` -> `GameManager`):**
   - Loads from two directories via `ChallengeLoader::defaultDirectories()`:
     - Built-in: `<applicationDirPath>/challenges/`
     - Custom (Editor): `<AppDataLocation>/challenges/`
   - Malformed folders or JSON files generate non-fatal warnings displayed on `CaseMapScreen` without blocking valid challenges.
3. **Gameplay & Evidence Routing (`MainWindow` -> `ToolboxPanel` -> `FlagChecker` / `ScoreManager`):**
   - `ChallengeScreen` lists evidence files and routes double-clicked / opened files via `ToolboxPanel::openFileInAppropriateTool()`.
   - Submitted flags are trimmed and hashed (`FlagChecker`) and compared against `flagHash`.
   - Correct solves deduct hint penalties (`ScoreManager`), record into `solves` (`DatabaseManager`), unlock Story Chapter `N + 1`, and reveal the post-incident explanation.

---

## 4. Complete Module Inventory

### 4.1 Core Library Modules (`src/core/` -> `libincident_core.a`)

| # | Module (`*.h` / `*.cpp`) | Key Classes & Responsibilities | Key Rules, Limits & Implementation Details |
|---|---|---|---|
| 1 | `AppInfo` | `AppInfo` | Static metadata: `appName()` (`"Incident Room"`), `organizationName()` (`"IncidentRoomProject"`), `appVersion()` (`"0.1.0"`), `challengesDirName()` (`"challenges"`). |
| 2 | `Challenge` | `Challenge`, `Type` (`Story`, `Practice`) | Stores `schemaVersion`, `id`, `title`, `type`, `order`, `story`, `question`, `flagFormat`, `flagHash`, `points`, `hints`, `files`, `explanation`, `directoryPath`, and resolves safe relative file paths. |
| 3 | `ChallengeLoader` | `ChallengeLoader`, `SingleLoadResult`, `LoadResult` | Validates `schemaVersion == 1`, required non-empty strings, `type` (`story`/`practice`), positive `points`, `0..3` hints, 64-char hex `flagHash`, unique `id`s across directories; rejects missing files, absolute paths, and `..` path traversal/symlink escapes. |
| 4 | `ChallengeCreator` | `ChallengeCreator`, `Draft`, `ValidationResult`, `SaveResult` | Validates instructor drafts (`isValidChallengeId`), hashes plain `FLAG{...}` with `FlagChecker::hashFlag()` (plaintext is never written to JSON), copies attached evidence files, writes `AppDataLocation/challenges/<id>/challenge.json`, and builds formatted JSON previews. |
| 5 | `DatabaseManager` | `DatabaseManager`, `PlayerRecord`, `ProgressRecord`, `SolveRecord`, `ScoreboardEntry` | Opens `QSQLITE` at `AppDataLocation/incident_room.db` with `PRAGMA foreign_keys = ON`. Uses prepared SQL statements for `createPlayer`, `renamePlayer`, `deletePlayer`, `getPlayerById`, `getPlayerByName`, `listPlayers`, `saveProgress` (upsert), `loadProgress`, `recordSolve` (rejects duplicates), `hasSolve`, and `loadScoreboard`. |
| 6 | `ScoreManager` | `ScoreManager`, `AwardResult` | `hintCost(basePoints) = basePoints / 5` (20% integer division); `calculatePoints(basePoints, hintsUsed)` floors at `0`; `sortScoreboard()` ranks by `totalPoints DESC`, then `latestSolvedAtMs ASC` for non-zero ties, then `createdAtMs ASC`, `playerId ASC`. |
| 7 | `FlagChecker` | `FlagChecker`, `CheckResult` | `normalizeFlag()` trims leading/trailing whitespace (case-sensitive); `isValidFlagFormat()` enforces `FLAG{...}`; `sha256Hex()` / `hashFlag()` use `QCryptographicHash::Sha256` returning 64-char lowercase hex. |
| 8 | `GameManager` | `GameManager`, `ChallengeStatus` (`Locked`, `Unlocked`, `Solved`) | Orchestrates challenge loading, player selection/creation/rename/deletion, sequential story unlocking (Chapter 1 & all Practice challenges start `Unlocked`; solving Story `order = N` unlocks `N + 1`), hint confirmation/deduction, attempt counting, and persistent elapsed timers. |
| 9 | `Decoder` | `Decoder`, `Result` | Pure byte-level `base64Encode`, `base64Decode`, `caesarEncode`, `caesarDecode` (shifts ASCII letters only, preserving case), and `xorWithKey` (repeating UTF-8 key across arbitrary binary `QByteArray` bytes). |
| 10 | `LogAnalyzer` | `LogAnalyzer`, `AuthStatus`, `Entry`, `FilterOptions`, `IpFailureCount` | Parses Linux `auth.log` and `file_transfer.log` lines; tracks `malformedLineCount()`; filters by substring, exact/prefix IPv4, and status (`All`, `Success`, `Failure`, `Other`); aggregates per-IP failure and success counts. |
| 11 | `HexInspector` | `HexInspector`, `LoadResult`, `Line` | Enforces `kMaxFileSizeBytes = 5 * 1024 * 1024` (5 MB) safety limit; formats raw bytes into 16-byte `Offset`, `Hex`, and `ASCII` columns. |
| 12 | `StegoExtractor` | `StegoExtractor`, `EmbedResult`, `ExtractResult` | PNG LSB steganography across `R`, `G`, `B` channels row-by-row in MSB-first bit order; first 32 bits encode big-endian UTF-8 byte length; checks `maxPayloadBytes(image)` and rejects oversized/corrupt payloads or invalid UTF-8. |
| 13 | `WordlistTester` | `WordlistTester`, `Status`, `Result` | Runs `searchWordlistSync` asynchronously via `QtConcurrent::run` + `QFutureWatcher<Result>`; streams wordlist lines, hashes with SHA-256, emits `progressChanged(processed, total)`, and supports responsive cancellation via `std::shared_ptr<std::atomic<bool>>`. |

---

### 4.2 User Interface Modules (`src/ui/` -> `libincident_ui.a`)

| # | Module (`*.h` / `*.cpp`) | Role & Behavior |
|---|---|---|
| 1 | `MainWindow` | Top-level `QMainWindow` (`960x620` min, `1220x760` initial) using `Fusion` style with toggleable Dark (`#0B0E14` / `#2563EB`) and Light (`#F1F5F9` / `#2563EB`) QSS themes, offline status pill, `QStackedWidget` screen router, and horizontal `QSplitter` housing `ToolboxPanel`. |
| 2 | `StartScreen` | Profile entry and management screen: **New Analyst Profile** (`Create & Start`), **Analyst Profiles (Resume or Manage)** list with **Continue Selected** (or double-click), **Rename** (`QInputDialog`), **Delete** (`QMessageBox` confirmation defaulting to `No`), and **View Scoreboard**. |
| 3 | `CaseMapScreen` | Displays analyst name + total score summary, non-fatal damaged-challenge warning banner (`loadWarningLabel`), separate Story Chapters and Practice Challenges card lists with `Locked` / `Unlocked` / `Solved` badges, **View Scoreboard**, **Challenge Editor**, **Switch Analyst**, and **Toggle Toolbox**. |
| 4 | `ChallengeScreen` | Displays story briefing, question, available points, attempts counter, live 1-second elapsed timer, clickable evidence files list (`Open in Toolbox`), 0–3 layered hint buttons with `QMessageBox` confirmation, flag input & feedback banner, and post-solve **Case Resolution & Prevention** explanation panel. |
| 5 | `ChallengeEditorScreen` | Instructor form for ID, title, order, points, flag format, plain flag, story, question, 0–3 hints, evidence file attachments, and explanation; supports **Validate & Preview** (shows hashed JSON) and **Save Challenge** (writes to disk and emits `challengeSaved` for live Case Map reload). |
| 6 | `ScoreboardScreen` | Displays ranked analyst table (`Player`, `Solved`, `Total Points`, `Latest Solve`) with manual **Refresh** and **Back** navigation. |
| 7 | `ToolboxPanel` | Tabbed dock containing the 5 `Tool` widgets + `openFileInAppropriateTool()` auto-routing: `.log` -> `LogViewer`; `.png` -> `StegoExtractorWidget`; `*wordlist*`/`*hash*` -> `WordlistTesterWidget`; `.txt`/`.b64` -> `DecoderWidget`; all others (e.g. `.bin`) -> `HexViewerWidget`. |
| 8 | `Tool` | Abstract `QWidget` base defining `toolName()`, `toolDescription()`, `openFile()`, and `clearTool()`. |
| 9 | `LogViewer` | Displays filtered log table (color-coded by status/theme) alongside a clickable **Failed Logins per IP** summary table and text/IP/status filter bar. |
| 10 | `DecoderWidget` | Supports **Base64 Encode/Decode**, **Caesar Encode/Decode** (configurable shift), and **XOR with Key**, with **Use Output as Input** preserving non-printable raw bytes (`m_inputBytes` / `m_outputBytes`) and hex previewing binary stages. |
| 11 | `StegoExtractorWidget` | Loads `.png` files, previews image and capacity (`maxPayloadBytes`), and extracts hidden UTF-8 text via `StegoExtractor`. |
| 12 | `HexViewerWidget` | Displays `HexInspector` offset/hex/ASCII dump and surfaces size/IO errors for files > 5 MB. |
| 13 | `WordlistTesterWidget` | Accepts 64-char SHA-256 hex (or loads from hash file), selects a wordlist, runs `WordlistTester` off-thread with `QProgressBar` and **Cancel** button. |

---

### 4.3 Entry Point, Resources & Packaging Tools

| Component | Files | Purpose |
|---|---|---|
| **App Entry & Resources** | `src/main.cpp`, `src/resources/resources.qrc`, `src/resources/incident_room.rc`, `src/resources/incident_room.png`, `src/resources/incident_room.ico` | Sets `QApplication` metadata + `windowIcon` (`256x256` PNG) and embeds multi-resolution `.ico` (`16, 24, 32, 48, 64, 256`) into the `WIN32` executable. |
| **Asset Generator** | `tools/asset_generator/main.cpp` | Uses `Decoder`, `FlagChecker`, and `StegoExtractor` to deterministically generate all 7 built-in challenge directories (`--out <dir>`). |
| **Single-EXE Bundler** | `tools/single_exe/launcher.cpp`, `pack.py`, `launcher.rc`, `build_single_exe.ps1` | Deploys Qt + MinGW runtime + `challenges/` via `windeployqt.exe`, compresses 45 files (`42.50 MB` -> `17.31 MB`) into `IRBDL001` zlib format (`payload.bin`), and compiles a statically linked Win32 GUI stub (`IncidentRoom.exe`) with only `KERNEL32.dll`, `msvcrt.dll`, `SHELL32.dll`, and `USER32.dll` imports. |

---

## 5. Database Schema & Persistence (`incident_room.db`)

Stored in `QStandardPaths::AppDataLocation` (Windows: `%LOCALAPPDATA%\IncidentRoomProject\Incident Room\incident_room.db`).

| Table | Columns & Types | Keys & Constraints |
|---|---|---|
| **`players`** | `id INTEGER`, `name TEXT`, `created_at INTEGER` | `PRIMARY KEY (id AUTOINCREMENT)`, `name NOT NULL UNIQUE` |
| **`progress`** | `player_id INTEGER`, `challenge_id TEXT`, `status TEXT`, `hints_used INTEGER`, `attempts INTEGER`, `started_at INTEGER` | `PRIMARY KEY (player_id, challenge_id)`, `FOREIGN KEY (player_id) REFERENCES players(id) ON DELETE CASCADE`, defaults `0` for `hints_used`, `attempts`, `started_at` |
| **`solves`** | `player_id INTEGER`, `challenge_id TEXT`, `points INTEGER`, `solved_at INTEGER` | `PRIMARY KEY (player_id, challenge_id)`, `FOREIGN KEY (player_id) REFERENCES players(id) ON DELETE CASCADE` |

**Scoring & Ranking Rules (`ScoreManager` & `DatabaseManager::loadScoreboard`):**
- Hint cost: `points / 5` (integer division, 20% per hint; max 3 hints). Previously revealed hints cost 0 points to re-view.
- Wrong flag guesses increment `attempts` in `progress` at 0 point cost.
- Each challenge awards points at most once per player (`RecordSolveStatus::DuplicateSolve` protects existing solves).
- Scoreboard ranking order:
  1. Higher `totalPoints` first.
  2. Non-zero point ties broken by earlier `MAX(solved_at)` (`latestSolvedAtMs ASC`).
  3. Zero-point ties ordered by `created_at ASC`, then `player_id ASC`.

---

## 6. Built-in Challenges & Content Matrix

| ID | Type / Order | Title | Points | Evidence Files | Technique & Flag |
|---|---|---|---|---|---|
| `ch1-recon` | Story #1 | Chapter 1: Suspicious Knock | 100 | `auth.log` (200+ lines) | Identify brute-force outlier IP (`203.0.113.45`, 54 failures -> `backup_admin` success). Flag: `FLAG{203.0.113.45}` |
| `ch2-decode` | Story #2 | Chapter 2: Nightowl's Cipher | 150 | `note.txt`, `intercepted.txt` | Reverse chain: Base64 Decode -> XOR (`nightowl`) -> Caesar Decode (shift 3). Flag: `FLAG{photo_holds_the_secret}` |
| `ch3-hidden` | Story #3 | Chapter 3: Picture Imperfect | 200 | `office.png` | Extract UTF-8 LSB payload from RGB pixels. Flag: `FLAG{hash_me_if_you_can}` |
| `ch4-password` | Story #4 | Chapter 4: Weak Links | 250 | `clue.txt`, `target_hash.txt`, `wordlist.txt` (200 entries) | Crack SHA-256 hash using clue (`Bruno`, `2019`). Flag: `FLAG{bruno2019}` |
| `ch5-report` | Story #5 | Chapter 5: Final Incident Report | 300 | `auth.log`, `file_transfer.log` | Correlate `backup_admin`, `bruteforce`, and `payroll.csv` download from `203.0.113.45`. Flag: `FLAG{backup_admin_bruteforce_payroll.csv}` |
| `practice-1` | Practice #1 | Base64 Warm-Up | 50 | `encoded.txt` | Single-step Base64 decode. Flag: `FLAG{warm_up}` |
| `practice-2` | Practice #2 | Raw Memory Dump | 50 | `dump.bin` | Inspect ASCII column at offset `00000060` in Hex Viewer. Flag: `FLAG{look_at_the_bytes}` |

*Story total without hints: `100 + 150 + 200 + 250 + 300 = 1,000` points (1,100 points including both practice challenges).*

### `challenge.json` Format (`schemaVersion: 1`)
Required fields validated by `ChallengeLoader`: `schemaVersion` (`1`), `id` (unique), `title`, `type` (`"story"` or `"practice"`), `order` (`int`), `story`, `question`, `flagFormat`, `flagHash` (64-char hex SHA-256), `points` (`> 0`), `hints` (array of 0–3 strings), `files` (array of safe relative paths existing inside the challenge folder), and `explanation`.

---

## 7. Incremental Development History & Final Enhancements

The project was constructed in **13 planned modules (Modules 0–12)** followed by **post-completion polish and distribution enhancements**:

1. **Modules 0–5 (Foundation & Core Engine):** Toolchain verification, `AppInfo`, `FlagChecker`, `Decoder`, `Challenge`, `ChallengeLoader`, `DatabaseManager`, `ScoreManager`, `GameManager`, `LogAnalyzer`, and Chapter 1 asset generation.
2. **Modules 6–10 (Interactive Gameplay & Full Story):** `MainWindow`, `StartScreen`, `CaseMapScreen`, `ChallengeScreen`, `ToolboxPanel`, `LogViewer`, `DecoderWidget`, `StegoExtractor`/`StegoExtractorWidget`, `HexInspector`/`HexViewerWidget`, `WordlistTester`/`WordlistTesterWidget`, `ScoreboardScreen`, and Chapters 1–5 + Practice 1–2.
3. **Modules 11–12 (Authoring, E2E Verification & Docs):** `ChallengeCreator` + `ChallengeEditorScreen`, full 5-chapter E2E playthrough test, restart persistence & damaged-challenge isolation tests, zero-warning clean build, `README.md`, `user_guide.md`, `solution_guide.md`, and `test_report.md`.
4. **Post-Completion Enhancements Added:**
   - **Custom Icon & GUI Subsystem:** Designed and embedded `incident_room.png` / `incident_room.ico` and enabled `WIN32` subsystem on `incident_room.exe`.
   - **Single-File Windows Executable (`IncidentRoom.exe`):** Created `tools/single_exe/` (`launcher.cpp`, `pack.py`, `launcher.rc`, `build_single_exe.ps1`) so players can launch via a single double-click without terminal or Qt setup.
   - **Analyst Profile Management:** Added `renamePlayer` and `deletePlayer` (with `ON DELETE CASCADE`, confirmation dialog, and duplicate/empty guards) across `DatabaseManager`, `GameManager`, `StartScreen`, `MainWindow`, and automated tests.
   - **Architecture Diagrams & Documentation:** Added visual SVGs (`docs/diagrams/pipeline.svg`, `er_diagram.svg`, `project_structure.svg`), updated `README.md`, and compiled this dossier (`report.md`).

---

## 8. Setup, Build & Execution Reference

### 8.1 Running the Standalone Single Executable (End Users)
- **Double-click:** `C:\Projects\Incident_room\IncidentRoom.exe`
- **PowerShell:**
  ```powershell
  cd C:\Projects\Incident_room
  .\IncidentRoom.exe
  ```

### 8.2 Developer Build & Repackaging (Windows / Qt 6.12.1 + MinGW 15.1.0)
```powershell
cd C:\Projects\Incident_room
$env:PATH = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\mingw1510_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;" + $env:PATH
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64" -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1510_64/bin/g++.exe" -DCMAKE_MAKE_PROGRAM="C:/Qt/Tools/Ninja/ninja.exe"
cmake --build build
ctest --test-dir build --output-on-failure
```
- **Run developer binary:** `.\build\incident_room.exe` (with Qt + MinGW `bin` in `PATH`)
- **Rebuild `IncidentRoom.exe`:** `.\tools\single_exe\build_single_exe.ps1`
- **Regenerate challenge assets:** `.\build\asset_generator.exe --out C:\Projects\Incident_room\challenges`

---

## 9. Testing, Quality Assurance & Security Verification

### 9.1 Automated Test Suite (13 / 13 CTest Suites Passing)
Executed after the latest code changes (`cmake --build build` with 0 errors/warnings; `ctest --test-dir build --output-on-failure` completed in **7.25 sec**, **13/13 passed, 0 failed**):

| # | CTest Target | Executable | Verified Scope |
|---|---|---|---|
| 1 | `smoke_test` | `test_smoke` | `AppInfo` constants, `MainWindow` initialization, Dark/Light theme toggle, toolbox toggle |
| 2 | `flag_decoder_test` | `test_flag_decoder` | SHA-256 (`abc`), whitespace trimming, case sensitivity, Base64/Caesar/XOR round trips & binary bytes |
| 3 | `challenge_loader_test` | `test_challenge_loader` | Valid JSON loading, all missing/invalid field rejections, `..` path traversal, missing files, duplicate IDs, error isolation |
| 4 | `database_manager_test` | `test_database_manager` | Player CRUD, progress upsert, duplicate player & double solve rejection, scoreboard tie-breaking, **rename & cascade delete (`renameAndDeletePlayerCascades`)** |
| 5 | `game_score_test` | `test_game_score` | Sequential story unlocking, missing-chapter safety, `points / 5` hint penalty, repeat-hint safety, persistent timer |
| 6 | `log_analyzer_test` | `test_log_analyzer` | Text/IP/prefix/status filtering, per-IP failure counts, malformed lines, deterministic Chapter 1 solve |
| 7 | `ui_chapter1_test` | `test_ui_chapter1` | Start screen validation, Case Map locks, Log Viewer Ch1 solve, Ch2 unlock, restart persistence, **UI profile rename & delete (`manageProfilesRenameAndDeleteInUi`)** |
| 8 | `decoder_ui_test` | `test_decoder_ui` | Solving `practice-1` & `ch2-decode`, `DecoderWidget` raw-byte chaining across Base64/XOR/Caesar |
| 9 | `stego_hex_test` | `test_stego_hex` | PNG LSB embed/extract MSB-first round trip, capacity/corrupt-length/non-PNG/UTF-8 guards, 5 MB Hex guard, `ch3-hidden` & `practice-2` solves |
| 10 | `wordlist_tester_test` | `test_wordlist_tester` | Found/not-found/empty wordlist, off-thread cancellation with 5 ms UI responsiveness check, `ch4-password` solve |
| 11 | `scoreboard_ch5_test` | `test_scoreboard_ch5` | Deterministic `ch5-report` generation, UI solve via `file_transfer.log`, `ScoreboardScreen` ranking & tie-breaking |
| 12 | `challenge_editor_test` | `test_challenge_editor` | Input validation, duplicate ID rejection, JSON preview & disk verification (hashed flag only), live reload without rebuild |
| 13 | `end_to_end_test` | `test_end_to_end` | Full 5-chapter UI playthrough (`1000` pts), restart persistence, damaged-challenge isolation & warning banner |

### 9.2 Standalone Packaging & Integrity Checks
- **PE Dependency Audit (`objdump -p IncidentRoom.exe`):** Imports only `KERNEL32.dll`, `msvcrt.dll`, `SHELL32.dll`, and `USER32.dll`.
- **Isolated Runtime Launch Test:** Copied `IncidentRoom.exe` into an isolated directory with `PATH` restricted to `C:\Windows\System32;C:\Windows`; verified extraction (`tag=d73454df0e1c114a`) and live window launch (`Title='Incident Room'`).
- **Source & Asset Security:** No plain `FLAG{...}` answers exist in `src/` or `challenges/*/challenge.json` (only in `tools/asset_generator/`, `tests/`, and `docs/solution_guide.md`).

### 9.3 Manual Evaluation Note
- **Five-Student User Trial (from Proposal Section 11):** Not executed in automated testing; reserved for manual evaluation by the project author (difficulty calibration, UI ergonomics, and visual review across dark/light modes).

---

## 10. Requirements Traceability & Future Work

### 10.1 Requirements Traceability Summary
- **Functional:** Player create/resume/rename/delete (implemented), built-in toolbox file opening & auto-routing (implemented), flag verification & sequential chapter unlocking (implemented), hint deduction, timer & ranked scoreboard (implemented), live Challenge Editor (implemented).
- **Non-Functional:** Offline execution (verified), beginner-friendly single-EXE launch with zero setup (`IncidentRoom.exe`, verified), graceful handling of damaged challenges without crashing (verified), responsive UI during off-thread SHA-256 wordlist cracking (verified).

### 10.2 Potential Future Enhancements
1. Local-network (LAN) multiplayer scoreboard and centralized flag submission server for classroom lab sessions.
2. Additional challenge categories (network packet `.pcap` inspection, basic reverse-engineering/strings analysis, and multi-story packs).
3. In-app export/import `.zip` sharing for instructor-created Challenge Editor bundles.
