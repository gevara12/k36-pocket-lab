#pragma once
#include "../shared/locale.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <random>
#include <string>

namespace pocket {
using std::array;
using std::string;
using std::to_string;

#if defined(MEMORIKI)
constexpr bool memory = true;
#elif defined(FIFTEEN)
constexpr bool memory = false;
#else
#error Choose MEMORIKI or FIFTEEN
#endif
constexpr auto title = memory ? "Меморики" : "Пятнашки";
constexpr auto app = memory ? "Memoriki" : "Fifteen";
constexpr array<int, 4> cardCounts{12, 16, 24, 36};
constexpr array<int, 4> shuffleSteps{4, 12, 32, 256};
constexpr array<const char*, 4> difficulty{"Первые шаги", "Разминка", "Знаток", "Классика"};
constexpr int defaultMode = memory ? 0 : 3;
constexpr int compareMs = 720;
constexpr uint64_t maxTime = 9999999999ull;
constexpr uint32_t maxMoves = 9999999;
inline int sizeOf(int mode) {
    return memory ? cardCounts.at(mode) : 16;
}
inline int columns(int mode) {
    return sizeOf(mode) >= 24 ? 6 : 4;
}
inline string modeTitle(int mode) {
    return memory ? to_string(sizeOf(mode)) + " " + (mode == 2 ? tr("карточки") : tr("карточек"))
                  : tr(difficulty.at(mode));
}
inline string duration(uint64_t ms) {
    const int secs = int(ms / 1000);
    auto two = [](int n) { return (n < 10 ? "0" : "") + to_string(n); };
    if (secs >= 3600) return to_string(secs / 3600) + ":" + two(secs / 60 % 60) + ":" + two(secs % 60);
    return to_string(secs / 60) + ":" + two(secs % 60);
}
inline int wrap(int v, int n) {
    return (v % n + n) % n;
}

// Each card ID is unique. Integer division by two gives its matching face.
using Board = array<uint8_t, 36>;
inline Board goal() {
    Board board{};
    for (int i = 0; i < 15; ++i)
        board[i] = i + 1;
    return board;
}
inline bool adjacent(int a, int b) {
    return a >= 0 && a < 16 && b >= 0 && b < 16 && std::abs(a / 4 - b / 4) + std::abs(a % 4 - b % 4) == 1;
}
inline int hole(const Board& board) {
    return int(std::find(board.begin(), board.begin() + 16, 0) - board.begin());
}
inline bool permutation(const Board& board, int count) {
    uint64_t seen = 0;
    for (int i = 0; i < count; ++i) {
        if (board[i] >= count) return false;
        uint64_t bit = uint64_t(1) << board[i];
        if (seen & bit) return false;
        seen |= bit;
    }
    return std::all_of(board.begin() + count, board.end(), [](uint8_t n) { return n == 0; });
}
inline bool solvable(const Board& board) {
    if (!permutation(board, 16)) return false;
    int parity = 4 - hole(board) / 4;
    for (int i = 0; i < 16; ++i)
        for (int j = i + 1; j < 16; ++j)
            parity += int(board[j] && board[j] < board[i]);
    return parity % 2 == 1;
}
inline int distance(const Board& board) {
    int d = 0;
    for (int i = 0; i < 16; ++i)
        if (board[i]) {
            int dest = board[i] - 1;
            d += std::abs(i / 4 - dest / 4) + std::abs(i % 4 - dest % 4);
        }
    return d;
}
inline int randomIndex(std::mt19937& rng, int n) {
    return std::uniform_int_distribution<int>(0, n - 1)(rng);
}
inline Board shuffleTiles(std::mt19937& rng, int mode) {
    // The classic game performs the original 256 moves. For the practice
    // boards, a short walk and a distance floor avoid accidental trivial deals.
    const int steps = shuffleSteps.at(mode);
    Board best = goal();
    for (int attempt = 0; attempt < 64; ++attempt) {
        Board b = goal();
        int empty = 15, prev = -1;
        for (int s = 0; s < steps; ++s) {
            int n = 0;
            array<int, 4> choices{};
            for (int j : {empty - 4, empty + 4, empty - 1, empty + 1})
                if (j != prev && adjacent(empty, j)) choices[n++] = j;
            int next = choices[randomIndex(rng, n)];
            std::swap(b[next], b[empty]);
            prev = empty;
            empty = next;
        }
        if (b == goal()) std::swap(b[11], b[15]);
        if (distance(b) > distance(best)) best = b;
        if (mode == 3 || distance(best) >= array<int, 4>{4, 10, 20, 0}[mode]) break;
    }
    return best;
}

enum class Change { None, Flip, Slide, Miss, Match, Win };
struct Round {
    Board board{};
    uint32_t moves = 0, matched = 0;
    uint64_t elapsed = 0;
    int cursor = 0, first = -1, second = -1, remaining = 0;
    bool found(int pos) const { return (matched & (1u << (board[pos] / 2))) != 0; }
    bool exposed(int pos) const { return pos == first || pos == second || found(pos); }
    int score() const {
        if constexpr (memory) return __builtin_popcount(matched);
        int n = 0;
        for (int i = 0; i < 15; ++i)
            n += board[i] == i + 1;
        return n;
    }
    int target(int mode) const { return memory ? sizeOf(mode) / 2 : 15; }
    bool won(int mode) const { return score() == target(mode); }
    bool started() const { return moves > 0 || first != -1; }
    bool valid(int mode) const {
        const int n = sizeOf(mode);
        if (!permutation(board, n) || moves > maxMoves || elapsed > maxTime || (!started() && elapsed))
            return false;
        if (cursor < 0 || cursor >= n) return false;
        if constexpr (!memory)
            return !matched && first == -1 && second == -1 && !remaining && solvable(board) &&
                   (!won(mode) || moves > 0);
        if (matched >> target(mode) || score() > int(moves)) return false;
        if (first < -1 || first >= n || second < -1 || second >= n) return false;
        if (first >= 0 && found(first)) return false;
        if (second < 0) return remaining == 0;
        return first >= 0 && second != first && !found(second) && remaining > 0 &&
               remaining <= compareMs && int(moves) > score();
    }
    void deal(std::mt19937& rng, int mode) {
        *this = Round{};
        if constexpr (memory) {
            const int n = sizeOf(mode);
            for (int i = 0; i < n; ++i)
                board[i] = i;
            for (int i = n - 1; i > 0; --i)
                std::swap(board[i], board[randomIndex(rng, i + 1)]);
        } else
            board = shuffleTiles(rng, mode);
    }
    Change play(int mode, int pos) {
        if (pos < 0 || pos >= sizeOf(mode) || won(mode)) return Change::None;
        if constexpr (memory) {
            if (second != -1 || exposed(pos)) return Change::None;
            cursor = pos;
            if (first < 0)
                first = pos;
            else {
                second = pos;
                remaining = compareMs;
                moves = std::min(moves + 1, maxMoves);
            }
            return Change::Flip;
        }
        int at = hole(board);
        if (!adjacent(at, pos)) return Change::None;
        std::swap(board[at], board[pos]);
        moves = std::min(moves + 1, maxMoves);
        return won(mode) ? Change::Win : Change::Slide;
    }
    Change advance(int mode, uint64_t ms) {
        if (!started() || won(mode)) return Change::None;
        if (second >= 0 && ms >= uint64_t(remaining)) {
            int a = first, b = second;
            first = second = -1;
            if (board[a] / 2 == board[b] / 2) matched |= 1u << (board[a] / 2);
            if (won(mode)) ms = remaining;
            remaining = 0;
            elapsed = std::min(maxTime, elapsed + ms);
            if (won(mode)) return Change::Win;
            return found(a) ? Change::Match : Change::Miss;
        }
        elapsed = std::min(maxTime, elapsed + ms);
        if (second >= 0) remaining -= int(ms);
        return Change::None;
    }
};

struct Slot {
    Round round;
    uint32_t wins = 0, bestMoves = 0;
    uint64_t bestTime = 0;
    bool record() const { return wins && round.moves == bestMoves && round.elapsed == bestTime; }
    void finish() {
        if (!wins || round.moves < bestMoves || (round.moves == bestMoves && round.elapsed < bestTime)) {
            bestMoves = round.moves;
            bestTime = round.elapsed;
        }
        wins = std::min(maxMoves, wins + 1);
    }
    bool valid(int mode) const {
        if (!round.valid(mode) || wins > maxMoves || bestMoves > maxMoves || bestTime > maxTime)
            return false;
        if (!wins) return !bestMoves && !bestTime && !round.won(mode);
        if (bestMoves < uint32_t(memory ? round.target(mode) : 1)) return false;
        return !round.won(mode) || bestMoves < round.moves ||
               (bestMoves == round.moves && bestTime <= round.elapsed);
    }
};
struct Preferences {
    int player = 0;
    array<int, 3> last{defaultMode, defaultMode, defaultMode};
    int volume = 3;
    bool directAudio = false;
    bool moveTile = false;
    bool valid() const {
        return player >= 0 && player < 3 && volume >= 0 && volume <= 5 &&
               std::all_of(last.begin(), last.end(), [](int i) { return i >= 0 && i < 4; });
    }
};
} // namespace pocket
