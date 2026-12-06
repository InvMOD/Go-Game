#include "bot.hpp"
#include "fastboard.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace {

constexpr int N = FastBoard::N;
constexpr int CELLS = FastBoard::CELLS;
constexpr int PASS_IDX = FastBoard::PASS_IDX;

struct MCTSNode {
    int moveIdx;
    int parent;
    int firstChild = -1;
    int nextSibling = -1;
    int untriedStart = 0;
    int untriedEnd = 0;
    int playerJustMoved;
    int visits = 0;
    double totalWins = 0.0;
    double totalScoreDiff = 0.0;
    float priorBias = 0.0f;
};

void populateUntriedMoves(const FastBoard& fb, std::vector<int>& movePool, int& outStart, int& outEnd, bool includePass, FastRng& rng) {
    outStart = static_cast<int>(movePool.size());
    for (int k = 0; k < fb.emptyCount; ++k) {
        int idx = fb.empties[k];
        if (idx == fb.koIdx || fb.isOwnEye(idx, fb.turn)) continue;

        // Fast legality check without full board copy when possible
        FastBoard probe = fb;
        if (probe.tryPlay(idx)) {
            movePool.push_back(idx);
        }
    }
    if (includePass || static_cast<int>(movePool.size()) == outStart) {
        movePool.push_back(PASS_IDX);
    }
    outEnd = static_cast<int>(movePool.size());

    // Fisher-Yates shuffle on this node's slice
    for (int i = outEnd - 1; i > outStart; --i) {
        int j = outStart + static_cast<int>(rng.nextU32(static_cast<uint32_t>(i - outStart + 1)));
        std::swap(movePool[i], movePool[j]);
    }
}

} // namespace

float GoBot::evaluatePosition(const Board& board, Stone botColor) {
    BoardScore score = board.calculateScore();
    if (botColor == Stone::Black) {
        return score.blackTotal - score.whiteTotal;
    }
    return score.whiteTotal - score.blackTotal;
}

int GoBot::evaluateHeuristicMove(const Board& board, BoardPoint p, Stone botColor) {
    if (p.r == -1 && p.c == -1) return -5;
    if (!board.init(p.r, p.c)) return -10000;

    FastBoard fb;
    fb.fromBoard(board);
    int myColor = (botColor == Stone::Black) ? 1 : 2;
    return fb.heuristicMoveScore(p.r * N + p.c, myColor);
}

