#pragma once
// Game #10 - Obstacles Tic-Tac-Toe: 6x6 board, 4 in a line wins.
// After every round (2 moves) two '#' obstacles appear on random empty cells.
#include "GameCommon.h"

namespace bgf {

    class ObstaclesBoard : public GridBoard {
        bool spawn = true;                       // off in AI clones: random cells can't be predicted
        std::mt19937 rng{ std::random_device{}() };

    public:
        ObstaclesBoard();

        bool update_board(const Move<char>& m) override;
        std::unique_ptr<Board<char>> clone() const override;
    };

} // namespace bgf
