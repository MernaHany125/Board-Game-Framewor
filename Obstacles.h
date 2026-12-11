#pragma once
// Game #10 - Obstacles Tic-Tac-Toe: 6x6 board, 4 in a line wins.
// After every round (2 moves) two '#' obstacles appear on random empty cells.
#include "GameCommon.h"

namespace bgf {

    class ObstaclesBoard : public GridBoard {
        bool spawn = true;                       // off in AI clones: random cells can't be predicted
        std::mt19937 rng{ std::random_device{}() };

    public:
        ObstaclesBoard() : GridBoard(6, 6, 4) {}

        bool update_board(const Move<char>& m) override {
            if (!GridBoard::update_board(m)) return false;
            if (spawn && n_moves % 2 == 0) {
                auto empty = get_valid_moves('#');
                std::shuffle(empty.begin(), empty.end(), rng);
                for (int i = 0; i < 2 && i < (int)empty.size(); i++)
                    board[empty[i].get_x()][empty[i].get_y()] = '#';
            }
            return true;
        }

        std::unique_ptr<Board<char>> clone() const override {
            auto copy = std::make_unique<ObstaclesBoard>(*this);
            copy->spawn = false;
            return copy;
        }
    };

} // namespace bgf
