# Incident Room — Test Report

## 1. Test Environment
- **OS:** Windows 11 (x86_64)
- **Compiler:** MinGW `g++.exe` 15.1.0 (`-std=c++17 -Wall -Wextra`)
- **Build Tools:** CMake 3.30.5, Ninja 1.12.1
- **Qt Version:** Qt 6.12.1 (`Core`, `Gui`, `Widgets`, `Sql`, `Concurrent`, `Test`)
- **Headless UI Platform:** `QT_QPA_PLATFORM=offscreen`

---

## 2. Clean Build Check (Zero Warnings)

Command executed:
```powershell
cmake --build build --clean-first
```
Result: All **92 build steps** (`incident_core`, `incident_ui`, `incident_room`, `asset_generator`, and all 13 test executables) compiled and linked with **0 warnings** and **0 errors** under `-Wall -Wextra`.

---

## 3. Automated Test Suite Results

Command executed:
```powershell
ctest --test-dir build --output-on-failure
```

Observed results: **13 / 13 test suites passed (0 failed)** in **4.73 sec**:

| # | CTest Name | Executable | Area Covered | Status | Duration |
|---|---|---|---|---|---|
| 1 | `smoke_test` | `test_smoke` | `AppInfo` constants, `MainWindow` construction | Passed | 0.28 s |
| 2 | `flag_decoder_test` | `test_flag_decoder` | SHA-256 (`abc`), trimming, case sensitivity, Base64/Caesar/XOR round trips, binary bytes, bad inputs | Passed | 0.10 s |
| 3 | `challenge_loader_test` | `test_challenge_loader` | Valid `challenge.json`, all 13 missing-field rejections, type/range/path traversal/missing-file/duplicate-ID rejections, error isolation | Passed | 0.40 s |
| 4 | `database_manager_test` | `test_database_manager` | Player creation, progress upsert, persistence reload, duplicate player & double solve rejection, scoreboard tie-breaking, closed/bad DB checks | Passed | 0.31 s |
| 5 | `game_score_test` | `test_game_score` | Sequential story unlocking, missing-chapter lock safety, `points / 5` hint deductions & repeat-hint safety, single solve scoring, persistent timer, ranking | Passed | 0.42 s |
| 6 | `log_analyzer_test` | `test_log_analyzer` | Text/exact-IP/prefix-IP/status filtering, failure counts per IP, malformed lines, missing file error, deterministic Chapter 1 asset generation & solve | Passed | 0.36 s |
| 7 | `ui_chapter1_test` | `test_ui_chapter1` | Start screen validation/creation, Case Map lock states, opening `auth.log` in Log Viewer, wrong vs right flag, Chapter 2 unlock, restart persistence | Passed | 0.35 s |
| 8 | `decoder_ui_test` | `test_decoder_ui` | Solving `practice-1` & `ch2-decode` using core functions, `DecoderWidget` raw byte chaining across Base64/XOR/Caesar, invalid input errors | Passed | 0.34 s |
| 9 | `stego_hex_test` | `test_stego_hex` | PNG LSB embed/extract round trip & MSB-first bit order, too-small image, corrupt length, non-PNG & invalid UTF-8 rejection, > 5 MB refusal, solving `ch3-hidden` & `practice-2` | Passed | 0.38 s |
| 10 | `wordlist_tester_test` | `test_wordlist_tester` | Found, not found, empty/blank wordlist, bad inputs, off-thread cancel with 5 ms UI responsiveness timer, deterministic `ch4-password` solve | Passed | 0.56 s |
| 11 | `scoreboard_ch5_test` | `test_scoreboard_ch5` | Deterministic `ch5-report` generation, Chapter 5 UI solve via `file_transfer.log`, on-screen `ScoreboardScreen` ranking and tie-breaking | Passed | 0.44 s |
| 12 | `challenge_editor_test` | `test_challenge_editor` | Core & UI input refusal, duplicate ID rejection, preview & disk JSON verified to hash flag (no plaintext), live reload & play without rebuilding | Passed | 0.31 s |
| 13 | `end_to_end_test` | `test_end_to_end` | Full 5-chapter UI playthrough for a new player (score = 1000), full restart persistence check, damaged-challenge isolation & warning check | Passed | 0.47 s |

---

## 4. Security & Integrity Checks Verified
- `src/` contains zero Qt Widgets includes inside `src/core/`.
- `src/` and `challenges/*/challenge.json` contain zero plain challenge answers (`FLAG{...}` format placeholders only).
- `asset_generator` produces deterministic, byte-identical output across repeated runs.

---

## 5. Five-Student User Trial
*Not executed in automated testing — reserved for manual evaluation by the project author.*
