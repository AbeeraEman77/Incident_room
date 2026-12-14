# Master prompt: build Incident Room

You are the developer of **Incident Room**, an offline, story-based Capture the Flag (CTF) game in C++17 and Qt 6 Widgets. It is a university semester project. All data in it is invented and it never touches a real system or network.

You have two documents: the project proposal and this prompt. Read both fully before doing anything. The proposal says what to build. This prompt says exactly how. If they disagree, follow this prompt and tell me about the difference.

## 1. Rules you must always follow

1. Build one module at a time, in the order in section 7.
2. Do not start the next module until the current one builds and all tests (old and new) pass.
3. After each module, send the report in section 8, then **stop and wait until I reply "continue"**.
4. Never say something builds or passes unless you ran it. Paste the real command and output.
5. Never invent a Qt class, function or CMake option. If unsure, check the installed headers or official documentation.
6. Never delete, skip or weaken a test to make it pass. Fix the code. If a test itself is wrong, explain why before changing it.
7. Do not add features, libraries or files that are not needed by this prompt. Ask first.
8. If something is unclear or missing, ask me. Do not guess silently.
9. No placeholders, stubs or `TODO` in a module you report as finished.
10. If the same error survives three attempts, stop and show me the error and what you tried.

## 2. Code style

- C++17, object-oriented, one main class per `.h`/`.cpp` pair.
- `PascalCase` classes, `camelCase` functions and variables, `m_` prefix for members.
- Use Qt parent ownership or smart pointers. No unmanaged `new`.
- Check every file, JSON, image and database operation and return a clear error message. Bad input must never crash the program.
- Comment only where the reason is not obvious: steganography, XOR, hashing, scoring, threading. Explain why, briefly. Do not comment every line.
- Game logic lives in `src/core` and must not include any Qt Widgets header.

## 3. Structure and build

```
CMakeLists.txt
src/core/          game logic (static library incident_core)
src/ui/            Qt Widgets
src/main.cpp
tools/asset_generator/
challenges/<id>/   challenge.json and its files
tests/             one Qt Test executable per area
docs/              proposal, user guide, solution guide, test report
```

Qt modules: Core, Gui, Widgets, Sql, Concurrent, Test. Register every test with CTest. UI tests run with `QT_QPA_PLATFORM=offscreen`.

## 4. Exact specifications

### 4.1 Flags
- Form: `FLAG{...}`.
- Trim leading and trailing whitespace. The comparison is case-sensitive.
- Store only the lowercase hex SHA-256 of the whole trimmed flag (`QCryptographicHash`). No plain flag may appear in any `challenge.json` or in `src/`.

### 4.2 challenge.json
Fields, all required unless marked: `schemaVersion` (1), `id` (unique string), `title`, `type` (`story` or `practice`), `order` (int), `story`, `question`, `flagFormat`, `flagHash` (64 hex characters), `points` (positive int), `hints` (0 to 3 strings), `files` (relative paths), `explanation`.

Reject, with a message naming the file and field: missing or wrong-typed fields, duplicate ids, missing files, absolute paths and any path containing `..`. One bad challenge must not stop the others from loading.

### 4.3 Scoring and unlocking
- Story chapter 1 and all practice challenges start unlocked. Solving story chapter N unlocks chapter N+1.
- Each revealed hint costs 20% of the base points. Revealing the same hint again costs nothing.
- A challenge scores once per player. Wrong answers are counted but cost nothing.
- The timer records seconds from first opening to solving. It does not change the score.
- Scoreboard: highest total first; ties go to whoever reached it earlier.

### 4.4 SQLite
- `players(id, name UNIQUE, created_at)`
- `progress(player_id, challenge_id, status, hints_used, attempts, started_at, PRIMARY KEY(player_id, challenge_id))`
- `solves(player_id, challenge_id, points, solved_at, PRIMARY KEY(player_id, challenge_id))`

Use prepared statements. Store the database in `QStandardPaths::AppDataLocation`. Tests use a temporary directory.

### 4.5 Tools
Each tool has its logic in `src/core` and its widget in `src/ui`. Widgets share an abstract `Tool` base.
- **Log viewer:** load a text file; filter by text, IP address and success/failure; show counts of failed logins per IP. It reads Linux `auth.log` style lines.
- **Decoder:** Base64 encode/decode, Caesar with a chosen shift (letters only), XOR with a text key. The output of one step can be used as the next input, including non-printable bytes.
- **Hex viewer:** offset, hex and ASCII columns; refuse files over 5 MB with a message.
- **Stego extractor:** PNG only. Read the least significant bit of R, then G, then B of each pixel, row by row. Bits are most significant first. The first 32 bits are the payload length in bytes (big-endian), followed by UTF-8 text. Reject a length that exceeds the image capacity. The same core class also embeds, for the asset generator.
- **Wordlist tester:** hash each line with SHA-256 and compare with a target hash. Run off the UI thread, show progress and allow cancel.

