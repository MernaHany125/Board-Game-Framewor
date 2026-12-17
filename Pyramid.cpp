#include "Pyramid.h"

namespace bgf {

    // Row r of the pyramid uses columns 2-r .. 2+r; every other cell is blocked
    PyramidBoard::PyramidBoard() : GridBoard(3, 5, 3) {
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 5; c++)
                if (std::abs(c - 2) > r) board[r][c] = '#';
    }

    std::vector<std::vector<char>> PyramidBoard::get_display_matrix() const {
        auto m = board;
        for (auto& row : m) std::replace(row.begin(), row.end(), '#', ' ');
        return m;
    }

    std::unique_ptr<Board<char>> PyramidBoard::clone() const {
        return std::make_unique<PyramidBoard>(*this);
    }

} // namespace bgf
