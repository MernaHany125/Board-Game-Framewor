#pragma once
// Game #8 - Pyramid Tic-Tac-Toe: rows of 1, 3, 5 cells stored in a 3x5 grid
// (cells outside the pyramid are blocked '#'). First to get 3 in a line wins.
#include "GameCommon.h"

namespace bgf {

    class PyramidBoard : public GridBoard {
    public:
        PyramidBoard();

        // Show blocked cells as spaces so the board looks like a pyramid
        std::vector<std::vector<char>> get_display_matrix() const override;
        std::unique_ptr<Board<char>> clone() const override;
    };

} // namespace bgf
