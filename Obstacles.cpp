#include "Obstacles.h"

namespace bgf {

    ObstaclesBoard::ObstaclesBoard() : GridBoard(6, 6, 4) {}

    bool ObstaclesBoard::update_board(const Move<char>& m) {
        if (!GridBoard::update_board(m)) return false;
        if (spawn && n_moves % 2 == 0) {         // a round = one move from each player
            auto empty = get_valid_moves('#');
            std::shuffle(empty.begin(), empty.end(), rng);
            for (int i = 0; i < 2 && i < (int)empty.size(); i++)
                board[empty[i].get_x()][empty[i].get_y()] = '#';
        }
        return true;
    }

    // The AI's private copy never creates obstacles
    std::unique_ptr<Board<char>> ObstaclesBoard::clone() const {
        auto copy = std::make_unique<ObstaclesBoard>(*this);
        copy->spawn = false;
        return copy;
    }

} // namespace bgf
