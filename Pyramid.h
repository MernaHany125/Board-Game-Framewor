#pragma once
// Game #8 - Pyramid Tic-Tac-Toe: rows of 1, 3, 5 cells stored in a 3x5 grid
// (cells outside the pyramid are blocked '#'). First to get 3 in a line wins.
#include "GameCommon.h"

namespace bgf {

    class PyramidBoard : public GridBoard {
    public:
        PyramidBoard() : GridBoard(3, 5, 3) {
            for (int r = 0; r < 3; r++)
                for (int c = 0; c < 5; c++)
                    if (std::abs(c - 2) > r) board[r][c] = '#';
        }

        // Show blocked cells as spaces so the board looks like a pyramid
        std::vector<std::vector<char>> get_display_matrix() const override {
            auto m = board;
            for (auto& row : m) std::replace(row.begin(), row.end(), '#', ' ');
            return m;
        }

        std::unique_ptr<Board<char>> clone() const override { return std::make_unique<PyramidBoard>(*this); }
    };

} // namespace bgf
