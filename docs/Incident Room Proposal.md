Semester Project Proposal

**Incident Room**

A C++ and Qt Capture the Flag Game for Cybersecurity Training

Course: \[Course name and code\]

Instructor: \[Instructor name\]

Department: \[Department name\]

University: \[University name\]

**Submitted by**

\[Name, registration number\]

\[Name, registration number\]

\[Name, registration number\]

Submission date: \[Date\]

# 1. Abstract

Incident Room is a Capture the Flag (CTF) game that we will develop in
C++ using Qt. The player works as a security analyst and investigates a
break-in at a made-up company. The game has five chapters. In each one
the player solves a security problem, finds a hidden string called a
flag and moves to the next chapter. It runs offline and includes the
tools needed to solve the challenges.

# 2. Introduction

CTF competitions are a common way to learn cybersecurity because players
learn by solving problems themselves. However, many CTF platforms need
an internet connection, and beginners often have to install several
tools before they can start. We want to make a single desktop
application that a beginner can open and start using right away. All
challenges are part of one story about the same attack.

# 3. Problem Statement

Students who are new to cybersecurity do not get much practice in
investigating an attack. Most puzzles they find are separate from each
other, so they do not learn how one clue leads to another. Our game
covers one complete incident from the first suspicious login to the
final report, and tells the player right away whether an answer is
correct.

# 4. Objectives

1.  Build a story-driven CTF game with five chapters in different
    security areas.

2.  Provide built-in tools for reading logs, decoding text, viewing
    bytes, extracting hidden data and testing password candidates.

3.  Check flags, unlock chapters, offer hints and keep score.

4.  Save player progress and show a local scoreboard.

5.  Let an instructor add new challenges without rebuilding the program.

6.  Apply object-oriented C++ design and test every challenge.

# 5. Scope

The project is a single-player desktop game that works without the
internet. It will have five story chapters, a few extra practice
challenges, built-in tools, hints, a timer, a scoreboard and an editor
for adding challenges.

Online play, attack-defence matches and binary exploitation are outside
the scope of this semester. The game does not attack any real system or
network, and it does not run code written by the player.

# 6. Story and Challenges

The company’s administrator notices strange activity on a server one
morning. The player must work out who got in, how they got in and what
they took.

| **Chapter**      | **Challenge**                                                                                | **Points** |
|------------------|----------------------------------------------------------------------------------------------|------------|
| 1\. Recon        | Search authentication logs and find the attacker’s IP address                                | 100        |
| 2\. Decode       | Decode a message left by the attacker, using Base64, Caesar and XOR                          | 150        |
| 3\. Hidden data  | Extract text concealed in an image using least significant bit steganography                 | 200        |
| 4\. Passwords    | Recover a weak password from its SHA-256 hash using clues and a small wordlist               | 250        |
| 5\. Final report | Combine earlier evidence to identify the compromised account, the method and the stolen file | 300        |

A flag has a fixed form such as FLAG{203.0.113.45}. A correct flag
unlocks the next chapter. Each chapter has up to three hints, and each
hint lowers the points available. When a chapter is solved, the game
explains the method used and how such an attack can be prevented. All
names, addresses, logs and passwords in the game are invented.

# 7. System Modules

| **Module**       | **Responsibility**                                                                                |
|------------------|---------------------------------------------------------------------------------------------------|
| Story and levels | Show the story, track the current chapter and unlock the next one                                 |
| Challenge loader | Read challenge definitions from JSON files                                                        |
| Flag checker     | Compare the SHA-256 hash of the answer with the stored hash                                       |
| Toolbox          | Log viewer with search and filters, decoder, hex viewer, image data extractor and wordlist tester |
| Scoring          | Points, hint costs, timer and scoreboard                                                          |
| Player progress  | Profiles, saved progress and solve history in SQLite                                              |
| Challenge editor | Create, preview and check new challenges                                                          |

# 8. System Design

## 8.1 Architecture

We will keep the game logic separate from the Qt screens so that we can
test it on its own.

> Challenge files (JSON, logs, images, wordlists)

↓

> Challenge loader

↓

> Game engine: levels, flags, hints and score

↓

> Qt interface and toolbox

↓

> SQLite: players and progress

## 8.2 Main classes

