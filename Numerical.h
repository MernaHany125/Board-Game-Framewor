#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

namespace bgf {

    /**
     * Numerical Tic-Tac-Toe (Game #9).
     *
     * - 3x3 board of ints, 0 = empty cell.
     * - Player 1 places odd numbers (1,3,5,7,9), Player 2 places even numbers (2,4,6,8).
     * - Each number can be used only once in the whole game.
     * - A player wins when their move completes a full row/column/diagonal that sums to 15.
     *
     * Player symbols: Player 1 has symbol 1 (odd side), Player 2 has symbol 2 (even side).
     * The Move's symbol is the actual number being placed.
     */
    class NumericalBoard : public Board<int> {
    private:
        std::array<bool, 10> used{};          // used[n] == true if number n was already placed

        bool line_is_15(int r1, int c1, int r2, int c2, int r3, int c3) const;

    public:
        NumericalBoard();

        bool update_board(const Move<int>& move) override;
        bool is_win(const Player<int>& player) const override;
        bool is_draw(const Player<int>& player) const override;

        // symbol = player's side (odd -> odd numbers, even -> even numbers)
        std::vector<Move<int>> get_valid_moves(int symbol) const override;

        bool is_used(int number) const;

        // Whose turn it is from the board's point of view: Player 1 (odd) moves first.
        bool odd_turn() const { return n_moves % 2 == 0; }
    };

    class NumericalConsoleUI : public ConsoleUI<int> {
    public:
        NumericalConsoleUI();

        std::array<std::shared_ptr<Player<int>>, 2> setup_players() override;
        std::optional<Move<int>> get_human_move(const Player<int>& player) override;

        // Shows empty cells as '.' instead of 0
        void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
    };

} // namespace bgf
