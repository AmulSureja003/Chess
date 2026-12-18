# C++17 Desktop Chess Game (SFML 3)

A local two-player desktop chess application built from scratch in **C++17** using **SFML 3.0.2** and **CMake**. The codebase separates a pure, window-independent object-oriented chess engine (`chess_engine`) from a neutral grayscale graphical user interface (`ChessGame`), making all core chess rules independently testable without opening a window.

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
- [SFML Dependency Setup](#sfml-dependency-setup)
- [CMake Build Instructions](#cmake-build-instructions)
- [Execution Instructions](#execution-instructions)
- [Testing Instructions](#testing-instructions)
- [Known Limitations](#known-limitations)
- [License and Resource Credits](#license-and-resource-credits)

---

## Project Overview

This project implements a complete local **Player 1 (White) vs. Player 2 (Black)** chess game on a single desktop screen with a clean, neutral grayscale UI and resizable window layout. It was designed as a beginner-friendly, modular C++ software architecture showcasing:

- Strict separation between core chess logic and SFML graphics/input handling.
- Full legal move validation using board deep-copy simulation to guard against self-check and pins.
- Official chess special moves, draw rules, material scoring, modal confirmation dialogs, and automated unit + perft + offscreen GUI tests.

---

## Main Features

- **Local Two-Player Gameplay:** Player 1 always controls White and moves first; Player 2 controls Black.
- **Difficulty-Based Visual Aids:** Easy, Medium, and Expert modes (legal destination and capture indicators enabled in Easy and Medium only; disabled in Expert).
- **Mouse Selection & Drag-and-Drop:** Click-to-select/move, switch selection between friendly pieces, drag-and-drop piece movement, right-click cancel, and `Escape` key cancellation.
- **Full Special Chess Rules:** Kingside/queenside castling, en passant captures, and interactive pawn promotion (`Queen`, `Rook`, `Bishop`, `Knight`).
- **Complete Match & Draw Detection:** Check, checkmate, stalemate, threefold/fivefold repetition, fifty-move/seventy-five-move rules, eligible draw claims, and material-based dead positions.
- **Live Match HUD:** Synchronized turn indicator, active player panel highlight, captured material scores (`P=1`, `N=3`, `B=3`, `R=5`, `Q=9`), compact captured-piece icons, game status, and conditional `Claim Draw` button.
- **Modal Dialog System:** Difficulty selection, pawn promotion selector, confirmation prompts (`Restart`, `Main Menu`, `Exit`, `Claim Draw`), and `Game Over` summary.
- **Resizable Window:** Aspect-ratio-preserving `8x8` board scaling with minimum window bounds (`760x580`, default `1024x720`) and zero-size minimize protection.

---

## Gameplay Screenshots

> All screenshots below were captured directly from the compiled Windows Release executable (`Chess.exe`).

### Main Menu & Difficulty Selection

| Main Menu | Difficulty Selection |
| :---: | :---: |
| ![Main Menu](docs/screenshots/main-menu.png) | ![Difficulty Selection](docs/screenshots/difficulty-selection.png) |

### Active Gameplay & Checkmate Dialog

| Active Gameplay (Legal Move & Capture Hints, HUD Scores) | Checkmate Game Over Modal |
| :---: | :---: |
| ![Gameplay with legal move and capture highlights](docs/screenshots/gameplay-highlights.png) | ![Game Over Checkmate Dialog](docs/screenshots/game-over-checkmate.png) |

---

## Technology Stack

- **Language:** C++17 (`cxx_std_17`, extensions disabled)
- **Graphics & Windowing:** [SFML 3.0.2](https://www.sfml-dev.org/) (`SFML::Graphics`, `SFML::Window`, `SFML::System`, and `SFML::Main` on Windows)
- **Build System:** CMake (`>= 3.22`) + Ninja Multi-Config (compatible with standard CMake generators)
- **Compiler Tested:** WinLibs MinGW-w64 `g++` 16.2.0 (`x86_64` Windows GUI subsystem, statically linked)
- **Testing Framework:** Lightweight native C++ assertions integrated with **CTest** (`chess_tests` + `gui_board_tests`)

---

## System Requirements

- **Operating System:** Windows 10/11 (x64 verified) or a desktop OS supported by SFML 3.x (Linux / macOS compatible C++17 + CMake setup).
- **To Run Packaged Release (`Chess.exe` on Windows):**
  - Windows 64-bit with OpenGL support (no external compiler, SFML DLLs, or runtime installers required; `Chess.exe` links SFML and C++ runtimes statically).
- **To Build from Source:**
  - C++17 compiler (e.g., MinGW-w64 GCC, Clang, or MSVC)
  - CMake `3.22` or newer
  - Git (used by CMake `FetchContent` to download SFML `3.0.2` on first configure)
  - Internet access on first CMake configure to fetch SFML `3.0.2` (and system OpenGL/windowing dev packages on Linux)

---

## Project Architecture

The application is split into two distinct CMake targets so the chess engine never depends on SFML:

```text
+-------------------------------------------------------------------+
|                   ChessGame (SFML 3.x Application)                |
|  main.cpp -> Application -> AppSession                            |
|    - GUI: MainMenu, GameplayHud, ModalDialog, Button, Renderer    |
|    - Input: InputHandler, BoardController                         |
|    - Resources: ResourceManager (textures & fonts)                |
+---------------------------------+---------------------------------+
                                  | queries state & commits moves
                                  v
+-------------------------------------------------------------------+
|                 chess_engine (Pure C++17 Library)                 |
|  Game -> MoveValidator, GameRules, Board, Player                  |
|    - Core types: Position, Move, ChessTypes                       |
|    - Pieces: Piece -> Pawn, Knight, Bishop, Rook, Queen, King     |
+-------------------------------------------------------------------+
```

- **`chess_engine` (static library):** Zero SFML includes. Tracks board state (`8x8` grid of `std::unique_ptr<Piece>`), pseudo-legal and fully legal move validation, castling rights, en passant target square, halfmove clock, FIDE repetition keys, player capture lists, and match status.
- **`ChessGame` (executable):** Owns the `sf::RenderWindow`, polls SFML 3 events, manages the six top-level `AppState` screens (`MainMenu`, `DifficultySelection`, `Playing`, `Promotion`, `Confirmation`, `GameOver`), maps pixels cleanly after resizing, and draws the UI from `Game` as the single authoritative source of truth.

---

## OOP Concepts Used

- **Abstraction:** `Piece` (`src/pieces/Piece.hpp`) is an abstract base class declaring pure virtual methods (`getType()`, `getPointValue()`, `getPseudoLegalDestinations()`, `getAttackSquares()`, `clone()`).
- **Inheritance & Polymorphism:** `Pawn`, `Knight`, `Bishop`, `Rook`, `Queen`, and `King` inherit from `Piece` and override movement and attack rules polymorphically (including distinguishing pawn forward movement from diagonal attack squares).
- **Encapsulation:** Internal board storage, castling flags, player scores, button visual states, and dialog guards are kept `private` behind validated public methods (`Board`, `Player`, `Game`, `Button`, `ModalDialog`).
- **Composition:** `Game` composes `Board`, two `Player` instances, `MoveValidator`, and `GameRules`; `AppSession` composes `Game`, `MainMenu`, `GameplayHud`, `ModalDialog`, `Renderer`, and `BoardController`.
- **RAII & Safe Memory Management:** `Board` owns pieces with `std::unique_ptr<Piece>` and implements copy/move operations via polymorphic deep copying (`Piece::clone()`), enabling safe move simulation without corrupting the live board or leaking memory. `ResourceManager` loads textures and fonts once and reuses them safely across frames.

---

## Folder Structure

```text
Chess/
├── assets/
│   ├── fonts/
│   │   ├── DejaVuSans-Bold.ttf       # UI font
│   │   └── LICENSE_DEJAVU            # Font license notice
│   └── pieces/                       # 12 original transparent PNG piece sprites
│       ├── b_bishop.png ... b_rook.png
│       └── w_bishop.png ... w_rook.png
├── docs/
│   └── screenshots/                  # Captured application screenshots for README
│       ├── main-menu.png
│       ├── difficulty-selection.png
│       ├── gameplay-highlights.png
│       └── game-over-checkmate.png
├── src/
│   ├── engine/                       # Core chess data model & legal move validator
│   │   ├── Board.{hpp,cpp}
│   │   ├── ChessTypes.{hpp,cpp}
│   │   ├── Move.{hpp,cpp}
│   │   ├── MoveValidator.{hpp,cpp}
│   │   └── Position.{hpp,cpp}
│   ├── pieces/                       # Abstract Piece hierarchy & 6 piece classes
│   │   ├── Piece.{hpp,cpp}
│   │   ├── Pawn.{hpp,cpp}
│   │   ├── Knight.{hpp,cpp}
│   │   ├── Bishop.{hpp,cpp}
│   │   ├── Rook.{hpp,cpp}
│   │   ├── Queen.{hpp,cpp}
│   │   └── King.{hpp,cpp}
│   ├── game/                         # Match lifecycle, rules, and player state
│   │   ├── Game.{hpp,cpp}
│   │   ├── GameRules.{hpp,cpp}
│   │   └── Player.{hpp,cpp}
│   ├── gui/                          # SFML window loop, screens, HUD, dialogs, renderer
│   │   ├── Application.{hpp,cpp}
│   │   ├── AppSession.{hpp,cpp}
│   │   ├── Button.{hpp,cpp}
│   │   ├── GameplayHud.{hpp,cpp}
│   │   ├── MainMenu.{hpp,cpp}
│   │   ├── ModalDialog.{hpp,cpp}
│   │   └── Renderer.{hpp,cpp}
│   ├── input/                        # Event translation & click/drag board controller
│   │   ├── BoardController.{hpp,cpp}
│   │   └── InputHandler.{hpp,cpp}
│   ├── resources/                    # Texture & font caching with error reporting
│   │   └── ResourceManager.{hpp,cpp}
│   └── main.cpp                      # Application entry point
├── tests/
│   ├── test_engine.cpp               # Engine unit tests, special rules, perft (1..4)
│   └── test_gui_board.cpp            # Offscreen RenderTexture, layout, input, dialog tests
├── .gitignore
└── CMakeLists.txt
```

---

## Chess Rules Supported

- **Standard Setup:** White Queen on `D1`, Black Queen on `D8`, White moves first.
- **Piece Movement & Captures:** Orthogonal, diagonal, knight jump, pawn single/double push, opponent captures, self-check/pin filtering, and double-check king escapes.
- **Castling:** Both kingside and queenside castling verified for castling rights, empty intermediate squares, non-check start, non-attacked transit square, and non-attacked destination square. Rights are permanently revoked if the king moves, the rook moves, or that rook is captured on its starting square.
- **En Passant:** Legal immediate response after a two-square pawn advance, including discovered-pin validation.
- **Pawn Promotion:** Prompts for `Queen`, `Rook`, `Bishop`, or `Knight` on final rank arrival (including capturing promotions); turn advances only after promotion completes.
- **Endgame & Draw Rules:**
  - **Checkmate & Stalemate**
  - **Repetition:** Runtime FIDE-key tracking (piece placement, active turn, castling rights, legal en passant availability) supporting claimable **Threefold Repetition** and automatic **Fivefold Repetition**.
  - **Move-Count Draws:** Halfmove clock reset on pawn moves and captures, supporting claimable **Fifty-Move Rule** and automatic **Seventy-Five-Move Rule** (with checkmate taking precedence).
  - **Dead Positions:** Insufficient material detection (`K vs K`, `K+N vs K`, `K+B(s)` with bishops on a single square color).
- **Material Scoring:** `Pawn = 1`, `Knight = 3`, `Bishop = 3`, `Rook = 5`, `Queen = 9`, `King = Priceless` (never determines match winner on its own).

---

## Difficulty Modes

All three difficulty modes enforce **identical chess rules** without AI bots or rule modifications:

| Difficulty | Selected Square Outline | Legal Move Indicators | Legal Capture Rings |
| :--- | :---: | :---: | :---: |
| **Easy** | Yes | Yes | Yes |
| **Medium** | Yes | Yes | Yes |
| **Expert** | Yes | No | No |

---

## Game Controls

| Action | Input |
| :--- | :--- |
| **Select piece** | Left-click a friendly piece |
| **Move / capture** | Left-click a legal destination square, or drag-and-drop onto it |
| **Switch selection** | Left-click a different friendly piece |
| **Cancel selection** | Right-click on the board or press `Escape` |
| **Close / cancel dialog** | Press `Escape` or click `Cancel` / `No` (board dialogs except mandatory Promotion) |
| **Claim eligible draw** | Click `Claim Draw` in the right sidebar when enabled (or decline to continue) |
| **Restart / Menu / Exit** | Use sidebar buttons (`Restart Game`, `Main Menu`) or menu buttons (`Play Game`, `Exit`) |

---

## Installation Instructions

Clone the repository using Git:

```bash
git clone <your-repository-url>
cd Chess
```

*(If running a pre-built Windows release ZIP instead of building from source, extract the archive to any folder and ensure `assets/` stays in the same directory as `Chess.exe`.)*

---

## SFML Dependency Setup

No manual SFML download or system-wide installation is required. `CMakeLists.txt` automatically fetches and pins **SFML `3.0.2`** via CMake `FetchContent`:

- Repository: `https://github.com/SFML/SFML.git` (`GIT_TAG 3.0.2`, shallow clone)
- Modules built: `SFML::Graphics`, `SFML::Window`, `SFML::System`, and `SFML::Main` on Windows
- Audio and Network modules are disabled (`SFML_BUILD_AUDIO OFF`, `SFML_BUILD_NETWORK OFF`)
- Static linkage enabled (`BUILD_SHARED_LIBS OFF`)

> **Windows MinGW Tip:** Avoid spaces in your compiler toolchain installation path (for example, `C:\WinLibs\bin`), as MinGW `ld.exe` can fail when linking static libraries under paths containing spaces.

---

## CMake Build Instructions

Configure both `Debug` and `Release` configurations (Ninja Multi-Config example on Windows):

```powershell
cmake -B build -G "Ninja Multi-Config"
```

Build the `Release` configuration:

```powershell
cmake --build build --config Release
```

Build the `Debug` configuration:

```powershell
cmake --build build --config Debug
```

Optional — stage a clean standalone distribution folder (Windows Release executable + `assets/` + third-party licenses):

```powershell
cmake --install build --config Release --component ChessApp --prefix dist/Chess
```

---

## Execution Instructions

Run the compiled graphical application from the build output directory:

```powershell
# Windows (Release)
.\build\Release\Chess.exe

# Windows (Debug)
.\build\Debug\Chess.exe
```

CMake automatically copies `assets/` next to the built `Chess.exe` after each build, and `Application::resolveAssetsDirectory()` resolves assets relative to the executable path first so the game launches cleanly from any working directory.

---

## Testing Instructions

Run all automated test suites via **CTest**:

```powershell
# Release test run
ctest --test-dir build -C Release --output-on-failure

# Debug test run
ctest --test-dir build -C Debug --output-on-failure
```

You can also run the two test executables directly:

1. **`chess_tests`** (`tests/test_engine.cpp`) — Pure C++17 headless tests covering board initialization, coordinate conversion, piece movement/attacks, pins/checks, castling, en passant, promotions, repetition & move-count draws, dead positions, scoring, and **perft** move-generation counts:
   - Standard position: Depth 1 (`20`), Depth 2 (`400`), Depth 3 (`8,902`), Depth 4 (`197,281`)
   - Kiwipete, en passant/pin endgame, and promotion/castling perft test positions
2. **`gui_board_tests`** (`tests/test_gui_board.cpp`) — Offscreen `sf::RenderTexture` rendering checks, missing-asset error handling, coordinate mapping & resize responsiveness, mouse/keyboard input, difficulty hint filtering, HUD synchronization, and modal state transitions.

---

## Known Limitations

- **Local Multiplayer Only:** Designed exclusively for local two-player matches on one device; AI opponents and online play are intentionally omitted.
- **No Persistent Storage:** Matches, scores, and repetition history live in memory only and reset when restarting or exiting.
- **Dead-Position Scope:** `GameRules::isDeadPosition()` automatically detects material-based dead positions (`K vs K`, `K+N vs K`, and `K+B(s)` where every bishop occupies the same square color). Rare blocked-pawn or non-material forced-draw positions where a mate sequence is geometrically unreachable are not detected as automatic dead positions (matching the standard C++ engine rule documentation in `src/game/GameRules.hpp`).
- **Platform Verification:** Full build, Windows GUI subsystem check, ZIP packaging, and live window verification were run on **Windows 10/11 (x64)** with WinLibs MinGW-w64; standalone testing on a separate clean Windows host without dev tools and native Linux/macOS window execution were not performed in this environment.

---

## License and Resource Credits

### Project License

No open-source license has been selected for this repository yet (`LICENSE` file omitted; standard copyright applies).

### Third-Party Libraries & Assets

| Resource | Usage | License |
| :--- | :--- | :--- |
| **SFML 3.0.2** | Windowing, 2D graphics, input events | [zlib/png License](https://github.com/SFML/SFML/blob/3.0.2/license.md) (`Copyright (C) 2007-2025 Laurent Gomila`) |
| **FreeType** | Font rasterization (fetched by SFML 3.0.2) | [FreeType License (FTL)](https://freetype.org/license.html) |
| **DejaVuSans-Bold** (`assets/fonts/DejaVuSans-Bold.ttf`) | UI typography | Bitstream Vera / Arev / Public Domain DejaVu License (see [`assets/fonts/LICENSE_DEJAVU`](assets/fonts/LICENSE_DEJAVU)) |
| **Chess Piece Sprites** (`assets/pieces/*.png`) | 12 board & HUD piece icons | Original transparent PNG assets generated for this project |