std::vector<MoveCandidate> GoBot::scoreMoves(const Board& board, Stone botColor,
                                             int maxIterations, int timeLimitMs) {
    std::vector<MoveCandidate> results;
    if (board.isGameOver()) return results;

    int botInt = (botColor == Stone::Black) ? 1 : 2;
    FastBoard rootFb;
    rootFb.fromBoard(board);
    rootFb.turn = botInt;

    int stoneCount = rootFb.countStones();
    bool allowPassAtRoot = (stoneCount >= 16) || (board.consecutivePasses > 0);

    // Superko-verified legal root moves using FastBoard's incremental XOR hash (no Board copy!)
    std::vector<int> movePool;
    movePool.reserve(static_cast<size_t>(maxIterations) * 20);
    std::vector<int> rootMoves;
    std::vector<int> rootHeuristics(CELLS, 0);

    for (int k = 0; k < rootFb.emptyCount; ++k) {
        int idx = rootFb.empties[k];
        if (rootFb.isOwnEye(idx, botInt)) continue;

        FastBoard probe = rootFb;
        if (!probe.tryPlay(idx)) continue;
        if (board.isSuperko(probe.hash)) continue;

        rootMoves.push_back(idx);
        rootHeuristics[idx] = rootFb.heuristicMoveScore(idx, botInt);
    }

    if (allowPassAtRoot || rootMoves.empty()) {
        rootMoves.push_back(PASS_IDX);
    }

    // Best heuristic moves at back of slice so they expand first
    std::sort(rootMoves.begin(), rootMoves.end(), [&](int a, int b) {
        int ha = (a == PASS_IDX) ? -10 : rootHeuristics[a];
        int hb = (b == PASS_IDX) ? -10 : rootHeuristics[b];
        return ha < hb;
    });

    std::vector<MCTSNode> nodes;
    nodes.reserve(static_cast<size_t>(maxIterations) + 128);

    MCTSNode root;
    root.moveIdx = -2;
    root.parent = -1;
    root.playerJustMoved = 3 - botInt;
    root.untriedStart = 0;
    movePool.insert(movePool.end(), rootMoves.begin(), rootMoves.end());
    root.untriedEnd = static_cast<int>(movePool.size());
    nodes.push_back(root);

    FastRng rng(static_cast<uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count()));

    auto startTime = std::chrono::steady_clock::now();
    const double explorationC = 0.70;

    for (int iter = 0; iter < maxIterations; ++iter) {
        if ((iter & 63) == 0 && timeLimitMs > 0) {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - startTime).count();
            if (elapsed >= timeLimitMs) break;
        }

        int nodeIdx = 0;
        FastBoard simFb = rootFb;

        // 1. Selection
        while (nodes[nodeIdx].untriedStart == nodes[nodeIdx].untriedEnd && nodes[nodeIdx].firstChild != -1) {
            double logParentVisits = std::log(static_cast<double>(std::max(1, nodes[nodeIdx].visits)));
            int bestChild = nodes[nodeIdx].firstChild;
            double bestUct = -1e18;

            for (int cIdx = nodes[nodeIdx].firstChild; cIdx != -1; cIdx = nodes[cIdx].nextSibling) {
                const MCTSNode& child = nodes[cIdx];
                double winRate = child.totalWins / static_cast<double>(std::max(1, child.visits));
                double explore = explorationC * std::sqrt(logParentVisits / static_cast<double>(std::max(1, child.visits)));
                double prior = static_cast<double>(child.priorBias) / static_cast<double>(child.visits + 3);
                double uct = winRate + explore + prior;
                if (uct > bestUct) {
                    bestUct = uct;
                    bestChild = cIdx;
                }
            }

            nodeIdx = bestChild;
            simFb.tryPlay(nodes[nodeIdx].moveIdx);
        }

        // 2. Expansion
        if (nodes[nodeIdx].untriedStart < nodes[nodeIdx].untriedEnd && simFb.consecutivePasses < 2) {
            int moveIdx = movePool[--nodes[nodeIdx].untriedEnd];

            int mover = simFb.turn;
            int hScore = (nodeIdx == 0 && moveIdx >= 0) ? rootHeuristics[moveIdx]
                                                        : simFb.heuristicMoveScore(moveIdx, mover);
            simFb.tryPlay(moveIdx);

            MCTSNode child;
            child.moveIdx = moveIdx;
            child.parent = nodeIdx;
            child.playerJustMoved = mover;
            child.priorBias = std::clamp(static_cast<float>(hScore) / 60.0f, -1.5f, 3.0f);

            if (simFb.consecutivePasses < 2) {
                populateUntriedMoves(simFb, movePool, child.untriedStart, child.untriedEnd,
                                     simFb.countStones() >= 20 || simFb.consecutivePasses > 0, rng);
            }

            int childIdx = static_cast<int>(nodes.size());
            child.nextSibling = nodes[nodeIdx].firstChild;
            nodes[nodeIdx].firstChild = childIdx;
            nodes.push_back(child);
            nodeIdx = childIdx;
        }

        // 3. Simulation (Playout)
        float blackMinusWhite = simFb.playout(rng, nodes[nodeIdx].moveIdx);
        int winner = (blackMinusWhite > 0.0f) ? 1 : 2;
        float botMargin = (botInt == 1) ? blackMinusWhite : -blackMinusWhite;

        // 4. Backpropagation
        int curr = nodeIdx;
        while (curr != -1) {
            nodes[curr].visits++;
            if (nodes[curr].playerJustMoved == winner) {
                nodes[curr].totalWins += 1.0;
            }
            nodes[curr].totalScoreDiff += static_cast<double>(botMargin);
            curr = nodes[curr].parent;
        }
    }

    for (int cIdx = nodes[0].firstChild; cIdx != -1; cIdx = nodes[cIdx].nextSibling) {
        const MCTSNode& child = nodes[cIdx];
        if (child.visits == 0) continue;

        MoveCandidate cand;
        if (child.moveIdx == PASS_IDX) {
            cand.move = {-1, -1};
            cand.heuristicScore = -5;
        } else {
            cand.move = {child.moveIdx / N, child.moveIdx % N};
            cand.heuristicScore = rootHeuristics[child.moveIdx];
        }
        cand.visits = child.visits;
        cand.winRate = static_cast<float>(child.totalWins / static_cast<double>(child.visits));
        cand.avgScoreDiff = static_cast<float>(child.totalScoreDiff / static_cast<double>(child.visits));
        results.push_back(cand);
    }

    std::sort(results.begin(), results.end(), [](const MoveCandidate& a, const MoveCandidate& b) {
        float lcbA = a.winRate - 0.6f / std::sqrt(static_cast<float>(std::max(1, a.visits)));
        float lcbB = b.winRate - 0.6f / std::sqrt(static_cast<float>(std::max(1, b.visits)));
        if (std::abs(lcbA - lcbB) > 0.005f) {
            return lcbA > lcbB;
        }
        if (a.visits != b.visits) {
            return a.visits > b.visits;
        }
        return a.heuristicScore > b.heuristicScore;
    });

    return results;
}

