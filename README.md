# C++17 Desktop Chess Game (SFML 3)

A local two-player desktop chess application built from scratch in **C++17** using **SFML 3.0.2**, **nlohmann/json**, and **CMake**. The project cleanly separates a window-independent object-oriented chess engine (`chess_engine`) and persistent JSON storage layer (`chess_storage`) from the neutral grayscale graphical user interface (`ChessGame`).

---

## Table of Contents

- [Project Overview](#project-overview)
- [Main Features](#main-features)
- [Gameplay Screenshots](#gameplay-screenshots)
- [Technology Stack](#technology-stack)
- [System Requirements](#system-requirements)
- [Project Architecture](#project-architecture)
- [OOP Concepts Used](#oop-concepts-used)
- [Folder Structure](#folder-structure)
- [Chess Rules Supported](#chess-rules-supported)
- [Difficulty Modes](#difficulty-modes)
- [Game Controls](#game-controls)
- [Installation Instructions](#installation-instructions)
- [Dependencies Setup (SFML & nlohmann/json)](#dependencies-setup-sfml--nlohmannjson)
- [CMake Build Instructions](#cmake-build-instructions)
- [Execution Instructions](#execution-instructions)
- [Testing Instructions](#testing-instructions)
- [Known Limitations](#known-limitations)
- [License and Resource Credits](#license-and-resource-credits)

---

## Project Overview

This project implements a complete local **Player 1 (White) vs. Player 2 (Black)** desktop chess game with persistent local match saving, match loading, and automatic completed-game history tracking:

- Strict separation between core chess rules (`chess_engine`), JSON persistence (`chess_storage`), and SFML graphics/input (`ChessGame`).
- Full legal move validation using board deep-copy simulation to guard against self-check and pins.
- Local per-user JSON storage (no database server, cloud service, or network connection) using atomic safe file writes and schema validation.
- Automated unit, perft move-generation, storage persistence, and offscreen GUI test suites via CTest.

---

## Main Features

- **Local Two-Player Gameplay:** Player 1 controls White and moves first; Player 2 controls Black.
- **Difficulty-Based Visual Aids:** Easy, Medium, and Expert modes (legal destination and capture highlights enabled in Easy and Medium only; hidden in Expert).
- **Mouse Selection & Drag-and-Drop:** Click-to-select/move, switch selection between friendly pieces, drag-and-drop movement, right-click cancel, and `Escape` cancellation.
- **Full Special Chess Rules:** Kingside/queenside castling, en passant captures, and interactive pawn promotion (`Queen`, `Rook`, `Bishop`, `Knight`).
- **Complete Match & Draw Detection:** Check, checkmate, stalemate, threefold/fivefold repetition, fifty-move/seventy-five-move rules, eligible draw claims, and material-based dead positions.
- **Save & Load Unfinished Matches:**
  - Dedicated **Save Game** button in the gameplay sidebar.
  - Supports multiple saved games stored locally as versioned JSON files (`saves/`), saving full board pieces, turn, difficulty, scores, captured lists, castling rights, en passant state, halfmove clock, full move number, repetition counts, move history, and status.
  - Blocks saving partially completed moves or unresolved pawn promotions.
  - **Load Game** screen lists saved matches with save timestamp, difficulty, current turn, scores, and completed move count, allowing players to resume or delete saves cleanly while skipping corrupted/incompatible files safely.
  - Leaving an unfinished match with unsaved progress (via **Main Menu** or window close) prompts with **Save and Exit**, **Exit Without Saving**, or **Cancel**.
- **Completed Game History:**
  - Automatically records matches ending in checkmate, stalemate, or valid draw (`history/`), removing any prior unfinished save for that game ID and preventing duplicate history entries.
  - Abandoned or unfinished matches are never recorded as completed history.
  - **Game History** & **Match Details** screens show Game ID, completion timestamp, difficulty, scores, winner/draw result, ending reason, total moves, and paginated move history, plus single-record deletion and confirmed **Clear All**.
- **Live Match HUD & Resizable Window:** Synchronized turn indicator, active player border, material scores (`P=1`, `N=3`, `B=3`, `R=5`, `Q=9`), captured-piece trays, conditional `Claim Draw` button, and aspect-ratio-preserving board scaling (`760x580` minimum, `1024x720` default).

---

## Gameplay Screenshots

> All screenshots below were captured directly from the compiled Windows Release executable (`Chess.exe`).

### Main Menu & Difficulty Selection

| Main Menu | Difficulty Selection |
| :---: | :---: |
| ![Main Menu](docs/screenshots/main-menu.png) | ![Difficulty Selection](docs/screenshots/difficulty-selection.png) |

### Active Gameplay & Checkmate Dialog

| Active Gameplay (Legal Move Hints, HUD & Save Button) | Checkmate Game Over Modal |
| :---: | :---: |
| ![Gameplay with legal move hints and Save Game button](docs/screenshots/gameplay-highlights.png) | ![Game Over Checkmate Dialog](docs/screenshots/game-over-checkmate.png) |

### Load Game, Game History & Match Details

| Saved Games Screen | Game History Screen | Match Details & Move History |
| :---: | :---: | :---: |
| ![Saved Games Screen](docs/screenshots/saved-games.png) | ![Game History Screen](docs/screenshots/game-history.png) | ![Game History Details Screen](docs/screenshots/game-history-details.png) |

---

## Technology Stack

- **Language:** C++17 (`cxx_std_17`, extensions disabled)
- **Graphics & Windowing:** [SFML 3.0.2](https://www.sfml-dev.org/) (`SFML::Graphics`, `SFML::Window`, `SFML::System`, and `SFML::Main` on Windows)
- **JSON Serialization:** [nlohmann/json v3.11.3](https://github.com/nlohmann/json)
- **Build System:** CMake (`>= 3.22`) + Ninja Multi-Config
- **Compiler Tested:** WinLibs MinGW-w64 `g++` 16.2.0 (`x86_64` Windows GUI subsystem, statically linked)
- **Testing Framework:** Native C++ assertions registered with **CTest** (`chess_tests`, `storage_tests`, `gui_board_tests`)

---

## System Requirements

- **Operating System:** Windows 10/11 (x64 verified) or a desktop OS supported by SFML 3.x (Linux / macOS compatible C++17 + CMake setup).
- **To Run Packaged Release (`Chess.exe` on Windows):**
  - Windows 64-bit with OpenGL support (no external compiler, SFML DLLs, or runtime installers required).
- **To Build from Source:**
  - C++17 compiler (MinGW-w64 GCC, Clang, or MSVC)
  - CMake `3.22` or newer
  - Git & internet access on first CMake configure to fetch SFML `3.0.2` and `nlohmann/json v3.11.3`

---

## Project Architecture

The codebase is organized into three strictly layered targets so chess rules and local storage remain independent of rendering:

```text
+-------------------------------------------------------------------+
|                   ChessGame (SFML 3.x Application)                |
|  main.cpp -> Application -> AppSession                            |
|    - Screens: MainMenu, SavedGamesScreen, GameHistoryScreen,      |
|               GameHistoryDetailsScreen                            |
|    - Gameplay UI: GameplayHud, ModalDialog, Button, Renderer      |
|    - Input & Assets: InputHandler, BoardController, ResourceManager|
+--------------------+--------------------------+-------------------+
                     |                          |
                     v                          v
+------------------------------+   +--------------------------------+
| chess_storage (Pure C++17)   |   | chess_engine (Pure C++17)      |
|  - SaveGameManager           |   |  - Game, GameRules, Player     |
|  - GameHistoryManager        |-->|  - MoveValidator, Board        |
|  - GameSerializer (JSON)     |   |  - Position, Move, ChessTypes  |
|  - FileStorage (Safe I/O)    |   |  - Piece -> 6 Piece Subclasses |
|  - SavedGameData / HistoryRec|   +--------------------------------+
+------------------------------+
```

- **`chess_engine` (static library):** Zero SFML or JSON dependencies. Manages board pieces, legal move simulation, special rules, repetition keys, move clocks, player scores, completed move history (`MoveRecord`), and restorable `GameSnapshot` objects.
- **`chess_storage` (static library):** Zero SFML dependencies. Implements atomic temporary-file/backup replacement (`FileStorage::writeFileSafe`), versioned JSON schema validation (`GameSerializer`), unfinished save management (`SaveGameManager`), and duplicate-safe completed-match history (`GameHistoryManager`).
  - **Windows storage location:** `%APPDATA%\ChessGame\{saves,history}\`
  - **Linux/macOS fallback:** `$XDG_DATA_HOME/ChessGame/` or `~/.local/share/ChessGame/`
- **`ChessGame` (executable):** Owns `sf::RenderWindow`, polls SFML 3 events, drives the 9-state `AppState` machine (`MainMenu`, `DifficultySelection`, `SavedGames`, `GameHistory`, `GameHistoryDetails`, `Playing`, `Promotion`, `Confirmation`, `GameOver`), and keeps the UI synchronized with `Game`.

---

## OOP Concepts Used

- **Abstraction:** `Piece` (`src/pieces/Piece.hpp`) defines pure virtual movement, attack, point-value, and `clone()` interfaces.
- **Inheritance & Polymorphism:** `Pawn`, `Knight`, `Bishop`, `Rook`, `Queen`, and `King` override piece-specific destinations and attack squares polymorphically.
- **Encapsulation:** Private board grids, castling flags, player captures/scores, button/dialog states, and file persistence internals sit behind validated public methods (`Board`, `Game`, `SaveGameManager`, `GameHistoryManager`).
- **Composition:** `Game` composes `Board`, two `Player`s, `MoveValidator`, and `GameRules`; `SaveGameManager` and `GameHistoryManager` compose `FileStorage`; `AppSession` composes the screens, HUD, dialog, renderer, controller, and storage managers.
- **RAII & Safe Memory Management:** `Board` owns pieces with `std::unique_ptr<Piece>` and performs deep copies via `Piece::clone()`; `ResourceManager` manages loaded SFML resources; `FileStorage` opens streams in scoped blocks and writes via `.tmp`/`.bak` replacement so failed writes preserve previous valid files.

---

## Folder Structure

```text
Chess/
├── assets/
│   ├── fonts/
│   │   ├── DejaVuSans-Bold.ttf
│   │   └── LICENSE_DEJAVU
│   └── pieces/                       # 12 original transparent PNG piece sprites
├── docs/
│   └── screenshots/                  # Captured live UI & gameplay screenshots
├── src/
│   ├── engine/                       # Board, ChessTypes, Move, MoveValidator, Position
│   ├── pieces/                       # Abstract Piece & 6 derived piece classes
│   ├── game/                         # Game (snapshots + history), GameRules, Player
│   ├── storage/                      # FileStorage, GameSerializer, SaveGameManager,
│   │                                 # GameHistoryManager, SavedGameData, GameHistoryRecord
│   ├── gui/                          # Application, AppSession, MainMenu, GameplayHud,
│   │                                 # ModalDialog, Renderer, Button, UiHelpers,
│   │                                 # SavedGamesScreen, GameHistoryScreen,
│   │                                 # GameHistoryDetailsScreen
│   ├── input/                        # BoardController, InputHandler
│   ├── resources/                    # ResourceManager
│   └── main.cpp                      # Desktop application entry point
├── tests/
│   ├── test_engine.cpp               # Engine rules, special moves & perft (depths 1..4)
│   ├── test_storage.cpp              # JSON save/load, corrupted/failed I/O & history tests
│   └── test_gui_board.cpp            # Offscreen RenderTexture, input, HUD, save/load/history UI
├── .gitignore
└── CMakeLists.txt
```

---

## Chess Rules Supported

- **Standard Setup:** White Queen on `D1`, Black Queen on `D8`, White moves first.
- **Piece Movement & Validation:** All six piece rules, friendly-collision prevention, pin and self-check rejection, double-check escapes, and adjacent-king prevention.
- **Castling:** Kingside and queenside castling with permanent right revocation and non-attacked transit/destination checks.
- **En Passant:** Immediate response capture on two-square pawn advance, including pin validation.
- **Pawn Promotion:** Modal choice of `Queen`, `Rook`, `Bishop`, or `Knight` (turn switches and match saves unlock only after promotion finishes).
- **Endgame & Draws:** Checkmate, stalemate, threefold/fivefold repetition (FIDE position key), fifty-move/seventy-five-move rule (checkmate takes precedence), and material-based dead positions (`K vs K`, `K+N vs K`, `K+B(s)` same-color bishops).
- **Material Scoring:** `Pawn = 1`, `Knight = 3`, `Bishop = 3`, `Rook = 5`, `Queen = 9`, `King = Priceless`.

---

## Difficulty Modes

All three difficulty modes enforce **identical chess rules** without AI opponents:

| Difficulty | Selected Square Outline | Legal Move Indicators | Legal Capture Rings |
| :--- | :---: | :---: | :---: |
| **Easy** | Yes | Yes | Yes |
| **Medium** | Yes | Yes | Yes |
| **Expert** | Yes | No | No |

---

## Game Controls

| Action | Input |
| :--- | :--- |
| **Select / switch piece** | Left-click a friendly piece |
| **Move / capture** | Left-click a legal square or drag-and-drop onto it |
| **Cancel selection / modal** | Right-click on the board or press `Escape` |
| **Main Menu options** | `Play Game`, `Load Game`, `Game History`, `Exit` |
| **Gameplay sidebar** | `Save Game`, `Restart Game`, `Main Menu`, conditional `Claim Draw` |
| **Leave unfinished match** | `Save and Exit`, `Exit Without Saving`, or `Cancel` |

---

## Installation Instructions

```bash
git clone <your-repository-url>
cd Chess
```

*(If running a pre-built Windows Release archive instead, extract the ZIP and keep `assets/` alongside `Chess.exe`. User saves and match history are stored automatically in `%APPDATA%\ChessGame`.)*

---

## Dependencies Setup (SFML & nlohmann/json)

CMake `FetchContent` downloads and pins both dependencies automatically on first configure:

- **SFML `3.0.2`:** `https://github.com/SFML/SFML.git` (`GIT_TAG 3.0.2`, static build, Audio/Network disabled).
- **nlohmann/json `v3.11.3`:** `https://github.com/nlohmann/json.git` (`GIT_TAG v3.11.3`, header-only target linked into `chess_storage`).

> **Windows MinGW Tip:** Keep your MinGW toolchain in a space-free path such as `C:\WinLibs\bin` to avoid linker path-quoting failures with static archives.

---

## CMake Build Instructions

```powershell
# Configure both Debug and Release configurations
cmake -B build -G "Ninja Multi-Config"

# Build Release
cmake --build build --config Release

# Build Debug
cmake --build build --config Debug

# Optional: Stage clean Windows distribution folder
cmake --install build --config Release --component ChessApp --prefix dist/Chess
```

---

## Execution Instructions

```powershell
# Run Release executable
.\build\Release\Chess.exe

# Run Debug executable
.\build\Debug\Chess.exe
```

---

## Testing Instructions

Run all three **CTest** suites:

```powershell
# Release test run
ctest --test-dir build -C Release --output-on-failure

# Debug test run
ctest --test-dir build -C Debug --output-on-failure
```

Test targets covered:
1. **`ChessEngineTests`** (`tests/test_engine.cpp`): Board model, movement, pins/checks, castling, en passant, promotion, draws, scoring, and **perft** (starting position depths 1–4: `20`, `400`, `8,902`, `197,281`, plus Kiwipete, pin endgame, and promotion/castling positions).
2. **`StorageTests`** (`tests/test_storage.cpp`): Full save/load round-trips across simulated restarts, multiple saves, deletion, corrupted/incompatible/missing JSON recovery, safe atomic write failure preservation, post-load castling/en passant/draw continuity, completed-game history recording, duplicate prevention, and record deletion/clearing.
3. **`GuiBoardTests`** (`tests/test_gui_board.cpp`): Offscreen `sf::RenderTexture` verification, coordinate mapping & multi-size responsiveness, click/drag input, Easy/Medium/Expert hint filtering, HUD layout, and end-to-end GUI flows for saving, resuming, unfinished exit confirmations, game history browsing, and record deletion.

---

## Known Limitations

- **Local Multiplayer Only:** No AI opponent or online multiplayer by design.
- **Dead-Position Scope:** `GameRules::isDeadPosition()` detects material-based dead positions (`K vs K`, `K+N vs K`, single-color `K+B(s)`). Rare blocked-pawn or non-material forced-draw positions are not automatically flagged.
- **Platform Verification:** Full build, Windows GUI packaging, and live interactive capture tests were executed on **Windows x64** (`WinLibs` MinGW-w64); testing on a separate clean Windows machine without dev tools and native Linux/macOS window execution were not performed in this environment.

---

## License and Resource Credits

### Project License

No open-source license has been selected for this repository yet (`LICENSE` file omitted; standard copyright applies).

### Third-Party Libraries & Assets

| Resource | Usage | License |
| :--- | :--- | :--- |
| **SFML 3.0.2** | Windowing, 2D graphics, input events | [zlib/png License](https://github.com/SFML/SFML/blob/3.0.2/license.md) (`Copyright (C) 2007-2025 Laurent Gomila`) |
| **FreeType** | Font rasterization (via SFML) | [FreeType License (FTL)](https://freetype.org/license.html) |
| **nlohmann/json v3.11.3** | Structured JSON persistence | [MIT License](https://github.com/nlohmann/json/blob/v3.11.3/LICENSE.MIT) (`Copyright (c) 2013-2022 Niels Lohmann`) |
| **DejaVuSans-Bold** (`assets/fonts/DejaVuSans-Bold.ttf`) | UI typography | Bitstream Vera / Arev / Public Domain DejaVu License ([`assets/fonts/LICENSE_DEJAVU`](assets/fonts/LICENSE_DEJAVU)) |
| **Chess Piece Sprites** (`assets/pieces/*.png`) | 12 board & HUD piece icons | Original transparent PNG assets generated for this project |
