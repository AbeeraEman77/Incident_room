# Incident Room — User Guide

## 1. Overview
**Incident Room** puts you in the role of a security analyst investigating a simulated breach at a company server (`app-srv-01`). You inspect evidence files using the built-in **Investigation Toolbox**, uncover flags in the format `FLAG{...}`, and progress through five connected story chapters plus standalone practice challenges.

---

## 2. Getting Started (Start Screen)
1. **Create a new analyst profile:** Type a unique name under *New Analyst Profile* and click **Create & Start**.
2. **Resume saved progress:** Select an existing profile from *Resume Existing Analyst* and click **Continue Selected** (or double-click a profile).
3. **View Scoreboard:** Click **View Scoreboard** to see ranked analyst scores at any time.

---

## 3. Case Map
- **Story Chapters (`ch1-recon` to `ch5-report`):**
  - Chapter 1 starts **Unlocked**.
  - Chapters 2–5 start **Locked**; solving Story Chapter *N* unlocks Story Chapter *N + 1*.
- **Practice Challenges (`practice-1`, `practice-2`, and editor-created challenges):**
  - All practice challenges start **Unlocked** and can be solved in any order.
- **Damaged Challenges:** If a challenge directory on disk is missing files or has invalid JSON, Incident Room displays a non-fatal warning banner and skips only the damaged folder so all valid challenges remain playable.

---

## 4. Challenge Screen, Hints, Scoring & Timer
When you open an unlocked challenge:
- **Incident Briefing & Objective:** Read the story context, question, and expected flag format (`FLAG{...}`).
- **Evidence Files:** Select a file and click **Open in Toolbox** (or double-click it) to open the Investigation Toolbox directly on the appropriate tool.
- **Hints:**
  - Each challenge has up to 3 layered hints.
  - Revealing a hint requires confirmation and deducts **20% of base points** (`points / 5`, integer division).
  - Already-revealed hints remain visible at no extra charge, even after restarting.
- **Flag Submission:**
  - Leading/trailing whitespace is trimmed, and flag comparisons are **case-sensitive**.
  - Wrong guesses increment your attempt counter but **cost 0 points**.
  - Each challenge awards points **once per player**.
  - After solving, the **Case Resolution & Prevention** explanation appears.
- **Timer:** Tracks elapsed seconds from when you first open a challenge until you solve it. It persists across restarts and does **not** reduce your score.

---

## 5. Investigation Toolbox
Click **Toggle Toolbox** (or open an evidence file) to use the five built-in tools:

1. **Log Viewer:** Load `.log` files, filter by text, IP address, or `All` / `Failure` / `Success` / `Other`, and inspect the **Failed Logins per IP** summary (click any IP row to filter by it).
2. **Decoder:** Apply **Base64 Encode/Decode**, **Caesar Encode/Decode** (letters only, preserving case), and **XOR with Key** (UTF-8 text key). Click **Use Output as Input** after any step to chain multi-layer decoding safely, including non-printable binary bytes.
3. **Stego Extractor:** Open `.png` images and click **Extract Hidden Text** to read UTF-8 text embedded in RGB least significant bits (32-bit big-endian length header).
4. **Hex Viewer:** Inspect raw bytes in **Offset**, **Hex**, and **ASCII** columns (refuses files larger than 5 MB).
5. **Wordlist Tester:** Provide a 64-character SHA-256 hex target (or load a hash file) and a wordlist file, then click **Start Search**. Hashing runs off the UI thread with live progress and a **Cancel** button.

---

## 6. Scoreboard
Players are ranked by:
1. Highest total points first.
2. Ties in non-zero points go to whoever reached their score earlier (`MAX(solved_at)`).
3. Ties at 0 points are ordered by profile creation time, then player ID.

---

## 7. Challenge Editor
Instructors can click **Challenge Editor** on the Case Map to create new **practice** challenges without rebuilding the application:
1. Fill in a unique ID, title, order, positive points, flag format, plain flag (`FLAG{...}`), story, question, 0–3 optional hints, attached evidence files, and explanation.
2. Click **Validate & Preview** to verify all fields and inspect the generated `challenge.json` (your plain flag is converted to a SHA-256 hash and is never stored in plain text).
3. Click **Save Challenge** to write the challenge into `AppDataLocation/challenges/<id>/` and load it immediately into the Case Map.
