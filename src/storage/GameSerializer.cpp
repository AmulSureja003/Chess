#include "storage/GameSerializer.hpp"

#include <nlohmann/json.hpp>

#include <array>

namespace chess::storage
{

namespace
{

using json = nlohmann::json;

json serializePosition(const Position& pos)
{
    return json{{"row", pos.row}, {"col", pos.col}};
}

bool deserializePosition(const json& obj, Position& outPos)
{
    if (!obj.is_object() ||
        !obj.contains("row") || !obj["row"].is_number_integer() ||
        !obj.contains("col") || !obj["col"].is_number_integer())
    {
        return false;
    }

    outPos.row = obj["row"].get<int>();
    outPos.col = obj["col"].get<int>();
    return outPos.isValid();
}

json serializeMoveHistory(const std::vector<MoveRecord>& moves)
{
    json arr = json::array();
    for (const MoveRecord& move : moves)
    {
        json item{
            {"fullMoveNumber", move.fullMoveNumber},
            {"playerColor", GameSerializer::pieceColorToString(move.playerColor)},
            {"pieceType", GameSerializer::pieceTypeToString(move.pieceType)},
            {"from", serializePosition(move.from)},
            {"to", serializePosition(move.to)},
            {"isCapture", move.isCapture},
            {"isCastling", move.isCastling},
            {"isEnPassant", move.isEnPassant},
            {"givesCheck", move.givesCheck},
            {"givesCheckmate", move.givesCheckmate},
            {"notation", move.notation}
        };
        if (move.capturedType.has_value())
        {
            item["capturedType"] = GameSerializer::pieceTypeToString(*move.capturedType);
        }
        else
        {
            item["capturedType"] = nullptr;
        }
        if (move.promotionType.has_value())
        {
            item["promotionType"] = GameSerializer::pieceTypeToString(*move.promotionType);
        }
        else
        {
            item["promotionType"] = nullptr;
        }
        arr.push_back(std::move(item));
    }
    return arr;
}

bool deserializeMoveHistory(const json& arr,
                            std::vector<MoveRecord>& outMoves,
                            std::string& outError)
{
    if (!arr.is_array())
    {
        outError = "moveHistory must be a JSON array.";
        return false;
    }

    outMoves.clear();
    outMoves.reserve(arr.size());

    for (const json& item : arr)
    {
        if (!item.is_object() ||
            !item.contains("fullMoveNumber") || !item["fullMoveNumber"].is_number_integer() ||
            !item.contains("playerColor") || !item["playerColor"].is_string() ||
            !item.contains("pieceType") || !item["pieceType"].is_string() ||
            !item.contains("from") || !item.contains("to") ||
            !item.contains("isCapture") || !item["isCapture"].is_boolean() ||
            !item.contains("isCastling") || !item["isCastling"].is_boolean() ||
            !item.contains("isEnPassant") || !item["isEnPassant"].is_boolean() ||
            !item.contains("givesCheck") || !item["givesCheck"].is_boolean() ||
            !item.contains("givesCheckmate") || !item["givesCheckmate"].is_boolean() ||
            !item.contains("notation") || !item["notation"].is_string())
        {
            outError = "Invalid moveHistory entry fields.";
            return false;
        }

        MoveRecord move;
        move.fullMoveNumber = item["fullMoveNumber"].get<int>();
        if (move.fullMoveNumber < 1)
        {
            outError = "Invalid move fullMoveNumber.";
            return false;
        }

        if (!GameSerializer::pieceColorFromString(item["playerColor"].get<std::string>(),
                                                  move.playerColor) ||
            !GameSerializer::pieceTypeFromString(item["pieceType"].get<std::string>(),
                                                 move.pieceType) ||
            !deserializePosition(item["from"], move.from) ||
            !deserializePosition(item["to"], move.to))
        {
            outError = "Invalid move coordinates or piece fields.";
            return false;
        }

        move.isCapture = item["isCapture"].get<bool>();
        move.isCastling = item["isCastling"].get<bool>();
        move.isEnPassant = item["isEnPassant"].get<bool>();
        move.givesCheck = item["givesCheck"].get<bool>();
        move.givesCheckmate = item["givesCheckmate"].get<bool>();
        move.notation = item["notation"].get<std::string>();

        if (item.contains("capturedType") && !item["capturedType"].is_null())
        {
            if (!item["capturedType"].is_string())
            {
                outError = "Invalid capturedType in moveHistory.";
                return false;
            }
            PieceType captured{};
            if (!GameSerializer::pieceTypeFromString(item["capturedType"].get<std::string>(), captured))
            {
                outError = "Unknown capturedType in moveHistory.";
                return false;
            }
            move.capturedType = captured;
        }

        if (item.contains("promotionType") && !item["promotionType"].is_null())
        {
            if (!item["promotionType"].is_string())
            {
                outError = "Invalid promotionType in moveHistory.";
                return false;
            }
            PieceType promo{};
            if (!GameSerializer::pieceTypeFromString(item["promotionType"].get<std::string>(), promo))
            {
                outError = "Unknown promotionType in moveHistory.";
                return false;
            }
            move.promotionType = promo;
        }

        outMoves.push_back(std::move(move));
    }

    return true;
}

json serializeCapturedList(const std::vector<PieceType>& captured)
{
    json arr = json::array();
    for (PieceType type : captured)
    {
        arr.push_back(GameSerializer::pieceTypeToString(type));
    }
    return arr;
}

bool deserializeCapturedList(const json& arr,
                           std::vector<PieceType>& outCaptured,
                           std::string& outError)
{
    if (!arr.is_array())
    {
        outError = "Captured pieces field must be an array.";
        return false;
    }

    outCaptured.clear();
    outCaptured.reserve(arr.size());
    for (const json& item : arr)
    {
        if (!item.is_string())
        {
            outError = "Captured piece entry must be a string.";
            return false;
        }
        PieceType type{};
        if (!GameSerializer::pieceTypeFromString(item.get<std::string>(), type))
        {
            outError = "Unknown captured piece type.";
            return false;
        }
        outCaptured.push_back(type);
    }
    return true;
}

} // namespace

std::string GameSerializer::serializeSavedGame(const SavedGameData& data)
{
    const GameSnapshot& s = data.snapshot;

    json piecesArr = json::array();
    for (const PieceSnapshot& p : s.pieces)
    {
        piecesArr.push_back(json{
            {"row", p.position.row},
            {"col", p.position.col},
            {"type", pieceTypeToString(p.type)},
            {"color", pieceColorToString(p.color)},
            {"hasMoved", p.hasMoved}
        });
    }

    json countsObj = json::object();
    for (const auto& [key, count] : s.positionCounts)
    {
        countsObj[key] = count;
    }

    json root{
        {"formatVersion", data.formatVersion},
        {"savedAt", data.savedAt},
        {"gameId", s.gameId},
        {"gameMode", gameModeToString(s.gameMode)},
        {"humanSide", "White"},
        {"computerSide", (s.gameMode == GameMode::SinglePlayer) ? json("Black") : json(nullptr)},
        {"currentTurn", pieceColorToString(s.currentTurn)},
        {"status", gameStatusToString(s.status)},
        {"state", gameStateToString(s.state)},
        {"drawReason", drawReasonToString(s.drawReason)},
        {"halfMoveClock", s.halfMoveClock},
        {"fullMoveNumber", s.fullMoveNumber},
        {"castlingRights", {
            {"whiteKingside", s.castlingRights.whiteKingside},
            {"whiteQueenside", s.castlingRights.whiteQueenside},
            {"blackKingside", s.castlingRights.blackKingside},
            {"blackQueenside", s.castlingRights.blackQueenside}
        }},
        {"enPassantTarget", s.enPassantTarget.has_value()
                                ? serializePosition(*s.enPassantTarget)
                                : json(nullptr)},
        {"players", {
            {"white", {
                {"name", (s.gameMode == GameMode::SinglePlayer)
                             ? std::string("Player")
                             : Player::normalizeName(s.player1Name)},
                {"score", s.whiteScore},
                {"captured", serializeCapturedList(s.whiteCaptured)}
            }},
            {"black", {
                {"name", (s.gameMode == GameMode::SinglePlayer)
                             ? std::string("Computer")
                             : Player::normalizeName(s.player2Name)},
                {"score", s.blackScore},
                {"captured", serializeCapturedList(s.blackCaptured)}
            }}
        }},
        {"pieces", std::move(piecesArr)},
        {"positionCounts", std::move(countsObj)},
        {"moveHistory", serializeMoveHistory(s.moveHistory)}
    };

    if (s.gameMode == GameMode::SinglePlayer)
    {
        root["difficulty"] = difficultyToString(s.difficulty.value_or(Difficulty::Medium));
    }

    return root.dump(2);
}

bool GameSerializer::deserializeSavedGame(const std::string& jsonText,
                                          SavedGameData& outData,
                                          std::string& outError)
{
    const json root = json::parse(jsonText, nullptr, false);
    if (root.is_discarded() || !root.is_object())
    {
        outError = "Invalid JSON syntax in saved game file.";
        return false;
    }

    if (!root.contains("formatVersion") || !root["formatVersion"].is_number_integer())
    {
        outError = "Missing or invalid save formatVersion.";
        return false;
    }

    const int version = root["formatVersion"].get<int>();
    if (version < MIN_SUPPORTED_FORMAT_VERSION || version > CURRENT_FORMAT_VERSION)
    {
        outError = "Incompatible save formatVersion: " + std::to_string(version);
        return false;
    }

    const std::array<const char*, 13> requiredFields = {
        "savedAt", "gameId", "currentTurn", "status", "state",
        "drawReason", "halfMoveClock", "fullMoveNumber", "castlingRights",
        "enPassantTarget", "players", "pieces", "moveHistory"
    };
    for (const char* field : requiredFields)
    {
        if (!root.contains(field))
        {
            outError = std::string("Missing required save field: ") + field;
            return false;
        }
    }

    SavedGameData parsed;
    parsed.formatVersion = version;

    // Version 1 saves predate gameMode and represent Local Multiplayer matches
    if (root.contains("gameMode"))
    {
        if (!root["gameMode"].is_string() ||
            !gameModeFromString(root["gameMode"].get<std::string>(), parsed.snapshot.gameMode))
        {
            outError = "Invalid gameMode in saved game file.";
            return false;
        }
    }
    else if (version >= 2)
    {
        outError = "Missing gameMode in formatVersion 2 save file.";
        return false;
    }
    else
    {
        parsed.snapshot.gameMode = GameMode::Multiplayer;
    }

    if (root.contains("computerSide") && !root["computerSide"].is_null())
    {
        if (!root["computerSide"].is_string() ||
            (parsed.snapshot.gameMode == GameMode::SinglePlayer &&
             root["computerSide"].get<std::string>() != "Black"))
        {
            outError = "Invalid computerSide in saved game file.";
            return false;
        }
    }

    if (!root["savedAt"].is_string() || !root["gameId"].is_string())
    {
        outError = "Invalid savedAt or gameId type.";
        return false;
    }
    parsed.savedAt = root["savedAt"].get<std::string>();
    parsed.snapshot.gameId = root["gameId"].get<std::string>();
    if (parsed.savedAt.empty() || parsed.snapshot.gameId.empty())
    {
        outError = "savedAt and gameId cannot be empty.";
        return false;
    }

    if (parsed.snapshot.gameMode == GameMode::SinglePlayer)
    {
        Difficulty parsedDifficulty{};
        if (!root.contains("difficulty") || !root["difficulty"].is_string() ||
            !difficultyFromString(root["difficulty"].get<std::string>(), parsedDifficulty))
        {
            outError = "Missing or invalid difficulty for Single Player saved game.";
            return false;
        }
        parsed.snapshot.difficulty = parsedDifficulty;
    }
    else
    {
        // Obsolete difficulty values in legacy multiplayer saves are accepted and discarded
        if (root.contains("difficulty") && !root["difficulty"].is_null())
        {
            Difficulty obsolete{};
            if (!root["difficulty"].is_string() ||
                !difficultyFromString(root["difficulty"].get<std::string>(), obsolete))
            {
                outError = "Invalid obsolete difficulty field in saved game file.";
                return false;
            }
        }
        parsed.snapshot.difficulty = std::nullopt;
    }

    if (!root["currentTurn"].is_string() ||
        !pieceColorFromString(root["currentTurn"].get<std::string>(), parsed.snapshot.currentTurn) ||
        !root["status"].is_string() ||
        !gameStatusFromString(root["status"].get<std::string>(), parsed.snapshot.status) ||
        !root["state"].is_string() ||
        !gameStateFromString(root["state"].get<std::string>(), parsed.snapshot.state) ||
        !root["drawReason"].is_string() ||
        !drawReasonFromString(root["drawReason"].get<std::string>(), parsed.snapshot.drawReason))
    {
        outError = "Invalid enum values in saved game file.";
        return false;
    }

    if (parsed.snapshot.state != GameState::Playing ||
        (parsed.snapshot.status != GameStatus::InProgress &&
         parsed.snapshot.status != GameStatus::Check))
    {
        outError = "Saved game state must represent an active unfinished match.";
        return false;
    }

    if (!root["halfMoveClock"].is_number_integer() || !root["fullMoveNumber"].is_number_integer())
    {
        outError = "Invalid move counters in saved game file.";
        return false;
    }
    parsed.snapshot.halfMoveClock = root["halfMoveClock"].get<int>();
    parsed.snapshot.fullMoveNumber = root["fullMoveNumber"].get<int>();
    if (parsed.snapshot.halfMoveClock < 0 || parsed.snapshot.fullMoveNumber < 1)
    {
        outError = "Out-of-range move counters in saved game file.";
        return false;
    }

    const json& castling = root["castlingRights"];
    if (!castling.is_object() ||
        !castling.contains("whiteKingside") || !castling["whiteKingside"].is_boolean() ||
        !castling.contains("whiteQueenside") || !castling["whiteQueenside"].is_boolean() ||
        !castling.contains("blackKingside") || !castling["blackKingside"].is_boolean() ||
        !castling.contains("blackQueenside") || !castling["blackQueenside"].is_boolean())
    {
        outError = "Invalid castlingRights object.";
        return false;
    }
    parsed.snapshot.castlingRights.whiteKingside = castling["whiteKingside"].get<bool>();
    parsed.snapshot.castlingRights.whiteQueenside = castling["whiteQueenside"].get<bool>();
    parsed.snapshot.castlingRights.blackKingside = castling["blackKingside"].get<bool>();
    parsed.snapshot.castlingRights.blackQueenside = castling["blackQueenside"].get<bool>();

    if (!root["enPassantTarget"].is_null())
    {
        Position ep{};
        if (!deserializePosition(root["enPassantTarget"], ep))
        {
            outError = "Invalid enPassantTarget coordinates.";
            return false;
        }
        parsed.snapshot.enPassantTarget = ep;
    }

    const json& players = root["players"];
    if (!players.is_object() ||
        !players.contains("white") || !players["white"].is_object() ||
        !players.contains("black") || !players["black"].is_object())
    {
        outError = "Invalid players object.";
        return false;
    }

    const json& white = players["white"];
    const json& black = players["black"];
    if (!white.contains("score") || !white["score"].is_number_integer() || !white.contains("captured") ||
        !black.contains("score") || !black["score"].is_number_integer() || !black.contains("captured"))
    {
        outError = "Invalid player score or captured list.";
        return false;
    }

    parsed.snapshot.whiteScore = white["score"].get<int>();
    parsed.snapshot.blackScore = black["score"].get<int>();
    if (parsed.snapshot.whiteScore < 0 || parsed.snapshot.blackScore < 0)
    {
        outError = "Negative player score in save file.";
        return false;
    }

    // Older saved games without player names fall back to "Player 1" and "Player 2"
    if (white.contains("name") && !white["name"].is_null())
    {
        if (!white["name"].is_string())
        {
            outError = "Invalid white player name in save file.";
            return false;
        }
        const std::string normalized = Player::normalizeName(white["name"].get<std::string>());
        parsed.snapshot.player1Name = normalized.empty() ? "Player 1" : normalized;
    }
    else
    {
        parsed.snapshot.player1Name = "Player 1";
    }

    if (black.contains("name") && !black["name"].is_null())
    {
        if (!black["name"].is_string())
        {
            outError = "Invalid black player name in save file.";
            return false;
        }
        const std::string normalized = Player::normalizeName(black["name"].get<std::string>());
        parsed.snapshot.player2Name = normalized.empty() ? "Player 2" : normalized;
    }
    else
    {
        parsed.snapshot.player2Name = "Player 2";
    }
    if (!deserializeCapturedList(white["captured"], parsed.snapshot.whiteCaptured, outError) ||
        !deserializeCapturedList(black["captured"], parsed.snapshot.blackCaptured, outError))
    {
        return false;
    }

    if (!root["pieces"].is_array())
    {
        outError = "pieces field must be an array.";
        return false;
    }

    std::array<std::array<bool, BOARD_SIZE>, BOARD_SIZE> occupied{};
    int whiteKings = 0;
    int blackKings = 0;
    for (const json& item : root["pieces"])
    {
        if (!item.is_object() ||
            !item.contains("row") || !item["row"].is_number_integer() ||
            !item.contains("col") || !item["col"].is_number_integer() ||
            !item.contains("type") || !item["type"].is_string() ||
            !item.contains("color") || !item["color"].is_string() ||
            !item.contains("hasMoved") || !item["hasMoved"].is_boolean())
        {
            outError = "Invalid piece entry in saved game.";
            return false;
        }

        PieceSnapshot piece;
        piece.position.row = item["row"].get<int>();
        piece.position.col = item["col"].get<int>();
        if (!piece.position.isValid())
        {
            outError = "Piece position out of board bounds.";
            return false;
        }
        if (occupied[piece.position.row][piece.position.col])
        {
            outError = "Duplicate piece on the same square.";
            return false;
        }
        occupied[piece.position.row][piece.position.col] = true;

        if (!pieceTypeFromString(item["type"].get<std::string>(), piece.type) ||
            !pieceColorFromString(item["color"].get<std::string>(), piece.color))
        {
            outError = "Invalid piece type or color.";
            return false;
        }
        piece.hasMoved = item["hasMoved"].get<bool>();

        if (piece.type == PieceType::King)
        {
            if (piece.color == PieceColor::White)
            {
                ++whiteKings;
            }
            else
            {
                ++blackKings;
            }
        }
        parsed.snapshot.pieces.push_back(piece);
    }

    if (whiteKings != 1 || blackKings != 1)
    {
        outError = "Saved board must contain exactly one White King and one Black King.";
        return false;
    }

    if (root.contains("positionCounts"))
    {
        if (!root["positionCounts"].is_object())
        {
            outError = "positionCounts must be a JSON object.";
            return false;
        }
        for (auto it = root["positionCounts"].begin(); it != root["positionCounts"].end(); ++it)
        {
            if (!it.value().is_number_integer() || it.value().get<int>() < 1)
            {
                outError = "Invalid repetition count in positionCounts.";
                return false;
            }
            parsed.snapshot.positionCounts.emplace(it.key(), it.value().get<int>());
        }
    }

    if (!deserializeMoveHistory(root["moveHistory"], parsed.snapshot.moveHistory, outError))
    {
        return false;
    }

    // Double-check full board restorability through Game rules
    Game validationProbe;
    if (!validationProbe.restoreFromSnapshot(parsed.snapshot))
    {
        outError = "Saved board state failed chess rule validation.";
        return false;
    }

    outData = std::move(parsed);
    outError.clear();
    return true;
}

std::string GameSerializer::serializeHistoryRecord(const GameHistoryRecord& record)
{
    json root{
        {"formatVersion", record.formatVersion},
        {"gameId", record.gameId},
        {"completedAt", record.completedAt},
        {"gameMode", gameModeToString(record.gameMode)},
        {"outcome", matchOutcomeToString(record.outcome)},
        {"finalStatus", gameStatusToString(record.finalStatus)},
        {"drawReason", drawReasonToString(record.drawReason)},
        {"whiteScore", record.whiteScore},
        {"blackScore", record.blackScore},
        {"player1Name", (record.gameMode == GameMode::SinglePlayer)
                            ? std::string("Player")
                            : (Player::normalizeName(record.player1Name).empty()
                                   ? std::string("Player 1")
                                   : Player::normalizeName(record.player1Name))},
        {"player2Name", (record.gameMode == GameMode::SinglePlayer)
                            ? std::string("Computer")
                            : (Player::normalizeName(record.player2Name).empty()
                                   ? std::string("Player 2")
                                   : Player::normalizeName(record.player2Name))},
        {"whiteCaptured", serializeCapturedList(record.whiteCaptured)},
        {"blackCaptured", serializeCapturedList(record.blackCaptured)},
        {"totalMoves", record.totalMoves},
        {"moveHistory", serializeMoveHistory(record.moveHistory)}
    };
    if (record.gameMode == GameMode::SinglePlayer)
    {
        root["difficulty"] = difficultyToString(record.difficulty.value_or(Difficulty::Medium));
    }
    return root.dump(2);
}

bool GameSerializer::deserializeHistoryRecord(const std::string& jsonText,
                                            GameHistoryRecord& outRecord,
                                            std::string& outError)
{
    const json root = json::parse(jsonText, nullptr, false);
    if (root.is_discarded() || !root.is_object())
    {
        outError = "Invalid JSON syntax in history record file.";
        return false;
    }

    if (!root.contains("formatVersion") || !root["formatVersion"].is_number_integer())
    {
        outError = "Missing or invalid history formatVersion.";
        return false;
    }

    const int version = root["formatVersion"].get<int>();
    if (version < MIN_SUPPORTED_FORMAT_VERSION || version > CURRENT_FORMAT_VERSION)
    {
        outError = "Incompatible history formatVersion: " + std::to_string(version);
        return false;
    }

    const std::array<const char*, 11> requiredFields = {
        "gameId", "completedAt", "outcome", "finalStatus", "drawReason",
        "whiteScore", "blackScore", "whiteCaptured", "blackCaptured",
        "totalMoves", "moveHistory"
    };
    for (const char* field : requiredFields)
    {
        if (!root.contains(field))
        {
            outError = std::string("Missing required history field: ") + field;
            return false;
        }
    }

    GameHistoryRecord parsed;
    parsed.formatVersion = version;

    if (root.contains("gameMode"))
    {
        if (!root["gameMode"].is_string() ||
            !gameModeFromString(root["gameMode"].get<std::string>(), parsed.gameMode))
        {
            outError = "Invalid gameMode in history record.";
            return false;
        }
    }
    else if (version >= 2)
    {
        outError = "Missing gameMode in formatVersion 2 history record.";
        return false;
    }
    else
    {
        parsed.gameMode = GameMode::Multiplayer;
    }

    if (!root["gameId"].is_string() || !root["completedAt"].is_string())
    {
        outError = "Invalid gameId or completedAt in history record.";
        return false;
    }
    parsed.gameId = root["gameId"].get<std::string>();
    parsed.completedAt = root["completedAt"].get<std::string>();
    if (parsed.gameId.empty() || parsed.completedAt.empty())
    {
        outError = "History record gameId and completedAt cannot be empty.";
        return false;
    }

    if (parsed.gameMode == GameMode::SinglePlayer)
    {
        Difficulty parsedDifficulty{};
        if (!root.contains("difficulty") || !root["difficulty"].is_string() ||
            !difficultyFromString(root["difficulty"].get<std::string>(), parsedDifficulty))
        {
            outError = "Missing or invalid difficulty in Single Player history record.";
            return false;
        }
        parsed.difficulty = parsedDifficulty;
    }
    else
    {
        if (root.contains("difficulty") && !root["difficulty"].is_null())
        {
            Difficulty obsolete{};
            if (!root["difficulty"].is_string() ||
                !difficultyFromString(root["difficulty"].get<std::string>(), obsolete))
            {
                outError = "Invalid obsolete difficulty in history record.";
                return false;
            }
        }
        parsed.difficulty = std::nullopt;
    }

    if (!root["outcome"].is_string() ||
        !matchOutcomeFromString(root["outcome"].get<std::string>(), parsed.outcome) ||
        !root["finalStatus"].is_string() ||
        !gameStatusFromString(root["finalStatus"].get<std::string>(), parsed.finalStatus) ||
        !root["drawReason"].is_string() ||
        !drawReasonFromString(root["drawReason"].get<std::string>(), parsed.drawReason))
    {
        outError = "Invalid enum field in history record.";
        return false;
    }

    if (!root["whiteScore"].is_number_integer() ||
        !root["blackScore"].is_number_integer() ||
        !root["totalMoves"].is_number_integer())
    {
        outError = "Invalid score or move count in history record.";
        return false;
    }

    parsed.whiteScore = root["whiteScore"].get<int>();
    parsed.blackScore = root["blackScore"].get<int>();
    parsed.totalMoves = root["totalMoves"].get<int>();
    if (parsed.whiteScore < 0 || parsed.blackScore < 0 || parsed.totalMoves < 0)
    {
        outError = "Negative numeric value in history record.";
        return false;
    }

    const std::string defaultP1 = (parsed.gameMode == GameMode::SinglePlayer) ? "Player" : "Player 1";
    const std::string defaultP2 = (parsed.gameMode == GameMode::SinglePlayer) ? "Computer" : "Player 2";

    if (root.contains("player1Name") && !root["player1Name"].is_null())
    {
        if (!root["player1Name"].is_string())
        {
            outError = "Invalid player1Name in history record.";
            return false;
        }
        const std::string normalized = Player::normalizeName(root["player1Name"].get<std::string>());
        parsed.player1Name = normalized.empty() ? defaultP1 : normalized;
    }
    else
    {
        parsed.player1Name = defaultP1;
    }

    if (root.contains("player2Name") && !root["player2Name"].is_null())
    {
        if (!root["player2Name"].is_string())
        {
            outError = "Invalid player2Name in history record.";
            return false;
        }
        const std::string normalized = Player::normalizeName(root["player2Name"].get<std::string>());
        parsed.player2Name = normalized.empty() ? defaultP2 : normalized;
    }
    else
    {
        parsed.player2Name = defaultP2;
    }

    if (!deserializeCapturedList(root["whiteCaptured"], parsed.whiteCaptured, outError) ||
        !deserializeCapturedList(root["blackCaptured"], parsed.blackCaptured, outError) ||
        !deserializeMoveHistory(root["moveHistory"], parsed.moveHistory, outError))
    {
        return false;
    }

    outRecord = std::move(parsed);
    outError.clear();
    return true;
}

std::string GameSerializer::pieceTypeToString(PieceType type)
{
    switch (type)
    {
    case PieceType::Pawn:
        return "Pawn";
    case PieceType::Knight:
        return "Knight";
    case PieceType::Bishop:
        return "Bishop";
    case PieceType::Rook:
        return "Rook";
    case PieceType::Queen:
        return "Queen";
    case PieceType::King:
        return "King";
    }
    return "Pawn";
}

bool GameSerializer::pieceTypeFromString(const std::string& text, PieceType& outType)
{
    if (text == "Pawn") { outType = PieceType::Pawn; return true; }
    if (text == "Knight") { outType = PieceType::Knight; return true; }
    if (text == "Bishop") { outType = PieceType::Bishop; return true; }
    if (text == "Rook") { outType = PieceType::Rook; return true; }
    if (text == "Queen") { outType = PieceType::Queen; return true; }
    if (text == "King") { outType = PieceType::King; return true; }
    return false;
}

std::string GameSerializer::pieceColorToString(PieceColor color)
{
    return (color == PieceColor::White) ? "White" : "Black";
}

bool GameSerializer::pieceColorFromString(const std::string& text, PieceColor& outColor)
{
    if (text == "White") { outColor = PieceColor::White; return true; }
    if (text == "Black") { outColor = PieceColor::Black; return true; }
    return false;
}

std::string GameSerializer::gameModeToString(GameMode mode)
{
    return (mode == GameMode::SinglePlayer) ? "SinglePlayer" : "Multiplayer";
}

bool GameSerializer::gameModeFromString(const std::string& text, GameMode& outMode)
{
    if (text == "SinglePlayer") { outMode = GameMode::SinglePlayer; return true; }
    if (text == "Multiplayer") { outMode = GameMode::Multiplayer; return true; }
    return false;
}

std::string GameSerializer::difficultyToString(Difficulty difficulty)
{
    switch (difficulty)
    {
    case Difficulty::Easy:
        return "Easy";
    case Difficulty::Medium:
        return "Medium";
    case Difficulty::Expert:
        return "Expert";
    }
    return "Medium";
}

bool GameSerializer::difficultyFromString(const std::string& text, Difficulty& outDifficulty)
{
    if (text == "Easy") { outDifficulty = Difficulty::Easy; return true; }
    if (text == "Medium") { outDifficulty = Difficulty::Medium; return true; }
    if (text == "Expert") { outDifficulty = Difficulty::Expert; return true; }
    return false;
}

std::string GameSerializer::gameStatusToString(GameStatus status)
{
    switch (status)
    {
    case GameStatus::InProgress:
        return "InProgress";
    case GameStatus::Check:
        return "Check";
    case GameStatus::Checkmate:
        return "Checkmate";
    case GameStatus::Stalemate:
        return "Stalemate";
    case GameStatus::Draw:
        return "Draw";
    }
    return "InProgress";
}

bool GameSerializer::gameStatusFromString(const std::string& text, GameStatus& outStatus)
{
    if (text == "InProgress") { outStatus = GameStatus::InProgress; return true; }
    if (text == "Check") { outStatus = GameStatus::Check; return true; }
    if (text == "Checkmate") { outStatus = GameStatus::Checkmate; return true; }
    if (text == "Stalemate") { outStatus = GameStatus::Stalemate; return true; }
    if (text == "Draw") { outStatus = GameStatus::Draw; return true; }
    return false;
}

std::string GameSerializer::gameStateToString(GameState state)
{
    switch (state)
    {
    case GameState::MainMenu:
        return "MainMenu";
    case GameState::Playing:
        return "Playing";
    case GameState::PromotionPending:
        return "PromotionPending";
    case GameState::GameOver:
        return "GameOver";
    }
    return "Playing";
}

bool GameSerializer::gameStateFromString(const std::string& text, GameState& outState)
{
    if (text == "MainMenu") { outState = GameState::MainMenu; return true; }
    if (text == "Playing") { outState = GameState::Playing; return true; }
    if (text == "PromotionPending") { outState = GameState::PromotionPending; return true; }
    if (text == "GameOver") { outState = GameState::GameOver; return true; }
    return false;
}

std::string GameSerializer::drawReasonToString(DrawReason reason)
{
    switch (reason)
    {
    case DrawReason::None:
        return "None";
    case DrawReason::Stalemate:
        return "Stalemate";
    case DrawReason::DeadPosition:
        return "DeadPosition";
    case DrawReason::ThreefoldRepetition:
        return "ThreefoldRepetition";
    case DrawReason::FivefoldRepetition:
        return "FivefoldRepetition";
    case DrawReason::FiftyMoveRule:
        return "FiftyMoveRule";
    case DrawReason::SeventyFiveMoveRule:
        return "SeventyFiveMoveRule";
    }
    return "None";
}

bool GameSerializer::drawReasonFromString(const std::string& text, DrawReason& outReason)
{
    if (text == "None") { outReason = DrawReason::None; return true; }
    if (text == "Stalemate") { outReason = DrawReason::Stalemate; return true; }
    if (text == "DeadPosition") { outReason = DrawReason::DeadPosition; return true; }
    if (text == "ThreefoldRepetition") { outReason = DrawReason::ThreefoldRepetition; return true; }
    if (text == "FivefoldRepetition") { outReason = DrawReason::FivefoldRepetition; return true; }
    if (text == "FiftyMoveRule") { outReason = DrawReason::FiftyMoveRule; return true; }
    if (text == "SeventyFiveMoveRule") { outReason = DrawReason::SeventyFiveMoveRule; return true; }
    return false;
}

std::string GameSerializer::matchOutcomeToString(MatchOutcome outcome)
{
    switch (outcome)
    {
    case MatchOutcome::WhiteWins:
        return "WhiteWins";
    case MatchOutcome::BlackWins:
        return "BlackWins";
    case MatchOutcome::Draw:
        return "Draw";
    }
    return "Draw";
}

bool GameSerializer::matchOutcomeFromString(const std::string& text, MatchOutcome& outOutcome)
{
    if (text == "WhiteWins") { outOutcome = MatchOutcome::WhiteWins; return true; }
    if (text == "BlackWins") { outOutcome = MatchOutcome::BlackWins; return true; }
    if (text == "Draw") { outOutcome = MatchOutcome::Draw; return true; }
    return false;
}

} // namespace chess::storage
