#include "ai/ComputerPlayer.hpp"

namespace chess::ai
{

ComputerPlayer::ComputerPlayer(AISearchConfig config)
    : m_ai(config)
{
}

ComputerPlayer::~ComputerPlayer()
{
    cancelAndJoin();
}

void ComputerPlayer::startSearch(const Board& boardSnapshot,
                                 PieceColor aiColor,
                                 Difficulty difficulty,
                                 std::uint64_t searchToken)
{
    cancelAndJoin();

    m_cancelRequested.store(false, std::memory_order_release);
    m_isThinking.store(true, std::memory_order_release);

    // Deep-copy Board on caller thread so background thread never reads live game memory
    Board isolatedSnapshot(boardSnapshot);

    m_workerThread = std::thread(
        [this, snapshot = std::move(isolatedSnapshot), aiColor, difficulty, searchToken]()
        {
            const AISearchResult searchResult =
                m_ai.findBestMove(snapshot, aiColor, difficulty, &m_cancelRequested);

            if (!m_cancelRequested.load(std::memory_order_acquire) &&
                searchResult.valid && !searchResult.cancelled)
            {
                std::lock_guard<std::mutex> lock(m_resultMutex);
                m_pendingDelivery = ComputerMoveDelivery{searchToken, searchResult};
            }

            m_isThinking.store(false, std::memory_order_release);
        });
}

void ComputerPlayer::cancelAndJoin()
{
    m_cancelRequested.store(true, std::memory_order_release);
    if (m_workerThread.joinable())
    {
        m_workerThread.join();
    }
    m_isThinking.store(false, std::memory_order_release);

    std::lock_guard<std::mutex> lock(m_resultMutex);
    m_pendingDelivery.reset();
}

bool ComputerPlayer::isThinking() const
{
    return m_isThinking.load(std::memory_order_acquire);
}

std::optional<Move> ComputerPlayer::consumeReadyMove(std::uint64_t expectedToken)
{
    std::lock_guard<std::mutex> lock(m_resultMutex);
    if (!m_pendingDelivery.has_value())
    {
        return std::nullopt;
    }

    ComputerMoveDelivery delivery = *m_pendingDelivery;
    m_pendingDelivery.reset();

    // Discard results calculated for an obsolete game generation (restart/load/menu)
    if (delivery.searchToken != expectedToken || !delivery.result.valid)
    {
        return std::nullopt;
    }

    return delivery.result.move;
}

} // namespace chess::ai
