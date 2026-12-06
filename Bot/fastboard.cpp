#include "fastboard.hpp"
#include <algorithm>
#include <cstring>

namespace {

bool tablesInitialized = false;
const int numCELLS = FastBoard::CELLS;

uint64_t zobristFlat[numCELLS][3];
Bitboard81 neighborBB[numCELLS];
uint8_t neighborCount[numCELLS];
int8_t neighbors[numCELLS][4];
uint8_t diagCount[numCELLS];
int8_t diags[numCELLS][4];

} // namespace

// prepare for fastboard
void FastBoard::initTables() {
    if (tablesInitialized) return;
    Board::initZobrist();

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};
    const int ddr[4] = {-1, -1, 1, 1};
    const int ddc[4] = {-1, 1, -1, 1};

    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            int idx = r * N + c;
            zobristFlat[idx][0] = 0;
            zobristFlat[idx][1] = Board::getZobristKey(r, c, Stone::Black);
            zobristFlat[idx][2] = Board::getZobristKey(r, c, Stone::White);

            neighborBB[idx] = Bitboard81{};
            neighborCount[idx] = 0;
            for (int d = 0; d < 4; ++d) {
                int nr = r + dr[d];
                int nc = c + dc[d];
                if (nr >= 0 && nr < N && nc >= 0 && nc < N) {
                    int nIdx = nr * N + nc;
                    neighbors[idx][neighborCount[idx]++] = static_cast<int8_t>(nIdx);
                    neighborBB[idx].set(nIdx);
                }
            }

            diagCount[idx] = 0;
            for (int d = 0; d < 4; ++d) {
                int nr = r + ddr[d];
                int nc = c + ddc[d];
                if (nr >= 0 && nr < N && nc >= 0 && nc < N) {
                    diags[idx][diagCount[idx]++] = static_cast<int8_t>(nr * N + nc);
                }
            }
        }
    }

    tablesInitialized = true;
}

// change normal board to fastboard
void FastBoard::fromBoard(const Board& board) {
    initTables();

    std::memset(chainHead, -1, sizeof(chainHead));
    std::memset(chainNext, -1, sizeof(chainNext));
    std::memset(chainSize, 0, sizeof(chainSize));
    std::fill(chainLibs, chainLibs + CELLS, Bitboard81{});
    std::memset(emptyPos, -1, sizeof(emptyPos));

    emptyBB = Bitboard81{};
    emptyCount = 0;
    hash = 0;

    for (int r = 0; r < N; ++r) {
        for (int c = 0; c < N; ++c) {
            int idx = r * N + c;
            uint8_t st = static_cast<uint8_t>(board.grid[r][c]);
            grid[idx] = st;
            if (st == 0) {
                emptyBB.set(idx);
                emptyPos[idx] = static_cast<int8_t>(emptyCount);
                empties[emptyCount++] = static_cast<int8_t>(idx);
            } else {
                hash ^= zobristFlat[idx][st];
            }
        }
    }

    // build chains and get all liberties
    int queue[CELLS];
    for (int i = 0; i < CELLS; ++i) {
        if (grid[i] == 0 || chainHead[i] != -1) continue;

        uint8_t color = grid[i];
        int head = 0;
        int tail = 0;
        queue[tail++] = i;
        chainHead[i] = static_cast<int8_t>(i);
        int prev = i;
        uint8_t sz = 0;
        Bitboard81 libs;

        while (head < tail) {
            int curr = queue[head++];
            sz++;
            libs |= (neighborBB[curr] & emptyBB);

            if (curr != i) {
                chainNext[prev] = static_cast<int8_t>(curr);
                prev = curr;
            }

            for (int d = 0; d < neighborCount[curr]; ++d) {
                int n = neighbors[curr][d];
                if (grid[n] == color && chainHead[n] == -1) {
                    chainHead[n] = static_cast<int8_t>(i);
                    queue[tail++] = n;
                }
            }
        }

        chainNext[prev] = static_cast<int8_t>(i);
        chainSize[i] = sz;
        chainLibs[i] = libs;
    }

    turn = board.currentTurn;
    koIdx = -1;
    consecutivePasses = board.consecutivePasses;
    komi = board.komi;
}

int FastBoard::countStones() const {
    return CELLS - emptyCount;
}

// check if it is a good eye or just a stupid one
bool FastBoard::isOwnEye(int idx, int color) const {
    if (grid[idx] != 0) return false;

    for (int d = 0; d < neighborCount[idx]; ++d) {
        if (grid[neighbors[idx][d]] != color) return false;
    }

    int oppColor = 3 - color;
    int enemyDiags = 0;
    for (int d = 0; d < diagCount[idx]; ++d) {
        if (grid[diags[idx][d]] == oppColor) {
            enemyDiags++;
        }
    }

    if (diagCount[idx] == 4) return enemyDiags <= 1;
    return enemyDiags == 0;
}

