#include "game/Game.hpp"
#include "pieces/Piece.hpp"
#include "storage/FileStorage.hpp"
#include "storage/GameHistoryManager.hpp"
#include "storage/GameSerializer.hpp"
#include "storage/SaveGameManager.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace
{

int g_failures = 0;

void check(bool condition, const char* expr, int line)
{
    if (!condition)
    {
        std::cerr << "Storage test failure at line " << line << ": " << expr << '\n';
        ++g_failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

struct ScopedTempStorage
{
    std::filesystem::path root;

    explicit ScopedTempStorage(const std::string& name)
    {
        std::error_code ec;
        root = std::filesystem::temp_directory_path(ec) / ("ChessTest_" + name);
        std::filesystem::remove_all(root, ec);
    }

    ~ScopedTempStorage()
    {
        std::error_code ec;
        std::filesystem::remove_all(root, ec);
    }
};

chess::Position alg(const char* sq)
{
    return *chess::Position::fromAlgebraic(sq);
}

void testCompleteSaveLoadAndRestartPersistence()
{
    ScopedTempStorage temp("save_load_restart");
    chess::storage::FileStorage storage(temp.root);

    std::string savedId;
    {
        chess::Game game(chess::Difficulty::Expert, chess::GameMode::SinglePlayer);
        savedId = game.getGameId();

        // Play moves involving captures, check, and castling eligibility:
        // 1. e4 e5 2. Bc4 c6 3. Nf3 d5 4. exd5 cxd5 5. Bb5+
        CHECK(game.makeMove(alg("e2"), alg("e4")));
        CHECK(game.makeMove(alg("e7"), alg("e5")));
        CHECK(game.makeMove(alg("f1"), alg("c4")));
        CHECK(game.makeMove(alg("c7"), alg("c6")));
        CHECK(game.makeMove(alg("g1"), alg("f3")));
        CHECK(game.makeMove(alg("d7"), alg("d5")));
        CHECK(game.makeMove(alg("e4"), alg("d5")));
        CHECK(game.makeMove(alg("c6"), alg("d5")));
        CHECK(game.makeMove(alg("c4"), alg("b5"))); // Check!

        CHECK(game.getDifficulty() == chess::Difficulty::Expert);
        CHECK(game.getCurrentTurn() == chess::PieceColor::Black);
        CHECK(game.getStatus() == chess::GameStatus::Check);
        CHECK(game.getPlayer1().getScore() == 1); // d5 pawn captured
        CHECK(game.getPlayer2().getScore() == 1); // d5 pawn captured
        CHECK(game.getFullMoveNumber() == 5);
        CHECK(game.getMoveHistory().size() == 9);

        chess::storage::SaveGameManager saveMgr(storage);
        std::string err;
        CHECK(saveMgr.saveGame(game, err));
        CHECK(err.empty());
        CHECK(storage.fileExists(storage.getSaveFilePath(savedId)));
    }

    // Simulate application restart: fresh SaveGameManager and fresh Game object
    {
        chess::storage::SaveGameManager reloadedMgr(storage);
        std::vector<chess::storage::SavedGameSummary> list;
        std::vector<std::string> warnings;
        CHECK(reloadedMgr.listSavedGames(list, warnings));
        CHECK(warnings.empty());
        CHECK(list.size() == 1);
        CHECK(list[0].gameId == savedId);
        CHECK(list[0].difficulty == chess::Difficulty::Expert);
        CHECK(list[0].currentTurn == chess::PieceColor::Black);
        CHECK(list[0].whiteScore == 1);
        CHECK(list[0].blackScore == 1);
        CHECK(list[0].completedMoves == 9);
        CHECK(list[0].fullMoveNumber == 5);

        chess::storage::SavedGameData loadedData;
        std::string err;
        CHECK(reloadedMgr.loadGame(savedId, loadedData, err));

        chess::Game restoredGame(chess::GameMode::SinglePlayer, chess::Difficulty::Easy);
        CHECK(restoredGame.restoreFromSnapshot(loadedData.snapshot));
        CHECK(restoredGame.getGameId() == savedId);
        CHECK(restoredGame.getGameMode() == chess::GameMode::SinglePlayer);
        CHECK(restoredGame.getDifficulty() == chess::Difficulty::Expert);
        CHECK(restoredGame.getCurrentTurn() == chess::PieceColor::Black);
        CHECK(restoredGame.getStatus() == chess::GameStatus::Check);
        CHECK(restoredGame.getPlayer1().getScore() == 1);
        CHECK(restoredGame.getPlayer2().getScore() == 1);
        CHECK(restoredGame.getPlayer1().getCapturedPieces().size() == 1);
        CHECK(restoredGame.getPlayer2().getCapturedPieces().size() == 1);
        CHECK(restoredGame.getFullMoveNumber() == 5);
        CHECK(restoredGame.getMoveHistory().size() == 9);
        CHECK(restoredGame.getBoard().canCastle(chess::PieceColor::White, true));
        CHECK(restoredGame.getBoard().canCastle(chess::PieceColor::White, false));

        // Continue playing legally after restore (Black blocks check with Bd7)
        CHECK(restoredGame.makeMove(alg("c8"), alg("d7")));
        CHECK(restoredGame.getCurrentTurn() == chess::PieceColor::White);
        CHECK(restoredGame.getStatus() == chess::GameStatus::InProgress);
        // White can castle kingside immediately!
        CHECK(restoredGame.makeMove(alg("e1"), alg("g1")));
        const chess::Piece* g1Piece = restoredGame.getBoard().getPiece(alg("g1"));
        const chess::Piece* f1Piece = restoredGame.getBoard().getPiece(alg("f1"));
        CHECK(g1Piece != nullptr && g1Piece->getType() == chess::PieceType::King);
        CHECK(f1Piece != nullptr && f1Piece->getType() == chess::PieceType::Rook);
    }
}

void testSpecialRulesAfterLoading()
{
    ScopedTempStorage temp("special_after_load");
    chess::storage::FileStorage storage(temp.root);
    chess::storage::SaveGameManager saveMgr(storage);

    // 1. En passant right survives save/load immediately
    {
        chess::Game game(chess::Difficulty::Medium);
        CHECK(game.makeMove(alg("e2"), alg("e4")));
        CHECK(game.makeMove(alg("a7"), alg("a6")));
        CHECK(game.makeMove(alg("e4"), alg("e5")));
        CHECK(game.makeMove(alg("d7"), alg("d5"))); // Sets en passant on d6

        std::string err;
        CHECK(saveMgr.saveGame(game, err));

        chess::storage::SavedGameData loaded;
        CHECK(saveMgr.loadGame(game.getGameId(), loaded, err));
        chess::Game restored;
        CHECK(restored.restoreFromSnapshot(loaded.snapshot));
        CHECK(restored.getBoard().getEnPassantTarget() == alg("d6"));

        CHECK(restored.makeMove(alg("e5"), alg("d6"))); // Execute en passant
        CHECK(restored.getBoard().isEmpty(alg("d5")));
        CHECK(restored.getPlayer1().getScore() == 1);
    }

    // 2. Repetition & fifty-move draw detection continue accurately after loading
    {
        chess::Game repGame(chess::Difficulty::Medium);
        // Play Knights back and forth once (position seen twice)
        CHECK(repGame.makeMove(alg("g1"), alg("f3")));
        CHECK(repGame.makeMove(alg("g8"), alg("f6")));
        CHECK(repGame.makeMove(alg("f3"), alg("g1")));
        CHECK(repGame.makeMove(alg("f6"), alg("g8")));
        CHECK(repGame.getCurrentPositionCount() == 2);
        CHECK(!repGame.canClaimThreefoldRepetition());

        std::string err;
        CHECK(saveMgr.saveGame(repGame, err));
        chess::storage::SavedGameData loaded;
        CHECK(saveMgr.loadGame(repGame.getGameId(), loaded, err));

        chess::Game restoredRep;
        CHECK(restoredRep.restoreFromSnapshot(loaded.snapshot));
        CHECK(restoredRep.getCurrentPositionCount() == 2);
        CHECK(restoredRep.getHalfMoveClock() == 4);

        // Repeat once more -> threefold claim becomes eligible!
        CHECK(restoredRep.makeMove(alg("g1"), alg("f3")));
        CHECK(restoredRep.makeMove(alg("g8"), alg("f6")));
        CHECK(restoredRep.makeMove(alg("f3"), alg("g1")));
        CHECK(restoredRep.makeMove(alg("f6"), alg("g8")));
        CHECK(restoredRep.getCurrentPositionCount() == 3);
        CHECK(restoredRep.canClaimThreefoldRepetition());

        // Save at count 3, reload, and repeat two more cycles -> Fivefold automatic draw
        CHECK(saveMgr.saveGame(restoredRep, err));
        CHECK(saveMgr.loadGame(restoredRep.getGameId(), loaded, err));
        chess::Game restoredFive;
        CHECK(restoredFive.restoreFromSnapshot(loaded.snapshot));
        CHECK(restoredFive.getCurrentPositionCount() == 3);
        for (int cycle = 0; cycle < 2; ++cycle)
        {
            CHECK(restoredFive.makeMove(alg("g1"), alg("f3")));
            CHECK(restoredFive.makeMove(alg("g8"), alg("f6")));
            CHECK(restoredFive.makeMove(alg("f3"), alg("g1")));
            CHECK(restoredFive.makeMove(alg("f6"), alg("g8")));
        }
        CHECK(restoredFive.isGameOver());
        CHECK(restoredFive.getDrawReason() == chess::DrawReason::FivefoldRepetition);

        // Save at halfMoveClock = 149 (via restored snapshot), reload, play 1 quiet move -> 75-move draw
        chess::Game seventyFiveSrc;
        chess::GameSnapshot clockSnap = seventyFiveSrc.exportSnapshot();
        clockSnap.halfMoveClock = 149;
        CHECK(saveMgr.saveSnapshot(clockSnap, "2026-12-18 14:00:00", err));
        CHECK(saveMgr.loadGame(clockSnap.gameId, loaded, err));
        chess::Game restoredClock;
        CHECK(restoredClock.restoreFromSnapshot(loaded.snapshot));
        CHECK(restoredClock.canClaimFiftyMoveRule());
        CHECK(restoredClock.makeMove(alg("g1"), alg("f3")));
        CHECK(restoredClock.isGameOver());
        CHECK(restoredClock.getDrawReason() == chess::DrawReason::SeventyFiveMoveRule);
    }

    // 3. Cannot save pending pawn promotion or finished match
    {
        chess::Game promoGame(chess::Difficulty::Medium);
        const std::pair<const char*, const char*> seq[] = {
            {"b2", "b4"}, {"a7", "a5"},
            {"b4", "a5"}, {"b8", "c6"},
            {"a5", "a6"}, {"c6", "b4"},
            {"a6", "b7"}, {"b4", "d5"},
            {"b7", "a8"}
        };
        for (const auto& [f, t] : seq)
        {
            CHECK(promoGame.makeMove(alg(f), alg(t)));
        }
        CHECK(promoGame.hasPendingPromotion());
        CHECK(!promoGame.canSaveGame());

        std::string err;
        CHECK(!saveMgr.saveGame(promoGame, err));
        CHECK(!err.empty());
    }
}

void testMultipleSavesDeletionCorruptAndFailedWrites()
{
    ScopedTempStorage temp("multi_corrupt_fail");
    chess::storage::FileStorage storage(temp.root);
    chess::storage::SaveGameManager saveMgr(storage);

    chess::Game g1(chess::Difficulty::Easy);
    CHECK(g1.makeMove(alg("e2"), alg("e4")));
    chess::Game g2(chess::Difficulty::Medium);
    CHECK(g2.makeMove(alg("d2"), alg("d4")));
    chess::Game g3(chess::Difficulty::Expert);
    CHECK(g3.makeMove(alg("c2"), alg("c4")));

    std::string err;
    CHECK(saveMgr.saveSnapshot(g1.exportSnapshot(), "2026-12-18 10:00:00", err));
    CHECK(saveMgr.saveSnapshot(g2.exportSnapshot(), "2026-12-18 10:05:00", err));
    CHECK(saveMgr.saveSnapshot(g3.exportSnapshot(), "2026-12-18 10:10:00", err));

    // Delete one save
    CHECK(saveMgr.deleteSavedGame(g2.getGameId(), err));
    CHECK(!saveMgr.hasSavedGame(g2.getGameId()));

    // Write corrupted JSON and incompatible version into saves/
    {
        std::ofstream badJson(storage.getSavesDirectory() / "corrupt.json");
        badJson << "{ not valid json !!!";
    }
    {
        chess::storage::SavedGameData badVer;
        badVer.formatVersion = 999;
        badVer.savedAt = "2026-12-18 11:00:00";
        badVer.snapshot = g1.exportSnapshot();
        badVer.snapshot.gameId = "future-ver";
        std::ofstream verFile(storage.getSavesDirectory() / "incompatible.json");
        verFile << chess::storage::GameSerializer::serializeSavedGame(badVer);
    }

    // Listing should load valid saves (g3, g1) cleanly and report 2 warnings without crashing
    std::vector<chess::storage::SavedGameSummary> list;
    std::vector<std::string> warnings;
    CHECK(saveMgr.listSavedGames(list, warnings));
    CHECK(list.size() == 2);
    CHECK(list[0].gameId == g3.getGameId());
    CHECK(list[1].gameId == g1.getGameId());
    CHECK(warnings.size() == 2);

    // Missing save load returns clean error
    chess::storage::SavedGameData missing;
    CHECK(!saveMgr.loadGame("non_existent_game_id", missing, err));
    CHECK(!err.empty());

    // Simulate failed write when destination path is blocked (read-only / directory conflict)
    // Verify safe atomic helper preserves existing valid save when write fails
    const std::filesystem::path validPath = storage.getSaveFilePath(g1.getGameId());
    std::string beforeContent;
    CHECK(storage.readFile(validPath, beforeContent, err));

    // Keep an existing open stream or directory obstruction test for writeFileSafe
    const std::filesystem::path blockedPath = storage.getSavesDirectory() / "blocked_target.json";
    std::filesystem::create_directories(blockedPath);
    CHECK(!storage.writeFileSafe(blockedPath, "{\"test\":1}", err));
    CHECK(!err.empty());

    // Ensure valid g1 file stayed completely intact after failed write elsewhere
    std::string afterContent;
    CHECK(storage.readFile(validPath, afterContent, err));
    CHECK(afterContent == beforeContent);
}

void testGameHistoryRecordingDuplicatesAndDeletion()
{
    ScopedTempStorage temp("history");
    chess::storage::FileStorage storage(temp.root);
    chess::storage::GameHistoryManager historyMgr(storage);

    // 1. Refuse recording unfinished match
    {
        chess::Game active(chess::Difficulty::Easy);
        CHECK(active.makeMove(alg("e2"), alg("e4")));
        std::string err;
        CHECK(!historyMgr.recordCompletedGame(active, err));
    }

    // 2. Record Checkmate (Fool's Mate)
    chess::Game checkmateGame(chess::GameMode::Multiplayer);
    CHECK(checkmateGame.makeMove(alg("f2"), alg("f3")));
    CHECK(checkmateGame.makeMove(alg("e7"), alg("e5")));
    CHECK(checkmateGame.makeMove(alg("g2"), alg("g4")));
    CHECK(checkmateGame.makeMove(alg("d8"), alg("h4")));
    CHECK(checkmateGame.getStatus() == chess::GameStatus::Checkmate);

    std::string err;
    CHECK(historyMgr.recordCompletedGame(checkmateGame, err));
    // Duplicate prevention in same manager instance
    CHECK(!historyMgr.recordCompletedGame(checkmateGame, err));

    // Duplicate prevention across restarted manager instance
    {
        chess::storage::GameHistoryManager restartedMgr(storage);
        CHECK(restartedMgr.hasRecord(checkmateGame.getGameId()));
        CHECK(!restartedMgr.recordCompletedGame(checkmateGame, err));
    }

    // Verify stored metadata and move history
    chess::storage::GameHistoryRecord rec;
    CHECK(historyMgr.getRecord(checkmateGame.getGameId(), rec, err));
    CHECK(!rec.difficulty.has_value());
    CHECK(rec.gameMode == chess::GameMode::Multiplayer);
    CHECK(rec.outcome == chess::storage::MatchOutcome::BlackWins);
    CHECK(rec.finalStatus == chess::GameStatus::Checkmate);
    CHECK(rec.totalMoves == 4);
    CHECK(rec.moveHistory.size() == 4);
    CHECK(rec.moveHistory.back().givesCheckmate);

    // Record another match via draw so we have 2 records to test delete + clear
    chess::Game drawGame(chess::GameMode::Multiplayer);
    for (int i = 0; i < 2; ++i)
    {
        CHECK(drawGame.makeMove(alg("g1"), alg("f3")));
        CHECK(drawGame.makeMove(alg("g8"), alg("f6")));
        CHECK(drawGame.makeMove(alg("f3"), alg("g1")));
        CHECK(drawGame.makeMove(alg("f6"), alg("g8")));
    }
    CHECK(drawGame.claimThreefoldRepetition());
    CHECK(historyMgr.recordCompletedGame(drawGame, err));

    std::vector<chess::storage::GameHistoryRecord> allRecords;
    std::vector<std::string> warnings;
    CHECK(historyMgr.listHistory(allRecords, warnings));
    CHECK(allRecords.size() == 2);

    // Delete single record
    CHECK(historyMgr.deleteRecord(checkmateGame.getGameId(), err));
    CHECK(!historyMgr.hasRecord(checkmateGame.getGameId()));
    CHECK(historyMgr.listHistory(allRecords, warnings));
    CHECK(allRecords.size() == 1);
    CHECK(allRecords[0].gameId == drawGame.getGameId());

    // Clear all history
    CHECK(historyMgr.clearAllHistory(err));
    CHECK(historyMgr.listHistory(allRecords, warnings));
    CHECK(allRecords.empty());

    // Record completed Single Player match & verify gameMode persistence
    chess::Game spGame(chess::Difficulty::Expert, chess::GameMode::SinglePlayer);
    CHECK(spGame.makeMove(alg("f2"), alg("f3")));
    CHECK(spGame.makeMove(alg("e7"), alg("e5")));
    CHECK(spGame.makeMove(alg("g2"), alg("g4")));
    CHECK(spGame.makeMove(alg("d8"), alg("h4")));
    CHECK(historyMgr.recordCompletedGame(spGame, err));
    chess::storage::GameHistoryRecord spRec;
    CHECK(historyMgr.getRecord(spGame.getGameId(), spRec, err));
    CHECK(spRec.gameMode == chess::GameMode::SinglePlayer);
    CHECK(spRec.difficulty == chess::Difficulty::Expert);
    CHECK(spRec.outcome == chess::storage::MatchOutcome::BlackWins);

    // Backwards compatibility: deserialize a formatVersion 1 multiplayer save lacking gameMode
    const std::string legacyV1Json = R"({
      "formatVersion": 1,
      "savedAt": "2026-12-18 12:00:00",
      "gameId": "legacy-v1-game",
      "difficulty": "Medium",
      "currentTurn": "Black",
      "status": "InProgress",
      "state": "Playing",
      "drawReason": "None",
      "halfMoveClock": 0,
      "fullMoveNumber": 1,
      "castlingRights": {
        "whiteKingside": true,
        "whiteQueenside": true,
        "blackKingside": true,
        "blackQueenside": true
      },
      "enPassantTarget": null,
      "players": {
        "white": { "score": 0, "captured": [] },
        "black": { "score": 0, "captured": [] }
      },
      "pieces": [
        { "row": 7, "col": 4, "type": "King", "color": "White", "hasMoved": false },
        { "row": 6, "col": 4, "type": "Pawn", "color": "White", "hasMoved": false },
        { "row": 1, "col": 4, "type": "Pawn", "color": "Black", "hasMoved": false },
        { "row": 0, "col": 4, "type": "King", "color": "Black", "hasMoved": false }
      ],
      "positionCounts": {},
      "moveHistory": []
    })";
    chess::storage::SavedGameData legacyParsed;
    CHECK(chess::storage::GameSerializer::deserializeSavedGame(legacyV1Json, legacyParsed, err));
    CHECK(legacyParsed.formatVersion == 1);
    CHECK(legacyParsed.snapshot.gameMode == chess::GameMode::Multiplayer);
    CHECK(!legacyParsed.snapshot.difficulty.has_value());
    CHECK(legacyParsed.snapshot.player1Name == "Player 1");
    CHECK(legacyParsed.snapshot.player2Name == "Player 2");

    // Multiplayer save/load & history round-trip with custom player names
    {
        ScopedTempStorage namedTemp("mp_names");
        chess::storage::FileStorage namedStorage(namedTemp.root);
        chess::storage::SaveGameManager namedSaveMgr(namedStorage);
        chess::storage::GameHistoryManager namedHistMgr(namedStorage);

        chess::Game mpGame;
        mpGame.startNewGame(chess::GameMode::Multiplayer,
                            std::nullopt,
                            "  Alice Smith ",
                            "Bob Jones");
        CHECK(mpGame.makeMove(alg("f2"), alg("f3")));
        CHECK(mpGame.makeMove(alg("e7"), alg("e5")));
        CHECK(namedSaveMgr.saveGame(mpGame, err));

        std::vector<chess::storage::SavedGameSummary> summaries;
        std::vector<std::string> listWarnings;
        CHECK(namedSaveMgr.listSavedGames(summaries, listWarnings));
        CHECK(summaries.size() == 1);
        CHECK(summaries[0].player1Name == "Alice Smith");
        CHECK(summaries[0].player2Name == "Bob Jones");

        chess::storage::SavedGameData loadedNamed;
        CHECK(namedSaveMgr.loadGame(mpGame.getGameId(), loadedNamed, err));
        CHECK(loadedNamed.snapshot.player1Name == "Alice Smith");
        CHECK(loadedNamed.snapshot.player2Name == "Bob Jones");

        chess::Game restoredNamed;
        CHECK(restoredNamed.restoreFromSnapshot(loadedNamed.snapshot));
        CHECK(restoredNamed.getPlayer1().getName() == "Alice Smith");
        CHECK(restoredNamed.getPlayer2().getName() == "Bob Jones");

        // Finish Fool's Mate -> history stores and preserves both names
        CHECK(restoredNamed.makeMove(alg("g2"), alg("g4")));
        CHECK(restoredNamed.makeMove(alg("d8"), alg("h4")));
        CHECK(namedHistMgr.recordCompletedGame(restoredNamed, err));

        chess::storage::GameHistoryRecord namedRec;
        CHECK(namedHistMgr.getRecord(restoredNamed.getGameId(), namedRec, err));
        CHECK(namedRec.player1Name == "Alice Smith");
        CHECK(namedRec.player2Name == "Bob Jones");
        CHECK(namedRec.outcome == chess::storage::MatchOutcome::BlackWins);
    }

    // Obsolete formatVersion 2 multiplayer save containing difficulty="Expert" still loads
    // and normalizes difficulty away while keeping multiplayer highlights enabled
    const std::string legacyMpV2Json = R"({
      "formatVersion": 2,
      "savedAt": "2026-12-18 12:30:00",
      "gameId": "legacy-mp-v2-game",
      "gameMode": "Multiplayer",
      "difficulty": "Expert",
      "currentTurn": "White",
      "status": "InProgress",
      "state": "Playing",
      "drawReason": "None",
      "halfMoveClock": 0,
      "fullMoveNumber": 1,
      "castlingRights": {
        "whiteKingside": true,
        "whiteQueenside": true,
        "blackKingside": true,
        "blackQueenside": true
      },
      "enPassantTarget": null,
      "players": {
        "white": { "score": 0, "captured": [] },
        "black": { "score": 0, "captured": [] }
      },
      "pieces": [
        { "row": 7, "col": 4, "type": "King", "color": "White", "hasMoved": false },
        { "row": 6, "col": 4, "type": "Pawn", "color": "White", "hasMoved": false },
        { "row": 1, "col": 4, "type": "Pawn", "color": "Black", "hasMoved": false },
        { "row": 0, "col": 4, "type": "King", "color": "Black", "hasMoved": false }
      ],
      "positionCounts": {},
      "moveHistory": []
    })";
    chess::storage::SavedGameData mpV2Parsed;
    CHECK(chess::storage::GameSerializer::deserializeSavedGame(legacyMpV2Json, mpV2Parsed, err));
    CHECK(mpV2Parsed.snapshot.gameMode == chess::GameMode::Multiplayer);
    CHECK(!mpV2Parsed.snapshot.difficulty.has_value());
    chess::Game mpRestored;
    CHECK(mpRestored.restoreFromSnapshot(mpV2Parsed.snapshot));
    CHECK(!mpRestored.getDifficulty().has_value());
    CHECK(mpRestored.isMoveHighlightingEnabled());

    // Saving a new Multiplayer game must omit "difficulty" from JSON
    chess::storage::SavedGameData newMpData;
    newMpData.savedAt = "2026-12-18 13:00:00";
    newMpData.snapshot = mpRestored.exportSnapshot();
    const std::string serializedMp = chess::storage::GameSerializer::serializeSavedGame(newMpData);
    CHECK(serializedMp.find("\"difficulty\"") == std::string::npos);

    // Multiplayer history serialization omits "difficulty"; obsolete history difficulty loads safely
    chess::storage::GameHistoryRecord mpHistRec;
    mpHistRec.gameId = "mp-history-no-diff";
    mpHistRec.completedAt = "2026-12-18 13:05:00";
    mpHistRec.gameMode = chess::GameMode::Multiplayer;
    mpHistRec.finalStatus = chess::GameStatus::Stalemate;
    mpHistRec.drawReason = chess::DrawReason::Stalemate;
    const std::string serializedMpHist =
        chess::storage::GameSerializer::serializeHistoryRecord(mpHistRec);
    CHECK(serializedMpHist.find("\"difficulty\"") == std::string::npos);
    chess::storage::GameHistoryRecord mpHistParsed;
    CHECK(chess::storage::GameSerializer::deserializeHistoryRecord(serializedMpHist, mpHistParsed, err));
    CHECK(!mpHistParsed.difficulty.has_value());
}

} // namespace

int main()
{
    testCompleteSaveLoadAndRestartPersistence();
    testSpecialRulesAfterLoading();
    testMultipleSavesDeletionCorruptAndFailedWrites();
    testGameHistoryRecordingDuplicatesAndDeletion();

    if (g_failures > 0)
    {
        return 1;
    }

    std::cout << "All persistent storage and history tests passed.\n";
    return 0;
}
