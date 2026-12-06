#pragma once

#include <cstdint>
#include "../Board/board.hpp"

struct FastRng {
    uint64_t state;

    explicit FastRng(uint64_t seed = 0x9E3779B97F4A7C15ULL)
        : state(seed ? seed : 0x9E3779B97F4A7C15ULL) {}

    inline uint64_t next() {
        uint64_t x = state;
        x ^= x >> 12;
        x ^= x << 25;
        x ^= x >> 27;
        state = x;
        return x * 0x2545F4914F6CDD1DULL;
    }

    inline uint32_t nextU32(uint32_t bound) {
        return static_cast<uint32_t>(next() % bound);
    }
};

struct Bitboard81 {
    uint64_t lo = 0;
    uint64_t hi = 0;

    inline void set(int idx) {
        if (idx < 64) lo |= (1ULL << idx);
        else hi |= (1ULL << (idx - 64));
    }

    inline void clear(int idx) {
        if (idx < 64) lo &= ~(1ULL << idx);
        else hi &= ~(1ULL << (idx - 64));
    }

    inline bool test(int idx) const {
        if (idx < 64) return ((lo >> idx) & 1ULL) != 0;
        return ((hi >> (idx - 64)) & 1ULL) != 0;
    }

    inline bool empty() const {
        return (lo | hi) == 0;
    }

    inline int popcount() const {
        return __builtin_popcountll(lo) + __builtin_popcountll(hi);
    }

    inline int firstBit() const {
        if (lo != 0) return __builtin_ctzll(lo);
        return 64 + __builtin_ctzll(hi);
    }

    inline Bitboard81 operator&(const Bitboard81& o) const {
        return {lo & o.lo, hi & o.hi};
    }

    inline Bitboard81 operator|(const Bitboard81& o) const {
        return {lo | o.lo, hi | o.hi};
    }

    inline Bitboard81& operator|=(const Bitboard81& o) {
        lo |= o.lo;
        hi |= o.hi;
        return *this;
    }
};

struct FastBoard {
    static constexpr int N = BOARD_SIZE;
    static constexpr int CELLS = N * N;
    static constexpr int PASS_IDX = -1;

    uint8_t grid[CELLS];
    int8_t chainHead[CELLS];
    int8_t chainNext[CELLS];
    uint8_t chainSize[CELLS];
    Bitboard81 chainLibs[CELLS];

    Bitboard81 emptyBB;
    int8_t empties[CELLS];
    int8_t emptyPos[CELLS];
    int emptyCount;

    int turn; // 1 = Black, 2 = White
    int koIdx;
    int consecutivePasses;
    float komi;
    uint64_t hash;

    static void initTables();
    void fromBoard(const Board& board);
    int countStones() const;
    bool isOwnEye(int idx, int color) const;
    bool tryPlay(int idx);
    float scoreChineseDiff() const;
    int heuristicMoveScore(int idx, int myColor) const;
    float playout(FastRng& rng, int lastMoveIdx = -1);
};