bool FastBoard::tryPlay(int idx) {
    if (idx == PASS_IDX) {
        consecutivePasses++;
        koIdx = -1;
        turn = 3 - turn;
        return true;
    }

    if (idx < 0 || idx >= CELLS || grid[idx] != 0 || idx == koIdx) {
        return false;
    }

    int myColor = turn;
    int oppColor = 3 - turn;

    // check suicide (opp -> will they die, me -> will we survive)
    if ((neighborBB[idx] & emptyBB).empty()) {
        bool legal = false;
        for (int d = 0; d < neighborCount[idx]; ++d) {
            int n = neighbors[idx][d];
            int libs = chainLibs[chainHead[n]].popcount();
            if (grid[n] == oppColor) {
                if (libs == 1) {
                    legal = true;
                    break;
                }
            } else {
                if (libs >= 2) {
                    legal = true;
                    break;
                }
            }
        }
        if (!legal) return false;
    }

    // place stone
    emptyBB.clear(idx);
    int pos = emptyPos[idx];
    int8_t lastEmpty = empties[--emptyCount];
    empties[pos] = lastEmpty;
    emptyPos[lastEmpty] = static_cast<int8_t>(pos);
    emptyPos[idx] = -1;

    grid[idx] = static_cast<uint8_t>(myColor);
    hash ^= zobristFlat[idx][myColor];

    chainHead[idx] = static_cast<int8_t>(idx);
    chainNext[idx] = static_cast<int8_t>(idx);
    chainSize[idx] = 1;
    chainLibs[idx] = neighborBB[idx] & emptyBB;

    // remove libs idx from neighbor
    for (int d = 0; d < neighborCount[idx]; ++d) {
        int n = neighbors[idx][d];
        if (grid[n] != 0) {
            chainLibs[chainHead[n]].clear(idx);
        }
    }

    // capture
    int capturedCount = 0;
    int lastCapturedIdx = -1;
    for (int d = 0; d < neighborCount[idx]; ++d) {
        int n = neighbors[idx][d];
        if (grid[n] == oppColor) {
            int oppRoot = chainHead[n];
            if (chainLibs[oppRoot].empty()) {
                int cur = oppRoot;
                do {
                    grid[cur] = 0;
                    hash ^= zobristFlat[cur][oppColor];
                    emptyBB.set(cur);
                    emptyPos[cur] = static_cast<int8_t>(emptyCount);
                    empties[emptyCount++] = static_cast<int8_t>(cur);
                    capturedCount++;
                    lastCapturedIdx = cur;
                    cur = chainNext[cur];
                } while (cur != oppRoot);

                cur = oppRoot;
                do {
                    for (int k = 0; k < neighborCount[cur]; ++k) {
                        int adj = neighbors[cur][k];
                        if (grid[adj] != 0) {
                            chainLibs[chainHead[adj]].set(cur);
                        }
                    }
                    int nxt = chainNext[cur];
                    chainHead[cur] = -1;
                    chainNext[cur] = -1;
                    cur = nxt;
                } while (cur != oppRoot);

                chainSize[oppRoot] = 0;
                chainLibs[oppRoot] = Bitboard81{};
            }
        }
    }

    // merge
    int myRoot = chainHead[idx];
    for (int d = 0; d < neighborCount[idx]; ++d) {
        int n = neighbors[idx][d];
        if (grid[n] == myColor) {
            int otherRoot = chainHead[n];
            if (otherRoot == myRoot) continue;

            int keepRoot = myRoot;
            int dropRoot = otherRoot;
            if (chainSize[keepRoot] < chainSize[dropRoot]) {
                keepRoot = otherRoot;
                dropRoot = myRoot;
            }

            int cur = dropRoot;
            do {
                chainHead[cur] = static_cast<int8_t>(keepRoot);
                cur = chainNext[cur];
            } while (cur != dropRoot);

            std::swap(chainNext[keepRoot], chainNext[dropRoot]);
            chainSize[keepRoot] += chainSize[dropRoot];
            chainLibs[keepRoot] |= chainLibs[dropRoot];
            chainSize[dropRoot] = 0;
            chainLibs[dropRoot] = Bitboard81{};
            myRoot = keepRoot;
        }
    }

    if (capturedCount == 1 && chainSize[myRoot] == 1 && chainLibs[myRoot].popcount() == 1) {
        koIdx = lastCapturedIdx;
    } else {
        koIdx = -1;
    }

    consecutivePasses = 0;
    turn = oppColor;
    return true;
}

