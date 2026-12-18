#pragma once

#include "ai/ChessAI.hpp"
#include "engine/Board.hpp"
#include "engine/ChessTypes.hpp"
#include "engine/Move.hpp"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <thread>

namespace chess::ai
{

struct ComputerMoveDelivery
{
    std::uint64_t searchToken = 0;
    AISearchResult result;
};

// Runs asynchronous AI searches on a dedicated worker thread using immutable Board snapshots
class ComputerPlayer
{
public:
    ComputerPlayer() = default;
    explicit ComputerPlayer(AISearchConfig config);
    ~ComputerPlayer();

    ComputerPlayer(const ComputerPlayer&) = delete;
    ComputerPlayer& operator=(const ComputerPlayer&) = delete;
    ComputerPlayer(ComputerPlayer&&) = delete;
    ComputerPlayer& operator=(ComputerPlayer&&) = delete;

    void startSearch(const Board& boardSnapshot,
                     PieceColor aiColor,
                     Difficulty difficulty,
                     std::uint64_t searchToken);
    void cancelAndJoin();

    bool isThinking() const;
    std::optional<Move> consumeReadyMove(std::uint64_t expectedToken);

private:
    ChessAI m_ai;
    std::thread m_workerThread;
    std::atomic<bool> m_cancelRequested{false};
    std::atomic<bool> m_isThinking{false};

    mutable std::mutex m_resultMutex;
    std::optional<ComputerMoveDelivery> m_pendingDelivery;
};

} // namespace chess::ai