BoardPoint GoBot::chooseMove(const Board& board, Stone botColor, BotLevel level) {
    if (board.isGameOver()) return {-1, -1};

    int iterations = 800;
    int timeMs = 250;
    switch (level) {
        case BotLevel::Easy:
            iterations = 80;
            timeMs = 60;
            break;
        case BotLevel::Medium:
            iterations = 350;
            timeMs = 150;
            break;
        case BotLevel::Hard:
            iterations = 1200;
            timeMs = 300;
            break;
        case BotLevel::Adaptive:
            iterations = 900;
            timeMs = 250;
            break;
    }

    std::vector<MoveCandidate> candidates = scoreMoves(board, botColor, iterations, timeMs);
    if (candidates.empty()) return {-1, -1};
    if (candidates.size() == 1) return candidates[0].move;

    FastRng rng(static_cast<uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count()));

    if (level == BotLevel::Hard) {
        return candidates[0].move;
    }

    if (level == BotLevel::Medium) {
        if (candidates[0].isPass()) return {-1, -1};
        std::vector<MoveCandidate> pool;
        for (const auto& c : candidates) {
            if (!c.isPass() && pool.size() < 3) {
                pool.push_back(c);
            }
        }
        if (pool.empty()) return candidates[0].move;
        return pool[rng.nextU32(static_cast<uint32_t>(pool.size()))].move;
    }

    if (level == BotLevel::Easy) {
        if (candidates[0].isPass()) return {-1, -1};
        std::vector<MoveCandidate> pool;
        for (const auto& c : candidates) {
            if (!c.isPass() && c.heuristicScore > -200) {
                pool.push_back(c);
            }
        }
        if (pool.empty()) return candidates[0].move;
        size_t startIdx = pool.size() > 6 ? 2 : 0;
        size_t endIdx = std::min(pool.size(), static_cast<size_t>(8));
        size_t pick = startIdx + rng.nextU32(static_cast<uint32_t>(endIdx - startIdx));
        return pool[pick].move;
    }

    // Adaptive (Dynamic Difficulty Adjustment)
    float bestWin = candidates[0].winRate;
    if (bestWin < 0.48f || candidates[0].isPass()) {
        return candidates[0].move;
    }

    if (bestWin <= 0.62f) {
        std::vector<MoveCandidate> pool;
        for (const auto& c : candidates) {
            if (!c.isPass() && (bestWin - c.winRate) <= 0.06f && pool.size() < 2) {
                pool.push_back(c);
            }
        }
        return pool.empty() ? candidates[0].move : pool[rng.nextU32(static_cast<uint32_t>(pool.size()))].move;
    }

    const MoveCandidate* bestBalanced = &candidates[0];
    float bestDist = 10.0f;
    for (const auto& c : candidates) {
        if (c.isPass() || c.winRate < 0.25f || c.heuristicScore <= -200) continue;
        float dist = std::abs(c.winRate - 0.50f);
        if (dist < bestDist) {
            bestDist = dist;
            bestBalanced = &c;
        }
    }
    return bestBalanced->move;
}