float FastBoard::scoreChineseDiff() const {
    int blackScore = 0;
    int whiteScore = 0;
    uint8_t visited[CELLS] = {0};
    int queue[CELLS];

    for (int i = 0; i < CELLS; ++i) {
        if (grid[i] == 1) {
            blackScore++;
        } else if (grid[i] == 2) {
            whiteScore++;
        } else if (!visited[i]) {
            int head = 0;
            int tail = 0;
            queue[tail++] = i;
            visited[i] = 1;

            bool touchesBlack = false;
            bool touchesWhite = false;
            int regionSize = 0;

            while (head < tail) {
                int curr = queue[head++];
                regionSize++;
                for (int d = 0; d < neighborCount[curr]; ++d) {
                    int nIdx = neighbors[curr][d];
                    if (grid[nIdx] == 1) {
                        touchesBlack = true;
                    } else if (grid[nIdx] == 2) {
                        touchesWhite = true;
                    } else if (!visited[nIdx]) {
                        visited[nIdx] = 1;
                        queue[tail++] = nIdx;
                    }
                }
            }

            if (touchesBlack && !touchesWhite) {
                blackScore += regionSize;
            } else if (touchesWhite && !touchesBlack) {
                whiteScore += regionSize;
            }
        }
    }

    return static_cast<float>(blackScore) - (static_cast<float>(whiteScore) + komi);
}

int FastBoard::heuristicMoveScore(int idx, int myColor) const {
    if (idx == PASS_IDX) return -5;
    if (idx < 0 || idx >= CELLS || grid[idx] != 0 || idx == koIdx) return -10000;
    if (isOwnEye(idx, myColor)) return -500;

    int r = idx / N;
    int c = idx % N;
    int oppColor = 3 - myColor;

    int score = 0;
    if (r == 4 && c == 4) {
        score += 14;
    } else if ((r == 2 || r == 6) && (c == 2 || c == 6)) {
        score += 16;
    } else if (r >= 2 && r <= 6 && c >= 2 && c <= 6) {
        score += 10;
    } else if (r == 1 || r == N - 2 || c == 1 || c == N - 2) {
        score += 4;
    } else if ((r == 0 || r == N - 1) && (c == 0 || c == N - 1)) {
        score -= 12;
    } else {
        score -= 4;
    }

    int saveBonus = 0;
    for (int d = 0; d < neighborCount[idx]; ++d) {
        int n = neighbors[idx][d];
        if (grid[n] == myColor) {
            int root = chainHead[n];
            if (chainLibs[root].popcount() == 1) {
                saveBonus = std::max(saveBonus, 85 * static_cast<int>(chainSize[root]));
            }
        }
    }

    FastBoard sim = *this;
    sim.turn = myColor;
    int stonesBefore = countStones();
    if (!sim.tryPlay(idx)) {
        return -10000;
    }

    int captured = (stonesBefore + 1) - sim.countStones();
    score += captured * 120;

    int myRoot = sim.chainHead[idx];
    int myLen = sim.chainSize[myRoot];
    int myLibs = sim.chainLibs[myRoot].popcount();

    if (myLibs == 1 && captured == 0) {
        score -= 120 * myLen;
    } else if (myLibs >= 2) {
        score += saveBonus;
        score += std::min(myLibs, 4) * 3;
    }

    for (int d = 0; d < neighborCount[idx]; ++d) {
        int n = neighbors[idx][d];
        if (sim.grid[n] == oppColor) {
            int oppRoot = sim.chainHead[n];
            if (sim.chainLibs[oppRoot].popcount() == 1) {
                score += 45 * static_cast<int>(sim.chainSize[oppRoot]);
            }
        }
    }

    return score;
}

float FastBoard::playout(FastRng& rng, int lastMoveIdx) {
    int steps = 0;
    int lastIdx = lastMoveIdx;
    const int maxSteps = CELLS * 2;

    while (consecutivePasses < 2 && steps < maxSteps) {
        bool moved = false;

        // O(1) Atari tactical playout policy using bitboard liberties (~75% chance)
        if (lastIdx >= 0 && grid[lastIdx] != 0 && (rng.next() & 3ULL) != 0) {
            int oppRoot = chainHead[lastIdx];
            if (chainLibs[oppRoot].popcount() == 1) {
                int libSpot = chainLibs[oppRoot].firstBit();
                if (!isOwnEye(libSpot, turn) && tryPlay(libSpot)) {
                    lastIdx = libSpot;
                    moved = true;
                }
            }

            if (!moved) {
                for (int d = 0; d < neighborCount[lastIdx]; ++d) {
                    int n = neighbors[lastIdx][d];
                    if (grid[n] == turn) {
                        int myRoot = chainHead[n];
                        if (chainLibs[myRoot].popcount() == 1) {
                            int libSpot = chainLibs[myRoot].firstBit();
                            if (!isOwnEye(libSpot, turn) && tryPlay(libSpot)) {
                                lastIdx = libSpot;
                                moved = true;
                                break;
                            }
                        }
                    }
                }
            }
        }

        // O(1) random empty selection from incremental empties[] array
        if (!moved && emptyCount > 0) {
            int start = static_cast<int>(rng.nextU32(static_cast<uint32_t>(emptyCount)));
            for (int k = 0; k < emptyCount; ++k) {
                int idx = empties[(start + k) % emptyCount];
                if (!isOwnEye(idx, turn) && tryPlay(idx)) {
                    lastIdx = idx;
                    moved = true;
                    break;
                }
            }
        }

        if (!moved) {
            tryPlay(PASS_IDX);
            lastIdx = PASS_IDX;
        }
        steps++;
    }

    return scoreChineseDiff();
}
