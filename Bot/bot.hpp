#pragma once

#include <vector>
#include "../Board/board.hpp"

enum class BotLevel {
    Easy,
    Medium,
    Hard,
    Adaptive
};

struct MoveCandidate {
    BoardPoint move;     // {-1, -1} represents PASS
    float winRate;       // Estimated win probability [0.0, 1.0] for botColor
    float avgScoreDiff;  // Average Chinese Area score margin (bot - opponent)
    int visits;          // MCTS simulation visits
    int heuristicScore;  // Fast tactical score

    bool isPass() const {
        return move.r == -1 && move.c == -1;
    }
};

class GoBot {
public:
    // Evaluates current board position using Chinese Area Scoring (botTotal - oppTotal)
    static float evaluatePosition(const Board& board, Stone botColor);

    // Fast tactical 1-ply move score for a candidate intersection (or {-1, -1} for Pass)
    static int evaluateHeuristicMove(const Board& board, BoardPoint p, Stone botColor);

    // Runs MCTS with Chinese Area Scoring and returns all legal candidates sorted best-first
    static std::vector<MoveCandidate> scoreMoves(const Board& board, Stone botColor,
                                                 int maxIterations = 800, int timeLimitMs = 250);

    // Picks a move (or {-1, -1} for Pass) according to difficulty or Adaptive DDA
    static BoardPoint chooseMove(const Board& board, Stone botColor, BotLevel level);
};
