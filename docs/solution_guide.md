# Incident Room — Solution Guide

> [!CAUTION]
> **Spoiler warning:** This document contains the exact answers and walkthroughs for every built-in story chapter and practice challenge.

---

## Story Chapters

### Chapter 1: Suspicious Knock (`ch1-recon`, 100 pts)
- **File:** `auth.log`
- **Steps:**
  1. Open `auth.log` in the **Log Viewer**.
  2. Check the **Failed Logins per IP** table on the right: `203.0.113.45` has 54 failed attempts, whereas all staff IPs have at most 3 failures.
  3. Click `203.0.113.45` (or filter by IP `203.0.113.45` and Status `Success`) to confirm `Accepted password for backup_admin from 203.0.113.45`.
- **Flag:** `FLAG{203.0.113.45}`

### Chapter 2: Nightowl's Cipher (`ch2-decode`, 150 pts)
- **Files:** `note.txt`, `intercepted.txt`
- **Steps:**
  1. Open `note.txt` in the **Decoder** (or read it): encoding was applied as (1) Caesar +3 → (2) XOR with `nightowl` → (3) Base64. Reverse in opposite order.
  2. Open `intercepted.txt` in the **Decoder**.
  3. Select **Base64 Decode** → click **Apply Step** (produces raw bytes containing non-printable values).
  4. Click **Use Output as Input**.
  5. Select **XOR with Key**, enter key `nightowl` → click **Apply Step**.
  6. Click **Use Output as Input**.
  7. Select **Caesar Decode**, set Shift `3` → click **Apply Step**.
- **Flag:** `FLAG{photo_holds_the_secret}`

### Chapter 3: Picture Imperfect (`ch3-hidden`, 200 pts)
- **File:** `office.png`
- **Steps:**
  1. Open `office.png` in the **Stego Extractor**.
  2. Click **Extract Hidden Text** to read the 32-bit big-endian length header and UTF-8 LSB payload across the R, G, B channels.
- **Flag:** `FLAG{hash_me_if_you_can}`

### Chapter 4: Weak Links (`ch4-password`, 250 pts)
- **Files:** `clue.txt`, `target_hash.txt`, `wordlist.txt`
- **Steps:**
  1. Open `clue.txt` in the **Decoder** (to read the text): the suspect's dog is Bruno, adopted in 2019, and the flag format is `FLAG{password}`.
  2. Open `target_hash.txt` in the **Wordlist Tester** (populates the SHA-256 field).
  3. Open `wordlist.txt` in the **Wordlist Tester** (selects the 200-entry candidate list).
  4. Click **Start Search** — matches `bruno2019`.
  5. Wrap the recovered password in `FLAG{...}`.
- **Flag:** `FLAG{bruno2019}`

### Chapter 5: Final Incident Report (`ch5-report`, 300 pts)
- **Files:** `auth.log`, `file_transfer.log`
- **Steps:**
  1. From `auth.log` (and Chapter 1), the compromised account is `backup_admin` via SSH `bruteforce` from `203.0.113.45`.
  2. Open `file_transfer.log` in the **Log Viewer** and filter by IP `203.0.113.45` (or text `DOWNLOAD`).
  3. Observe `TRANSFER user=backup_admin from 203.0.113.45 action=DOWNLOAD file=payroll.csv ... status=SUCCESS`.
  4. Assemble `FLAG{account_method_file}` with method written as `bruteforce`.
- **Flag:** `FLAG{backup_admin_bruteforce_payroll.csv}`

*(Maximum story total without hints: `100 + 150 + 200 + 250 + 300 = 1000` points.)*

---

## Practice Challenges

### Practice 1: Base64 Warm-Up (`practice-1`, 50 pts)
- **File:** `encoded.txt`
- **Steps:** Open `encoded.txt` in the **Decoder**, select **Base64 Decode**, and click **Apply Step**.
- **Flag:** `FLAG{warm_up}`

### Practice 2: Raw Memory Dump (`practice-2`, 50 pts)
- **File:** `dump.bin`
- **Steps:** Open `dump.bin` in the **Hex Viewer** and read the ASCII column starting at offset `00000060`.
- **Flag:** `FLAG{look_at_the_bytes}`