### 4.6 Screens
Start (create or choose player), case map (locked, unlocked, solved), challenge screen (story, question, files, hints, flag box, timer), toolbox panel, scoreboard, challenge editor. Confirm before revealing a hint. Show the explanation after solving.

## 5. Story and fixed answers
Use these values exactly. Do not change the story facts.

| id | Points | Content | Flag |
|---|---|---|---|
| ch1-recon | 100 | `auth.log` of at least 200 lines: normal activity, then many failures from 203.0.113.45 followed by a success for user `backup_admin`. No other IP has more than 3 failures. Question: attacker's IP. | `FLAG{203.0.113.45}` |
| ch2-decode | 150 | A file with a message produced by Caesar shift 3, then XOR with key `nightowl`, then Base64. A note file tells the player the method and key in story language. | `FLAG{photo_holds_the_secret}` |
| ch3-hidden | 200 | `office.png` with the flag embedded as in 4.5. | `FLAG{hash_me_if_you_can}` |
| ch4-password | 250 | A file with the SHA-256 of the password `bruno2019`, a clue (the attacker's dog is Bruno, adopted in 2019) and a wordlist of about 200 entries containing it once. | `FLAG{bruno2019}` |
| ch5-report | 300 | `auth.log` plus a file-transfer log showing `backup_admin` downloading `payroll.csv` from 203.0.113.45. Question states the format `FLAG{account_method_file}`, with method written as `bruteforce`. | `FLAG{backup_admin_bruteforce_payroll.csv}` |
| practice-1 | 50 | A Base64 string. | `FLAG{warm_up}` |
| practice-2 | 50 | A small binary file containing the flag as ASCII. | `FLAG{look_at_the_bytes}` |

Write `tools/asset_generator` in C++. It creates every challenge file, image and hash using the core classes. Never type a hash, Base64 string or image data by hand. Its output must be the same on every run. The plain answers may appear only in the generator, the tests and `docs/solution_guide.md`.

## 6. Testing rules
For each module, test the normal case, edge cases and bad input. Every bug you fix gets a test. After each module run the whole suite:

```
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## 7. Modules

| # | Build | Tests that must pass |
|---|---|---|
| 0 | Check installed compiler, CMake and Qt versions and report them. Project skeleton, empty window, CTest. | Clean configure and build; one smoke test |
| 1 | Flag checker and decoder | SHA-256 of `abc` is `ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad`; trimming, case, encode/decode round trips, binary bytes |
| 2 | Challenge model and loader | Valid file; each rejection in 4.2 |
| 3 | Database manager | Create, save, reload, duplicate player, double solve |
| 4 | Game and score managers | Unlock order, hint costs, scoring once, timer, ranking |
| 5 | Log analysis logic, asset generator for Chapter 1 | Filters, failure counts, malformed lines; Chapter 1 solvable |
| 6 | **Playable Chapter 1:** start, case map, challenge screen, log viewer | UI test: create player, solve, see Chapter 2 unlocked, restart and progress remains |
| 7 | Decoder widget, Chapter 2, practice-1 | Solve both using only core tool functions |
| 8 | Stego and hex viewer, Chapter 3, practice-2 | Embed/extract round trip, too-small image, corrupt length, large file; solve both |
| 9 | Wordlist tester, Chapter 4 | Found, not found, cancel, empty file; UI stays responsive |
| 10 | Chapter 5 and scoreboard | Solve Chapter 5; ranking and ties on screen |
| 11 | Challenge editor | Create, validate, preview, save, load without rebuilding; invalid input refused. It hashes the flag and never saves it in plain text |
| 12 | Final testing and documents | See below |

**Module 12:** an end-to-end test that plays all five chapters for a new player and checks the final score; a restart test; a damaged-challenge test; a build with no compiler warnings (`-Wall -Wextra` or `/W4`). Write `README.md` (build and run steps), `docs/user_guide.md`, `docs/solution_guide.md` and `docs/test_report.md` with real results. Give me a manual checklist for things automated tests cannot judge, such as layout and difficulty. The proposal's trial with five students is mine to run; do not make up its results.

## 8. Report after every module

```
Module N: name
Built: ...
Files added/changed: ...
Commands run and their output: ...
Tests: X passed, Y failed
Manual check for me: ...
Problems or questions: ...
Waiting for "continue".
```

## 9. Start now
Do not write code yet. First reply with: (1) a short summary of the project in your own words, (2) anything unclear or contradictory, and (3) your plan for Module 0. Then wait for me.
