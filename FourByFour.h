#pragma once
// Game #7 - 4x4 Tic-Tac-Toe: move one of your 4 tokens one step (up/down/left/right)
// into an empty cell. First to get 3 in a line wins.
#include "GameCommon.h"

namespace bgf {

    class FourByFourBoard : public GridBoard {
    public:
        FourByFourBoard() : GridBoard(4, 4, 3) {
            board[0] = { 'O', 'X', 'O', 'X' };
            board[3] = { 'X', 'O', 'X', 'O' };
        }

        // Move(to_x, to_y, symbol, from_x, from_y)
        bool update_board(const Move<char>& m) override {
            if (!m.has_origin()) return false;
            auto [fx, fy] = *m.get_origin();
            int tx = m.get_x(), ty = m.get_y();
            if (!in_bounds(fx, fy) || !in_bounds(tx, ty) || board[fx][fy] != std::toupper(m.get_symbol())
                || board[tx][ty] != BLANK || std::abs(fx - tx) + std::abs(fy - ty) != 1)
                return false;
            std::swap(board[fx][fy], board[tx][ty]);
            n_moves++;
            return true;
        }

        bool undo_move(const Move<char>& m) override {
            auto [fx, fy] = *m.get_origin();
            std::swap(board[fx][fy], board[m.get_x()][m.get_y()]);
            n_moves--;
            return true;
        }

        // For every empty cell, any neighbouring token of `s` can step into it
        std::vector<Move<char>> get_valid_moves(char s) const override {
            std::vector<Move<char>> moves;
            const int dirs[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
            for (auto& to : GridBoard::get_valid_moves(s))
                for (auto& d : dirs) {
                    int fx = to.get_x() + d[0], fy = to.get_y() + d[1];
                    if (in_bounds(fx, fy) && board[fx][fy] == s)
                        moves.emplace_back(to.get_x(), to.get_y(), s, fx, fy);
                }
            return moves;
        }

        // Tokens can shuffle forever: draw after 100 moves or if the opponent is stuck
        bool is_draw(const Player<char>& p) const override {
            return !is_win(p) && (n_moves >= 100 || get_valid_moves(other(p.get_symbol())).empty());
        }

        std::unique_ptr<Board<char>> clone() const override { return std::make_unique<FourByFourBoard>(*this); }
    };

    class FourByFourUI : public XOConsoleUI {
    public:
        FourByFourUI() : XOConsoleUI(3, 6) {}

        std::optional<Move<char>> get_human_move(const Player<char>& p) override {
            auto v = read_ints(p.get_name() + ", enter from_row from_col to_row to_col: ", 4);
            if (!v) return std::nullopt;
            return Move<char>((*v)[2], (*v)[3], p.get_symbol(), (*v)[0], (*v)[1]);
        }
    };

} // namespace bgf
