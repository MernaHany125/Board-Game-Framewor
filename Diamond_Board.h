#pragma once
// ============================================================
// Diamond_Board.h : game rules + Smart AI + Board/Player classes
// ============================================================
#include "BoardGame_Framework.h"   // NOT modified
#include <algorithm>   // std::max
#include <cstdlib>     // std::abs

// ------------------------------------------------------------
// DiamondCore: pure game logic (no framework dependency)
// ------------------------------------------------------------
class DiamondCore {
public:
    static constexpr int N = 5;
    char b[N][N];

    // Diamond mask (13 playable cells). Change this one line if the shape differs.
    static bool valid(int r, int c) { return std::abs(r - 2) + std::abs(c - 2) <= 2; }

    DiamondCore() {
        for (int r = 0; r < N; r++)
            for (int c = 0; c < N; c++) b[r][c] = valid(r, c) ? ' ' : '#';
    }
    bool isEmpty(int r, int c) const {
        return r >= 0 && r < N && c >= 0 && c < N && valid(r, c) && b[r][c] == ' ';
    }
    bool place(int r, int c, char s) { if (!isEmpty(r, c)) return false; b[r][c] = s; return true; }
    void undo(int r, int c) { b[r][c] = ' '; }
    bool full() const {
        for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) if (b[r][c] == ' ') return false;
        return true;
    }

    // Longest run of s in direction d (0 = horizontal, 1 = vertical, 2 = diagonal \, 3 = diagonal /)
    int maxRun(char s, int d) const {
        static const int dr[4] = {0, 1, 1, 1}, dc[4] = {1, 0, 1, -1};
        int best = 0;
        for (int r = 0; r < N; r++) for (int c = 0; c < N; c++) {
            if (b[r][c] != s) continue;
            int pr = r - dr[d], pc = c - dc[d];
            if (pr >= 0 && pr < N && pc >= 0 && pc < N && b[pr][pc] == s) continue; // not a run start
            int len = 0, rr = r, cc = c;
            while (rr >= 0 && rr < N && cc >= 0 && cc < N && b[rr][cc] == s) { len++; rr += dr[d]; cc += dc[d]; }
            best = std::max(best, len);
        }
        return best;
    }

    // Win = a run of 4 in one direction AND a run of 3 in a DIFFERENT direction (may share a cell)
    bool wins(char s) const {
        int run[4];
        for (int d = 0; d < 4; d++) run[d] = maxRun(s, d);
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++)
                if (i != j && run[i] >= 4 && run[j] >= 3) return true;
        return false;
    }
};

// ------------------------------------------------------------
// SmartAI: Negamax + Alpha-Beta pruning
// misere = true flips the meaning: making the line LOSES.
// ------------------------------------------------------------
class SmartAI {
    bool misere;
    int maxDepth;
    static constexpr int INF = 1000000;

    bool madeLine(const DiamondCore& g, char s) const {
        if (!misere) return g.wins(s);
        for (int d = 0; d < 4; d++) if (g.maxRun(s, d) >= 3) return true;
        return false;
    }

    int heuristic(const DiamondCore& g, char me, char opp) const {
        int s = 0;
        for (int d = 0; d < 4; d++) {
            int a = g.maxRun(me, d), o = g.maxRun(opp, d);
            s += a * a - o * o;
        }
        return misere ? -s : s;
    }

    // cur = player to move, prev = player who just moved
    int negamax(DiamondCore& g, int depth, char cur, char prev, int alpha, int beta) const {
        if (madeLine(g, prev)) return misere ? (1000 + depth) : -(1000 + depth);
        if (g.full()) return 0;
        if (depth == 0) return heuristic(g, cur, prev);

        int best = -INF;
        for (int r = 0; r < DiamondCore::N; r++)
            for (int c = 0; c < DiamondCore::N; c++) {
                if (!g.isEmpty(r, c)) continue;
                g.place(r, c, cur);
                int v = -negamax(g, depth - 1, prev, cur, -beta, -alpha);
                g.undo(r, c);
                best = std::max(best, v);
                alpha = std::max(alpha, v);
                if (alpha >= beta) return best;   // prune
            }
        return best;
    }

public:
    SmartAI(bool isMisere = false, int depth = 6) : misere(isMisere), maxDepth(depth) {}

    std::pair<int, int> bestMove(DiamondCore g, char me, char opp) const {
        int bestV = -INF;
        std::pair<int, int> bestM{-1, -1};
        int alpha = -INF;
        for (int r = 0; r < DiamondCore::N; r++)
            for (int c = 0; c < DiamondCore::N; c++) {
                if (!g.isEmpty(r, c)) continue;
                g.place(r, c, me);
                int v = -negamax(g, maxDepth - 1, opp, me, -INF, -alpha);
                g.undo(r, c);
                if (v > bestV) { bestV = v; bestM = {r, c}; }
                alpha = std::max(alpha, v);
            }
        return bestM;
    }
};

// ------------------------------------------------------------
// Diamond_Board : bgf::Board<char>
// Cells: ' ' = empty, '#' = outside the diamond, 'X' / 'O' = taken
// ------------------------------------------------------------
class Diamond_Board : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int PLAYABLE = 13;   // number of cells inside the diamond
    DiamondCore core;                     // encapsulated rules

public:
    Diamond_Board() : bgf::Board<char>(5, 5, BLANK) {
        for (int r = 0; r < 5; r++)
            for (int c = 0; c < 5; c++) board[r][c] = core.b[r][c];
    }

    bool update_board(const bgf::Move<char>& move) override {
        int x = move.get_x(), y = move.get_y();
        if (!core.place(x, y, move.get_symbol())) return false;  // occupied or outside diamond
        board[x][y] = move.get_symbol();
        ++n_moves;
        return true;
    }

    bool undo_move(const bgf::Move<char>& move) override {
        int x = move.get_x(), y = move.get_y();
        if (!in_bounds(x, y) || !DiamondCore::valid(x, y) || board[x][y] == BLANK) return false;
        core.undo(x, y);
        board[x][y] = BLANK;
        --n_moves;
        return true;
    }

    bool is_win(const bgf::Player<char>& player) const override { return core.wins(player.get_symbol()); }
    bool is_draw(const bgf::Player<char>& player) const override { return n_moves == PLAYABLE && !is_win(player); }

    std::unique_ptr<bgf::Board<char>> clone() const override { return std::make_unique<Diamond_Board>(*this); }

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override {
        std::vector<bgf::Move<char>> moves;
        for (int r = 0; r < 5; r++)
            for (int c = 0; c < 5; c++)
                if (core.isEmpty(r, c)) moves.emplace_back(r, c, symbol);
        return moves;
    }

    const DiamondCore& get_core() const { return core; }
};

// ------------------------------------------------------------
// Diamond_AI_Player : Smart AI (Polymorphism via choose_move)
// ------------------------------------------------------------
class Diamond_AI_Player : public bgf::Player<char> {
private:
    SmartAI ai;

public:
    Diamond_AI_Player(std::string name, char symbol, bool misere = false, int depth = 6)
        : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI), ai(misere, depth) {}

    std::optional<bgf::Move<char>> choose_move() override {
        auto* b = dynamic_cast<const Diamond_Board*>(get_board_ptr());
        if (!b) return std::nullopt;
        char opp = (symbol == 'X') ? 'O' : 'X';
        auto mv = ai.bestMove(b->get_core(), symbol, opp);
        if (mv.first < 0) return std::nullopt;
        return bgf::Move<char>(mv.first, mv.second, symbol);
    }
};
