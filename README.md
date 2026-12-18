# C++17 Graphical Desktop Chess Game

A complete graphical desktop chess game built from scratch using **C++17**, **SFML 3.0.2**, **nlohmann/json v3.11.3**, **CMake**, and **Object-Oriented Programming (OOP)**.

---

## Table of Contents

- [Project Overview](#project-overview)
- [Complete Feature List](#complete-feature-list)
- [Game Screenshots](#game-screenshots)
- [Game Modes](#game-modes)
- [Difficulty Levels](#difficulty-levels)
- [Chess Rules Supported](#chess-rules-supported)
- [Game Controls](#game-controls)
- [Computer Opponent Algorithms](#computer-opponent-algorithms)
- [Save and Load Functionality](#save-and-load-functionality)
- [Game History Functionality](#game-history-functionality)
- [Technology Stack](#technology-stack)
- [OOP Concepts](#oop-concepts)
- [Data Structures and Algorithms](#data-structures-and-algorithms)
- [Project Architecture](#project-architecture)
- [Folder Structure](#folder-structure)
- [System Requirements](#system-requirements)
- [Dependency Installation](#dependency-installation)
- [Build Instructions](#build-instructions)
- [Execution Instructions](#execution-instructions)
- [Testing Instructions](#testing-instructions)
- [Windows Deployment Instructions](#windows-deployment-instructions)
- [Known Limitations](#known-limitations)
- [License and Asset Credits](#license-and-asset-credits)

---

## Project Overview

This application is an offline graphical desktop chess game engineered with a strict architectural boundary between pure C++ game logic (`chess_engine`), computer opponent search (`chess_ai`), local JSON persistence (`chess_storage`), and the neutral grayscale SFML 3.x interface (`ChessGame`).

Players can compete in **Single Player (Player vs. Computer)** against a custom C++ AI opponent or in **Local Multiplayer (Player 1 vs. Player 2)** on the same machine, choose from **Easy**, **Medium**, and **Expert** difficulty levels, save unfinished matches to disk, resume them later across application restarts, and inspect completed match records and move histories.

---

## Complete Feature List

- **Game Modes:**
  - **Single Player:** Human (`White`) vs. Custom C++ Computer Opponent (`Black`).
  - **Local Multiplayer:** Player 1 (`White`) vs. Player 2 (`Black`) on the same computer. *(Online multiplayer is not supported.)*
- **Difficulty Modes (Single Player):** **Easy**, **Medium**, and **Expert** for Computer AI strength and human legal-move visual hints. *(Selecting **Local Multiplayer** opens the **Player Names** entry screen and starts 2-player gameplay with standard legal-move hints enabled.)*
- **Custom C++ Computer Opponent:** Offline search (`Easy` 1-ply + randomized tier sampling, `Medium` Minimax, `Expert` Alpha-Beta Pruning + full positional evaluation) running asynchronously on a background `std::thread`.
- **Standard Graphical Chessboard:** Neutral grayscale `8x8` chessboard rendered in SFML 3 with `A–H` and `1–8` coordinates, custom anti-aliased PNG piece textures, selection outline, legal move/capture indicators, king-in-check highlight, and resizable aspect-preserving layout (`760x580` minimum, `1024x720` default).
- **Complete Chess Rules:** Standard piece movement, strict legal move validation, pin and self-check rejection, kingside/queenside castling, en passant, interactive pawn promotion (`Queen`, `Rook`, `Bishop`, `Knight`), check, checkmate, stalemate, threefold/fivefold repetition, fifty-move/seventy-five-move rules, and material-based dead positions.
- **Interactive Controls:** Left-click piece selection, switching friendly selections, click-to-move/capture, drag-and-drop piece movement (with invalid-drop snapback), right-click cancel, and `Escape` cancellation.
- **HUD & Scoring:** Synchronized side panel showing active turn border, game mode (and difficulty in Single Player), status (`Computer is thinking...` in Single Player), Player 1/Player or Player 2/Computer material scores (`Pawn=1`, `Knight=3`, `Bishop=3`, `Rook=5`, `Queen=9`), captured-piece icon trays, conditional `Claim Draw`, `Save Game`, `Restart Game`, and `Main Menu`.
- **Persistent Local Storage:** Multiple saved unfinished matches (`saves/`), completed match history (`history/`), versioned JSON serialization (`formatVersion` 2 with `formatVersion` 1 backward compatibility), atomic `.tmp`/`.bak` file writes, and graceful handling of missing/corrupted/incompatible files.
- **Dialogs & Confirmation Prompts:** Pawn Promotion chooser, `Game Over` summary, delete/clear confirmations, `Save`/`Load` notifications, and **Save and Exit** / **Exit Without Saving** / **Cancel** prompts when leaving an unfinished game with unsaved progress.

---

## Game Screenshots

> All screenshots below are live captures from the compiled Windows Release application (`Chess.exe`).

### Menu Flow

| Main Menu | Game Mode Selection | Difficulty Selection |
| :---: | :---: | :---: |
| ![Main Menu](docs/screenshots/main-menu.png) | ![Mode Selection](docs/screenshots/mode-selection.png) | ![Difficulty Selection](docs/screenshots/difficulty-selection.png) |

### Active Gameplay & Special Moves

| Single Player Gameplay | Multiplayer Gameplay (Hints & Scores) | Pawn Promotion Dialog |
| :---: | :---: | :---: |
| ![Single Player Gameplay](docs/screenshots/single-player-gameplay.png) | ![Multiplayer Gameplay](docs/screenshots/gameplay-highlights.png) | ![Pawn Promotion](docs/screenshots/pawn-promotion.png) |

### Persistent Saves, Match History & Game Over

| Saved Games Screen | Game History Screen | Match Details & Move History | Checkmate Game Over Modal |
| :---: | :---: | :---: | :---: |
| ![Saved Games](docs/screenshots/saved-games.png) | ![Game History](docs/screenshots/game-history.png) | ![Game History Details](docs/screenshots/game-history-details.png) | ![Game Over Checkmate](docs/screenshots/game-over-checkmate.png) |

---

## Game Modes

### Single Player (`GameMode::SinglePlayer`)
- **Human Player** always uses **White** pieces and makes the first move.
- **Computer Opponent** always uses **Black** pieces.
- Computer strength scales automatically by selected difficulty (`Easy`, `Medium`, `Expert`).
- After the human completes a legal move (including finishing a pawn promotion), `GameController` spawns an asynchronous search via `ComputerPlayer`. The HUD displays **`Computer is thinking...`**, human clicks/drags on the board are blocked via `BoardController::isBoardBlocked()`, and control returns cleanly once the computer move is validated and applied.

### Local Multiplayer (`GameMode::Multiplayer`)
- Selecting **Multiplayer** skips difficulty selection and opens the **Player Names** dialog (`PlayerNameDialog`) for entering **Player 1 Name** (White pieces, moves first) and **Player 2 Name** (Black pieces).
- Validation rules: both names are required, leading/trailing whitespace is trimmed, spaces within names are allowed, names are capped at `24` characters, and case-insensitive identical names are rejected. **Start Game** enables only when both names are valid.
- Actual player names appear across gameplay HUD panels, turn indicators, check notifications, winner/loser announcements, Game Over dialogs, Saved Games, and Game History. Restarting or loading preserves both names without re-prompting.
- Standard legal-move highlighting (selected outline + destination dots + capture rings) is always enabled for both players, and players alternate turns after valid moves.
- **Online multiplayer is not supported.**

---

## Difficulty Levels

Difficulty selection applies to **Single Player** mode (`GameRules::isMoveHighlightingEnabled()` controls human move hints). All modes enforce identical FIDE/standard chess rules.

### Single Player Difficulty Behavior

| Difficulty | Computer Opponent Algorithm | Search Depth | Human Legal Move / Capture Hints |
| :--- | :--- | :---: | :---: |
| **Easy** | 1-ply capture-aware evaluation + immediate checkmate check + randomized candidate tier sampling (`ChessAI::selectEasyMove`) | 1 ply | Enabled (selected outline + destination dots + capture rings) |
| **Medium** | Iterative Minimax with MVV-LVA move ordering & basic positional evaluation (`ChessAI::selectMediumMove`) | 2–3 plies (up to `1500 ms`) | Enabled (selected outline + destination dots + capture rings) |
| **Expert** | Iterative deepening Alpha-Beta Pruning (`alphaBeta`) with PV + MVV-LVA move ordering, king safety, mobility, & pawn structure (`ChessAI::selectExpertMove`) | 4–5 plies adaptive (`2500 ms` cap; 5 plies when `<= 14` pieces remain) | Disabled (selected square outline only) |

---

## Chess Rules Supported

- **Initial Setup (`Board::setupStandardBoard`):** 32 pieces (16 White, 16 Black), White Queen on `D1` (`{7, 3}`), Black Queen on `D8` (`{0, 3}`), White moves first.
- **All Six Piece Movements & Attacks:** Pawn (1-step, 2-step from start rank, diagonal capture, en passant; attack squares kept distinct from forward moves), Rook, Bishop, Knight (jumps pieces), Queen, and King (1-step in 8 directions, never adjacent to enemy king).
- **Legal Move Filtering:** Rejects moves that leave the moving side's king in check, respects pins, handles double check (only king moves can resolve two attackers), and forbids capturing any king.
- **Castling:** Kingside (`O-O`) and queenside (`O-O-O`), verifying unmoved king/rook, castling rights, empty intermediate squares, non-check start, non-attacked transit square, and non-attacked destination square. Rights revoke permanently if king moves, rook moves, or corner rook is captured.
- **En Passant:** Legal only on the immediate turn after a two-square enemy pawn advance (`Board::m_enPassantTarget`), verified for king safety against discovered horizontal rank pins.
- **Pawn Promotion:** Prompts for `Queen`, `Rook`, `Bishop`, or `Knight` upon final-rank arrival (including promotion captures); turn switches only after promotion completes.
- **Check, Checkmate, Stalemate & Draws:**
  - **Check & Checkmate:** `MoveValidator::isKingInCheck()` and `!hasAnyLegalMoves()`.
  - **Stalemate:** King not in check and zero legal moves.
  - **Threefold / Fivefold Repetition:** In-memory `std::unordered_map<std::string, int>` keyed on board placement, turn, castling rights, and **legally executable** en passant availability (`GameRules::buildPositionKey()`). Threefold enables manual `Claim Draw`; fivefold (2014+ FIDE automatic draw rule) ends the match unless checkmate occurs first.
  - **Fifty-Move / Seventy-Five-Move Rule:** `m_halfMoveClock` increments on quiet moves and resets on pawn moves/captures. `100` halfmoves enables `Claim Draw`; `150` halfmoves (2014+ FIDE automatic draw rule) ends in an automatic draw unless checkmate occurs first.
  - **Dead Positions (`GameRules::isDeadPosition`):** Detects `K vs K`, `K+N vs K`, and `K+B(s)` where every bishop stands on the same square color.
  - **Algebraic Notation (`Game` / `MoveRecord`):** Records FIDE Appendix C Standard Algebraic Notation (`e4`, `exf5`, `exd6 e.p.`, `Nc3`, `Ngf3`, `O-O`, `O-O-O`, `e8=Q`, `+`, `#`) and game result tokens (`1-0`, `0-1`, `1/2-1/2`).

---

## Game Controls

| Control / UI Element | Mouse / Keyboard Action |
| :--- | :--- |
| **Player Name Entry (Multiplayer)** | Click a text box (or press `Tab` / `Up` / `Down`), type up to `24` chars, edit with `Backspace`/`Delete`/`Left`/`Right`/`Home`/`End`, press `Enter` or click **Start Game** (or `Escape` / **Back**) |
| **Select friendly piece** | Left-click a piece belonging to the active turn (disabled during Computer's turn, pending Promotion, modal dialogs, or Game Over) |
| **Switch selection** | Left-click a different friendly piece while one is selected |
| **Move / Capture (Click)** | Left-click a legal destination square or legal capture target |
| **Move / Capture (Drag-and-Drop)** | Press left mouse button on a friendly piece, drag past `6 px` (`DRAG_THRESHOLD_PIXELS`), and release over a legal target; releasing off-board or on an illegal target snaps back cleanly without double-moving |
| **Cancel Selection** | Right-click anywhere or press `Escape` |
| **Pawn Promotion** | Click `Queen`, `Rook`, `Bishop`, or `Knight` inside the modal (`Escape` cannot dismiss mandatory promotion) |
| **Save Game** | Click **Save Game** in the gameplay sidebar (`Game::canSaveGame()` enables it while playing and blocks unresolved promotions or finished matches) |
| **Restart Game** | Click **Restart Game** -> Confirm or Cancel |
| **Main Menu (from match)** | Click **Main Menu** -> If unfinished with unsaved moves, choose **Save and Exit**, **Exit Without Saving**, or **Cancel** |
| **Exit Application** | Click **Exit** in Main Menu (`ExitConfirmation`), or click window close (`X`) during an unsaved match for **Save and Exit** / **Exit Without Saving** / **Cancel** |
| **Load Game** | Click **Load Game** in Main Menu -> select a saved row -> **Continue Game**, **Delete Save**, **Prev**/**Next**, or **Main Menu** |
| **Game History** | Click **Game History** in Main Menu -> select a completed match -> **View Details** (move notation pagination + metadata), **Delete Record**, **Clear All**, or **Main Menu** |

---

## Computer Opponent Algorithms

All AI logic runs offline in native C++17 (`src/ai/`):

1. **Move Generation & Ordering (`ChessAI::generateOrderedLegalMoves` & `scoreMoveOrdering`):**
   - Calls `MoveValidator::getAllLegalMoves()` and expands promotion moves into `Queen`, `Knight`, `Rook`, and `Bishop` variants.
   - Scores candidate moves for search ordering (`preferred PV move` -> `promotion` -> `MVV-LVA captures: 10000 + 10*victim - attacker` -> `castling` -> `center squares`) to maximize **Alpha-Beta Pruning** cutoffs.
2. **Board Evaluation (`BoardEvaluator`):**
   - Base piece values: `Pawn = 100`, `Knight = 300`, `Bishop = 300`, `Rook = 500`, `Queen = 900`.
   - Terminal override: Checkmate is scored `-(CHECKMATE_SCORE - plyFromRoot)` for the mated side to move (`100000` base), prioritizing faster mates over any material score.
   - Positional heuristics (`evaluateBasicPositional`): piece-square tables (`PAWN_PST`, `KNIGHT_PST`, `BISHOP_PST`, `ROOK_PST`, `QUEEN_PST`), center/extended-center control, minor-piece development bonuses, and advanced-pawn push rewards.
   - Expert evaluation extras: `evaluateKingSafety()` (middle-game castled pawn shield vs. queenless endgame king centralization), `evaluateMobility()` (legal non-pawn/king destinations + check bonus), and `evaluatePawnStructure()` (doubled/isolated penalties, passed pawn bonuses).
3. **Minimax (`ChessAI::minimax`):**
   - Used by **Medium** difficulty up to depth `2`–`3` within `1500 ms`.
   - Recursively maximizes AI evaluation on Black turns and minimizes AI evaluation on White turns down to `depthRemaining == 0`, terminal checkmate/stalemate, or dead position.
4. **Alpha-Beta Pruning (`ChessAI::alphaBeta`):**
   - Used by **Expert** difficulty in iterative deepening (depths `1..4`, or `5` when `<= 14` pieces remain, capped at `2500 ms`) with negamax `alpha`/`beta` bounds.
   - Prunes branches whenever `alpha >= beta` (beta cutoff) without affecting the optimal minimax score, while PV hint ordering reuses the best move from depth $d - 1$ to search depth $d$ much faster.
5. **Asynchronous Execution & Cancellation (`ComputerPlayer` + `GameController`):**
   - `ComputerPlayer::startSearch()` deep-copies `Board` on the main thread and runs `ChessAI::findBestMove()` on a worker `std::thread`, leaving the live board and SFML event loop untouched.
   - Periodic time checks and `std::atomic<bool> m_cancelRequested` allow rapid exit; monotonic `m_generationToken` ensures any completed result from an old game (after restart, load, or returning to menu) is discarded safely.

---

## Save and Load Functionality

- **Trigger:** Players can click **Save Game** at any point during an active match (`GameState::Playing`), except during an unresolved pawn promotion or after game over.
- **Unfinished Exit Protection:** Clicking **Main Menu** or closing the window (`X`) when `m_hasUnsavedProgress` is true presents **Save and Exit**, **Exit Without Saving**, and **Cancel**.
- **Saved Fields (`formatVersion = 2`):** `formatVersion`, `savedAt` timestamp, `gameId`, `gameMode` (`SinglePlayer` / `Multiplayer`), `humanSide`, `computerSide`, `difficulty` *(written only for `SinglePlayer` saves)*, `currentTurn`, `status`, `state`, `drawReason`, `halfMoveClock`, `fullMoveNumber`, `castlingRights`, `enPassantTarget`, `players` (`white`/`black` custom `name`, `score`, and `captured` arrays), full `pieces` array (`row`, `col`, `type`, `color`, `hasMoved`), `positionCounts` repetition map, and `moveHistory`.
- **Save Format Versioning:** Supports loading both `formatVersion: 2` saves and legacy `formatVersion: 1` saves (defaulting `gameMode` to `Multiplayer` and missing names to `"Player 1"` / `"Player 2"`), as well as older `Multiplayer` save/history files containing obsolete `difficulty` fields (ignored cleanly on load). Incompatible versions, malformed JSON, out-of-bounds squares, or invalid king counts are skipped with non-fatal warnings.
- **Resuming AI Turns:** If a Single Player game is saved while `isComputerTurn()` is true, loading it via `GameController::restoreFromSnapshot()` automatically restarts the background AI search without serializing threads or temporary search memory.
- **Deleting Saves:** Individual saved games can be removed from **Load Game** (`DeleteSaveConfirmation`); completing a saved game also deletes its unfinished save file automatically when moved to Game History.

### Local Storage Locations & Atomic Safe Writes

- **Database / Internet Requirement:** None. All persistence is local file-based JSON.
- **Per-User Root Directory (`FileStorage::resolveDefaultRootDirectory`):**
  - **Windows:** `%APPDATA%\ChessGame\` (creates `saves/` and `history/` automatically).
  - **Linux / macOS fallback:** `$XDG_DATA_HOME/ChessGame/` or `~/.local/share/ChessGame/`.
- **Safe File Writing (`FileStorage::writeFileSafe`):** Writes JSON first to `<target>.tmp`, swaps any existing valid file to `<target>.bak`, renames `.tmp` -> `<target>`, and deletes `.bak` on success (rolling back `.bak` -> `<target>` on failure). Existing valid saves are preserved if a write fails.

---

## Game History Functionality

- **Automatic Recording (`AppSession::recordCompletedGameIfNeeded` + `GameHistoryManager`):** Triggers automatically when a match reaches **Checkmate**, **Stalemate**, or a valid **Draw**. Abandoned or unfinished matches are **never** stored as history.
- **Duplicate Prevention:** `GameHistoryManager` checks both an in-memory `std::unordered_set<std::string>` (`m_recordedIds`) and disk existence (`getHistoryFilePath(gameId)`) before writing.
- **History Browser & Match Details:**
  - **Game History** screen displays `gameId`, player names (or `Player vs Computer`), difficulty *(for Single Player matches only)*, completion timestamp, winner name or draw result, ending reason, scores, and total completed moves.
  - **Match Details** screen (`GameHistoryDetailsScreen`) displays full match metadata (including result notation `1-0`, `0-1`, `1/2-1/2`) and paginated FIDE Standard Algebraic Notation move history (`1. e4   f5`).
  - Supports deleting individual records (`DeleteHistoryConfirmation`) and clearing all history after confirmation (`ClearHistoryConfirmation`).

---

## Technology Stack

| Component | Technology / Version | Purpose |
| :--- | :--- | :--- |
| Language | **C++17** (`cxx_std_17`, extensions OFF) | Core engine, AI, storage, and desktop GUI |
| Graphics / Windowing | **SFML 3.0.2** (`Graphics`, `Window`, `System`, `Main`) | Rendering, window management, events, textures, font loading |
| JSON Serialization | **nlohmann/json v3.11.3** | Structured JSON persistence & schema validation |
| Concurrency | C++17 `<thread>`, `<atomic>`, `<mutex>` | Background AI search & safe cancellation |
| Build System | **CMake** (`>= 3.22`) + **Ninja Multi-Config** | Cross-platform configuration, Debug/Release builds, install packaging |
| Testing | Native C++ assertions + **CTest** | Engine unit/perft, storage, AI/async, and offscreen GUI tests |

---

## OOP Concepts

- **Classes and Objects:** Domain models (`Board`, `Position`, `Move`, `Player`, `Game`, `GameRules`), AI classes (`BoardEvaluator`, `ChessAI`, `ComputerPlayer`, `GameController`), storage classes (`FileStorage`, `GameSerializer`, `SaveGameManager`, `GameHistoryManager`, `SavedGameData`, `GameHistoryRecord`), and GUI/input classes (`Application`, `AppSession`, `MainMenu`, `PlayerNameDialog`, `SavedGamesScreen`, `GameHistoryScreen`, `GameHistoryDetailsScreen`, `GameplayHud`, `ModalDialog`, `Renderer`, `Button`, `BoardController`, `InputHandler`, `ResourceManager`).
- **Abstraction:** `Piece` (`src/pieces/Piece.hpp`) declares pure virtual methods (`getType()`, `getPointValue()`, `getPseudoLegalDestinations()`, `getAttackSquares()`, `clone()`).
- **Inheritance & Polymorphism:** `Pawn`, `Knight`, `Bishop`, `Rook`, `Queen`, and `King` derive publicly from `Piece` and override piece-specific movement/attack patterns (`getAttackSquares()` vs. `getPseudoLegalDestinations()` handles pawn captures vs. pushes and prevents infinite castling recursion).
- **Encapsulation:** Internal board array (`m_grid`), castling flags, player captures/scores, worker thread state (`m_cancelRequested`, `m_resultMutex`), file paths, and UI state transitions are private behind validated public methods.
- **Composition:** `GameController` composes `Game` and `ComputerPlayer`; `Game` composes `Board`, two `Player` instances, `MoveValidator`, and `GameRules`; `SaveGameManager` and `GameHistoryManager` compose `FileStorage`; `AppSession` composes `GameController`, storage managers, and all GUI components.
- **Constructors, Virtual Destructors, RAII & Smart Pointers:**
  - `Piece` has a `virtual ~Piece() = default;` destructor.
  - `Board` owns pieces using `std::array<std::array<std::unique_ptr<Piece>, 8>, 8>` and implements copy constructor/assignment via polymorphic `Piece::clone()` for zero-leak simulation.
  - `ComputerPlayer::~ComputerPlayer()` calls `cancelAndJoin()` via RAII so worker threads never outlive the controller.

---

## Data Structures and Algorithms

| Subsystem | Data Structure / Algorithm | Time Complexity | Space Complexity |
| :--- | :--- | :--- | :--- |
| Board Representation | Fixed `8x8` `std::array` of `std::unique_ptr<Piece>` (`Board::m_grid`) | $O(1)$ square lookup & piece swap | $O(64) = O(1)$ |
| Piece Movement & Validation | Ray/offset generation + board deep-copy simulation (`MoveValidator`) | $O(M \cdot 64)$ per square's legal moves ($M \le 27$) | $O(1)$ per copy |
| Perft Move Generator Verification | Recursive legal move counting over depth $d$ | $O(b^d)$ ($b \approx 35$) | $O(d)$ stack + board copies |
| Repetition Draw Tracking | `std::unordered_map<std::string, int>` keyed on FIDE FEN-like state | $O(1)$ average lookup / increment per ply | $O(T)$ for $T$ unique positions |
| Material Scoring | Incremental accumulation on captures in `Player::m_capturedPieces` (`std::vector<PieceType>`) | $O(1)$ per capture | $O(30) = O(1)$ |
| Medium AI | Iterative Minimax (depths $d \in \{2, 3\}$) + MVV-LVA move ordering | $O(b^d)$ up to `1500 ms` | $O(d \cdot M)$ |
| Expert AI | Iterative Alpha-Beta Pruning ($d \in \{4, 5\}$) + PV/MVV-LVA ordering | $O(b^{d/2})$ best case, $O(b^d)$ worst case (`2500 ms` cap) | $O(d \cdot M)$ |
| Persistence | JSON serialization (`nlohmann::json`) + `.tmp`/`.bak` atomic replacement | $O(P + K + H)$ ($P \le 32$ pieces, $K$ positions, $H$ moves) | $O(P + K + H)$ |

---

## Project Architecture

### Layered CMake Architecture

```mermaid
flowchart TB
    UI["ChessGame Executable (SFML 3.0.2 GUI)\nApplication, AppSession, MainMenu, GameplayHud,\nModalDialog, SavedGamesScreen, GameHistoryScreen,\nGameHistoryDetailsScreen, Renderer, InputHandler,\nBoardController, ResourceManager"]
    AI["chess_ai Static Library (Pure C++17 + std::thread)\nGameController, ComputerPlayer,\nChessAI, BoardEvaluator"]
    Store["chess_storage Static Library (Pure C++17 + JSON)\nSaveGameManager, GameHistoryManager,\nGameSerializer, FileStorage,\nSavedGameData, GameHistoryRecord"]
    Engine["chess_engine Static Library (Pure C++17)\nGame, GameRules, Player,\nBoard, MoveValidator, Position, Move, ChessTypes,\nPiece -> Pawn, Knight, Bishop, Rook, Queen, King"]

    UI --> AI
    UI --> Store
    UI --> Engine
    AI --> Engine
    Store --> Engine
```

### UI Navigation & State Flow (`AppSession`)

```mermaid
flowchart TD
    Root["MainMenu\n(Play Game, Load Game, Game History, Exit)"]
    Mode["ModeSelection\n(Single Player, Multiplayer, Back)"]
    Names["PlayerNameEntry\n(Player 1 Name, Player 2 Name, Start Game, Back)"]
    Diff["DifficultySelection\n(Easy, Medium, Expert, Back)"]
    Load["SavedGames\n(Continue Game, Delete Save, Main Menu)"]
    Hist["GameHistory\n(View Details, Delete Record, Clear All, Main Menu)"]
    Details["GameHistoryDetails\n(Move History, Delete Record, Back to History)"]
    Play["Playing\n(Board + HUD + Save / Restart / Main Menu / Claim Draw)"]
    Promo["Promotion\n(Queen, Rook, Bishop, Knight)"]
    Confirm["Confirmation\n(Exit / Restart / Main Menu / Unfinished Save-or-Exit /\nDelete / Clear All / Claim Draw / Notification)"]
    Over["GameOver\n(Restart Game, Main Menu)"]

    Root -->|"Play Game"| Mode
    Mode -->|"Single Player"| Diff
    Mode -->|"Multiplayer"| Names
    Mode -->|"Back / Esc"| Root
    Names -->|"Start Game"| Play
    Names -->|"Back / Esc"| Mode
    Diff -->|"Easy / Medium / Expert"| Play
    Diff -->|"Back / Esc"| Mode
    Root -->|"Load Game"| Load
    Load -->|"Continue Game"| Play
    Root -->|"Game History"| Hist
    Hist -->|"View Details"| Details
    Details -->|"Back to History"| Hist
    Play -->|"Pawn reaches last rank"| Promo
    Promo -->|"Choice selected"| Play
    Promo -->|"Checkmate / Draw"| Over
    Play -->|"Checkmate / Draw"| Over
    Play -->|"Button action / Unfinished leave"| Confirm
    Load -->|"Delete Save"| Confirm
    Hist -->|"Delete / Clear All"| Confirm
    Root -->|"Exit"| Confirm
    Over -->|"Restart Game"| Play
    Over -->|"Main Menu"| Root
```

### Computer Opponent Async Turn Workflow (`SinglePlayer`)

```mermaid
sequenceDiagram
    participant Human as "Human (Main Thread)"
    participant Controller as "GameController"
    participant Game as "Game + Board"
    participant Worker as "ComputerPlayer (std::thread)"

    Human->>Controller: "tryHumanMove(from, to)"
    Controller->>Game: "makeMove(from, to)"
    alt "Match continues & Black turn"
        Controller->>Game: "Deep-copy Board snapshot"
        Controller->>Worker: "startSearch(snapshot, Black, difficulty, token)"
        Note over Human,Controller: "HUD shows 'Computer is thinking...'; board clicks blocked"
        Worker->>Worker: "ChessAI::findBestMove() with cancelFlag"
        Worker-->>Controller: "Deliver Move if cancelFlag == false"
        Note over Controller: "On next frame update()"
        Controller->>Controller: "Verify searchToken == m_generationToken"
        Controller->>Game: "makeMove(aiMove.from, aiMove.to, promoChoice)"
        Controller-->>Human: "HUD updates score & returns control to White"
    end
```

### Save & Load Workflow

```mermaid
flowchart LR
    SaveBtn["Gameplay: Save Game\n(or Save and Exit)"] --> Guard{"Game::canSaveGame()?\n(Not promoting & not finished)"}
    Guard -->|"No"| NotifyErr["ModalDialog Notification\n(Cannot save)"]
    Guard -->|"Yes"| Export["Game::exportSnapshot()"]
    Export --> Serialize["GameSerializer::serializeSavedGame()\n(JSON formatVersion 2)"]
    Serialize --> Atomic["FileStorage::writeFileSafe()\n(.tmp -> .bak -> target.json)"]

    LoadMenu["Main Menu: Load Game"] --> Scan["SaveGameManager::listSavedGames()\n(Validates JSON & rules; warns on corrupt)"]
    Scan --> Resume["SaveGameManager::loadGame()"]
    Resume --> Restore["GameController::restoreFromSnapshot()"]
    Restore -->|"Single Player & Black turn"| RestartAI["Automatically starts ComputerPlayer search"]
    Restore -->|"Human turn"| ActivePlay["Resumes interactive play with full state"]
```

---

## Folder Structure

Generated from the actual workspace source and asset directories:

```text
Chess/
├── assets/
│   ├── fonts/
│   │   ├── DejaVuSans-Bold.ttf           # UI typeface
│   │   └── LICENSE_DEJAVU                # DejaVu / Bitstream Vera / Arev font license
│   └── pieces/                           # 12 original transparent PNG piece sprites
│       ├── b_bishop.png ... b_rook.png
│       └── w_bishop.png ... w_rook.png
├── docs/
│   └── screenshots/                      # 10 live screenshots captured from Chess.exe
│       ├── main-menu.png
│       ├── mode-selection.png
│       ├── difficulty-selection.png
│       ├── single-player-gameplay.png
│       ├── gameplay-highlights.png
│       ├── pawn-promotion.png
│       ├── saved-games.png
│       ├── game-history.png
│       ├── game-history-details.png
│       └── game-over-checkmate.png
├── src/
│   ├── ai/                               # Pure C++17 computer opponent & evaluation
│   │   ├── BoardEvaluator.{hpp,cpp}      # Material + positional + king safety + mobility + pawn eval
│   │   ├── ChessAI.{hpp,cpp}             # Easy sampling, Medium Minimax, Expert Alpha-Beta Pruning
│   │   └── ComputerPlayer.{hpp,cpp}      # Asynchronous std::thread search & cancellation wrapper
│   ├── engine/                           # Pure C++17 board model & move legality
│   │   ├── Board.{hpp,cpp}               # 8x8 unique_ptr piece grid, deep copy, castling, en passant
│   │   ├── ChessTypes.{hpp,cpp}          # PieceType, PieceColor, GameMode, Difficulty, GameStatus, DrawReason
│   │   ├── Move.{hpp,cpp}                # Move & MoveRecord algebraic history structs
│   │   ├── MoveValidator.{hpp,cpp}       # Attack detection, check/pin filtering, legal move generation
│   │   └── Position.{hpp,cpp}            # 0-based (row, col) <-> algebraic ("e2") conversions
│   ├── game/                             # Match rules, players, snapshots & turn orchestration
│   │   ├── Game.{hpp,cpp}                # Match state, clocks, FIDE repetition keys, GameSnapshot export/restore
│   │   ├── GameController.{hpp,cpp}      # Turn controller coordinating Game + async ComputerPlayer
│   │   ├── GameRules.{hpp,cpp}           # Highlight policy, point values, dead positions, position keys
│   │   └── Player.{hpp,cpp}              # Material score & captured-piece list per side
│   ├── gui/                              # SFML 3 desktop screens, HUD, modal dialogs & renderer
│   │   ├── Application.{hpp,cpp}         # Window lifecycle, OpenGL context, asset resolution, 60 FPS loop
│   │   ├── AppSession.{hpp,cpp}          # Application state machine integrating controller, storage & UI
│   │   ├── Button.{hpp,cpp}              # Hover/pressed/disabled neutral grayscale button widget
│   │   ├── GameHistoryDetailsScreen.{hpp,cpp} # Completed match metadata & paginated move notation viewer
│   │   ├── GameHistoryScreen.{hpp,cpp}   # Completed match browser with Delete & Clear All actions
│   │   ├── GameplayHud.{hpp,cpp}         # Status card, Player/Computer score cards, sidebar buttons
│   │   ├── MainMenu.{hpp,cpp}            # Root menu, Mode Selection, Difficulty Selection
│   │   ├── ModalDialog.{hpp,cpp}         # Promotion, confirmations, notifications, 3-way unfinished exit, Game Over
│   │   ├── PlayerNameDialog.{hpp,cpp}    # Validated Multiplayer player name entry form & keyboard editing
│   │   ├── Renderer.{hpp,cpp}            # Responsive board layout, square/piece/highlight/drag rendering
│   │   ├── SavedGamesScreen.{hpp,cpp}    # Saved match browser with Continue & Delete Save
│   │   └── UiHelpers.{hpp,cpp}           # Shared screen framing and display label formatting
│   ├── input/                            # SFML input translation & mouse/drag board controller
│   │   ├── BoardController.{hpp,cpp}     # Selection, click-to-move, drag-and-drop & turn blocking
│   │   └── InputHandler.{hpp,cpp}        # SFML 3 event polling -> typed InputEvent queue
│   ├── pieces/                           # Polymorphic piece hierarchy
│   │   ├── Piece.{hpp,cpp}               # Abstract Piece base class & ray/offset helpers
│   │   ├── Pawn.{hpp,cpp}
│   │   ├── Knight.{hpp,cpp}
│   │   ├── Bishop.{hpp,cpp}
│   │   ├── Rook.{hpp,cpp}
│   │   ├── Queen.{hpp,cpp}
│   │   └── King.{hpp,cpp}
│   ├── resources/
│   │   └── ResourceManager.{hpp,cpp}     # Cached texture & font manager with error diagnostics
│   ├── storage/                          # Local JSON persistence layer (zero SFML dependency)
│   │   ├── FileStorage.{hpp,cpp}         # Cross-platform per-user paths & safe atomic file writes
│   │   ├── GameHistoryManager.{hpp,cpp}  # Duplicate-safe completed-game history persistence
│   │   ├── GameHistoryRecord.hpp         # Completed match data model
│   │   ├── GameSerializer.{hpp,cpp}      # JSON format v2/v1 serialization & validation
│   │   ├── SavedGameData.hpp             # Saved match summary & full payload structs
│   │   └── SaveGameManager.{hpp,cpp}     # Save, list, load, and delete operations
│   └── main.cpp                          # Program entry point forwarding executable path
├── tests/
│   ├── test_engine.cpp                   # Core engine, special moves, SAN & Perft (1..4, optional --perft5)
│   ├── test_storage.cpp                  # Save/load v1/v2, corrupt JSON, failed write & history tests
│   ├── test_ai.cpp                       # BoardEvaluator, Easy/Minimax/Alpha-Beta & async thread tests
│   └── test_gui_board.cpp                # Offscreen RenderTexture, input, HUD & full GUI workflow tests
├── .gitignore
└── CMakeLists.txt
```

---

## System Requirements

- **Operating System:** Windows 10/11 (`x64` verified); portable C++17 / CMake / SFML 3 source supports Linux and macOS builds as well.
- **Running the Packaged Windows Release (`Chess.exe`):** Windows 64-bit with OpenGL support (no external compiler, SFML DLLs, or runtime installers needed).
- **Building from Source:**
  - C++17 compiler (tested with WinLibs MinGW-w64 `g++` 16.2.0; compatible with GCC, Clang, and MSVC)
  - CMake `3.22` or newer
  - Git and internet access on initial CMake configure (to fetch SFML `3.0.2` and `nlohmann/json v3.11.3`)

---

## Dependency Installation

Both third-party C++ dependencies are automatically downloaded and pinned via CMake `FetchContent` during the first configure step:

- **SFML `3.0.2`:** `https://github.com/SFML/SFML.git` (`GIT_TAG 3.0.2`, static build `BUILD_SHARED_LIBS=OFF`, Audio/Network modules disabled).
- **nlohmann/json `v3.11.3`:** `https://github.com/nlohmann/json.git` (`GIT_TAG v3.11.3`, header-only target `nlohmann_json::nlohmann_json`, tests/install disabled).
- **POSIX Threads (`Threads::Threads`):** Resolved automatically by CMake (`find_package(Threads REQUIRED)`).

> **Windows MinGW Tip:** Install your MinGW toolchain in a space-free path such as `C:\WinLibs\bin` to avoid static library linker failures caused by spaces in tool paths.

---

## Build Instructions

Anyone cloning this repository from GitHub can build and run the game from scratch using **CMake** (dependencies `SFML 3.0.2` and `nlohmann/json v3.11.3` are fetched automatically during Step 3, so internet access is required on the first configure).

### Step-by-Step Guide After Cloning (Windows PowerShell)

1. **Clone the repository and enter the project folder:**

   ```powershell
   git clone <your-repository-url>
   cd Chess
   ```

2. **Ensure your C++17 compiler, CMake, and Ninja are available in `PATH`:**

   *(Skip if already configured globally; example below is for WinLibs MinGW installed in `C:\WinLibs\bin` and CMake in `C:\Program Files\CMake\bin`.)*

   ```powershell
   $env:PATH = "C:\WinLibs\bin;C:\Program Files\CMake\bin;" + $env:PATH
   ```

3. **Configure the project with CMake (downloads SFML 3.0.2 & nlohmann/json v3.11.3 automatically):**

   ```powershell
   # Option 1: Ninja Multi-Config (recommended when Ninja is installed)
   cmake -B build -G "Ninja Multi-Config"

   # Option 2: Default generator (e.g. Visual Studio / MSVC or MinGW Makefiles)
   cmake -B build
   ```

4. **Build the executable (`Chess.exe`):**

   ```powershell
   # Build Release executable (recommended for playing)
   cmake --build build --config Release

   # Optional: Build Debug executable
   cmake --build build --config Debug
   ```

*(Linux / macOS single-config build: replace Steps 3–4 with `cmake -B build -DCMAKE_BUILD_TYPE=Release` followed by `cmake --build build`.)*

*(Compiler flags configured in [CMakeLists.txt](CMakeLists.txt): `C++17`, `-Wall -Wextra -Wpedantic` on GCC/Clang or `/W4 /permissive-` on MSVC, plus static MinGW linkage `-static -static-libgcc -static-libstdc++` and Windows GUI subsystem `WIN32_EXECUTABLE TRUE` on `Chess.exe`.)*

---

## Execution Instructions

CMake copies `assets/` alongside the built `Chess` binary after every build, and `Application::resolveAssetsDirectory()` resolves assets relative to the executable directory first:

5. **Run the game from the terminal (inside `Chess/`):**

   ```powershell
   # Windows multi-config build (Ninja Multi-Config / Visual Studio)
   .\build\Release\Chess.exe

   # Or Debug build
   .\build\Debug\Chess.exe

   # Windows single-config generator (e.g. MinGW Makefiles / Ninja)
   .\build\Chess.exe
   ```

   *(On Linux / macOS: run `./build/Chess`.)*

   **Or without a terminal (Windows):** open `build\Release` in File Explorer and double-click `Chess.exe`.

---

## Testing Instructions

All test targets are registered with **CTest**:

```powershell
# Run full suite on Release build
ctest --test-dir build -C Release --output-on-failure

# Run full suite on Debug build
ctest --test-dir build -C Debug --output-on-failure
```

Individual test executables and coverage:
1. **`chess_tests` (`ChessEngineTests`):** Board setup, coordinates, all 6 piece rules, pins, checks, castling, en passant, promotions, draw rules, FIDE SAN disambiguation, scoring, and **Perft** move-generation verification (starting position depths 1–4: `20`, `400`, `8,902`, `197,281`; optional `chess_tests --perft5` for depth 5: `4,865,609`; plus Kiwipete, pin endgame, and promotion/castling FENs).
2. **`storage_tests` (`StorageTests`):** Complete state save/load round-trips across restarts, `formatVersion` 1 and 2 loading, castling/en passant/draw continuation after loading, multiple saves, deletion, corrupted/incompatible/missing files, atomic safe write preservation, duplicate history prevention, and history deletion/clear.
3. **`ai_tests` (`ChessAiTests`):** `BoardEvaluator` centipawn weights and mate priority, `Easy` / `Medium` (Minimax) / `Expert` (Alpha-Beta) move searches, tactical mates, check response, AI pawn promotion, castling/en passant legal move generation, `GameController` turn blocking, worker cancellation on restart, and saving/reloading mid-AI turn.
4. **`gui_board_tests` (`GuiBoardTests`):** Offscreen `sf::RenderTexture` verification, coordinate mapping & multi-size resize stability, mouse/drag/keyboard controls, difficulty hint rules, HUD synchronization, mode/difficulty navigation, Single Player async UI workflow, Pawn Promotion modal, and full Save/Load/History GUI flows.

---

## Windows Deployment Instructions

Generate the standalone Windows Release distribution folder (`Chess.exe`, `assets/`, and third-party license texts without source code or test binaries):

```powershell
# Build Release & stage standalone install directory
cmake --build build --config Release
cmake --install build --config Release --component ChessApp --prefix dist/Chess
```

Optional — strip debug symbols and compress into a distributable ZIP archive:

```powershell
strip dist\Chess\Chess.exe
Compress-Archive -Path dist\Chess\* -DestinationPath dist\Chess-Windows-x64.zip -Force
```

Runtime user data (`saves/` and `history/`) is stored per-user under `%APPDATA%\ChessGame\` and is excluded from the repository by `.gitignore`.

---

## Known Limitations

- **AI Playing Strength & Depth:** The custom offline AI uses iterative Minimax (depth `2`–`3`) and Alpha-Beta Pruning (depth `4`–`5`, adaptive) with heuristic evaluation and a fixed time limit rather than transposition tables, quiescence search, or endgame tablebases.
- **Dead-Position Detection Scope:** `GameRules::isDeadPosition()` detects material-based dead positions (`K vs K`, `K+N vs K`, and same-color `K+B(s)`). Rare non-material blocked-pawn dead positions are not automatically detected.
- **Unimplemented FIDE Over-the-Board / Tournament Rules:** Resignation (Art. 5.1.b), mutual draw offers/agreements (`Art. 5.2.c`, `9.1`, `C.13`), chess clocks / time controls (`Art. 6`), Rapidplay/Blitz/Chess960/Visually Impaired appendices, and physical touch-move/arbiter procedures are intentionally omitted or out of scope for this casual desktop edition. Additionally, `GameplayHud` surfaces the `Claim Draw` button only once the current board position satisfies threefold repetition or the 50-move rule (`Art. 9.2.b` / `9.3.b`), whereas pre-move draw claims (`Art. 9.2.a` / `9.3.a`) exist only at the `chess_engine::Game` API level.
- **Platform Testing Coverage:** Builds, static Windows GUI packaging, PE subsystem checks, CTest suites, and live window captures were verified on **Windows 10/11 (x64)** with WinLibs MinGW-w64; separate clean-host testing without dev tools and native Linux/macOS GUI runs were not executed in this environment.

---

## License and Asset Credits

### Project License

No open-source license has been specified for this repository yet (`LICENSE` file omitted; standard copyright applies).

### Third-Party Libraries & Assets

| Resource | Usage | License |
| :--- | :--- | :--- |
| **SFML 3.0.2** | Windowing, 2D rendering, input handling | [zlib/png License](https://github.com/SFML/SFML/blob/3.0.2/license.md) (`Copyright (C) 2007-2025 Laurent Gomila`) |
| **FreeType** | Font rasterization (fetched by SFML) | [FreeType License (FTL)](https://freetype.org/license.html) |
| **nlohmann/json v3.11.3** | Local JSON serialization & schema parsing | [MIT License](https://github.com/nlohmann/json/blob/v3.11.3/LICENSE.MIT) (`Copyright (c) 2013-2022 Niels Lohmann`) |
| **DejaVuSans-Bold** (`assets/fonts/DejaVuSans-Bold.ttf`) | Desktop UI typography | Bitstream Vera / Arev / Public Domain DejaVu License ([`assets/fonts/LICENSE_DEJAVU`](assets/fonts/LICENSE_DEJAVU)) |
| **Chess Piece Sprites** (`assets/pieces/*.png`) | 12 board & captured-piece sprites | Original transparent PNG assets generated for this project |