| **Class**       | **Purpose**                                                                          |
|-----------------|--------------------------------------------------------------------------------------|
| Challenge       | Title, story, files, hints, points and flag hash                                     |
| ChallengeLoader | Reads and validates challenge files                                                  |
| GameManager     | Controls chapters, flag checks and unlocking                                         |
| ScoreManager    | Applies points and hint costs                                                        |
| Tool            | Abstract base, with LogViewer, Decoder, HexViewer, StegoExtractor and WordlistTester |
| DatabaseManager | Saves and loads progress                                                             |
| ChallengeEditor | Creates challenge files                                                              |

## 8.3 Database tables

| **Table** | **Main fields**                                                   |
|-----------|-------------------------------------------------------------------|
| players   | id, name, created time                                            |
| progress  | player id, challenge id, status, hints used, attempts, start time |
| solves    | player id, challenge id, points, solved time                      |

## 8.4 User interface

- Start screen: choose or create a player

- Case map: chapters, locked and unlocked

- Challenge screen: story, files, hints and flag box

- Toolbox panel

- Scoreboard

- Challenge editor

# 9. Methodology

We will first complete Chapter 1, including flag checking and scoring.
The other chapters will be added one at a time after it works.

1.  Write the story, challenges and expected solutions.

2.  Design the classes, file format, database and screens.

3.  Build the game engine and Chapter 1.

4.  Add the toolbox and remaining chapters.

5.  Add scoring, the scoreboard and the editor.

6.  Test with users, fix problems and document the work.

# 10. Tools and Requirements

| **Item**           | **Choice**                           |
|--------------------|--------------------------------------|
| Language           | C++17                                |
| Interface          | Qt 6 Widgets                         |
| Images and hashing | QImage, QCryptographicHash           |
| Data               | JSON files and SQLite through Qt SQL |
| Build system       | CMake                                |
| Testing            | Qt Test                              |
| Development        | Qt Creator, Git and GitHub           |
| Platform           | Windows or Linux, 4 GB RAM or more   |

## 10.1 Functional requirements

- Create a player and resume saved progress

- Open challenge files with the built-in tools

- Accept or reject flags and unlock chapters

- Record hints, time and points

- Create a new challenge in the editor

## 10.2 Non-functional requirements

- Work without an internet connection

- Be usable by a beginner without separate tools

- Show a clear error for a damaged challenge file instead of crashing

- Keep the interface responsive during wordlist testing

# 11. Testing and Evaluation

| **Test type**     | **What it checks**                                                 |
|-------------------|--------------------------------------------------------------------|
| Unit tests        | Flag checking, decoding, data extraction and scoring               |
| Integration tests | Loading a challenge, solving it, saving and resuming               |
| Challenge tests   | Every chapter can be solved with only the supplied files and tools |
| Error tests       | Wrong flags, missing files and damaged JSON                        |
| User trial        | At least five students play and report on difficulty and clarity   |

# 12. Risks

| **Risk**                           | **How we will handle it**                                                           |
|------------------------------------|-------------------------------------------------------------------------------------|
| Challenges are too hard or unclear | Early user trials and layered hints                                                 |
| Writing content takes too long     | Finish the story and solutions before we start coding                               |
| Players find answers in the files  | Store only flag hashes. Some cheating is still possible because the game is offline |
| Too much scope                     | Finish the five chapters before the editor and extra challenges                     |

# 13. Expected Outcomes

- A working offline CTF game with five connected chapters

- A built-in investigation toolbox

- Saved progress, scoring and a scoreboard

- A challenge editor and documented challenge format

- Source code, test results, a solution guide, a user guide and a final
  report

By the end of the semester, a new player should be able to finish all
five chapters using only our application. We should also be able to add
a new challenge without compiling the program again.

# 14. Future Work

In future we would like to add play over a local network with a server
for flags and scores. More stories and reverse engineering challenges
can also be added.

# 15. Conclusion

Incident Room will help beginners practise investigating an attack.
While building it we will use object-oriented programming in C++, Qt,
file and image handling, hashing and databases. We think this is a
suitable amount of work for one semester.

# 16. References

1.  picoCTF, Carnegie Mellon University. https://picoctf.org/

2.  CTFtime, About CTF. https://ctftime.org/ctf-wtf/

3.  K. Kent and M. Souppaya, Guide to Computer Security Log Management,
    NIST Special Publication 800-92, 2006.

4.  The Qt Company, Qt Documentation. https://doc.qt.io/
