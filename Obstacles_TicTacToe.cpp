#include "Obstacles_TicTacToe.h"

#include <utility>
#include <vector>

ObstaclesTicTacToe::ObstaclesTicTacToe()
    : generator(std::random_device{}()) {
    reset();
}

ObstaclesTicTacToe::ObstaclesTicTacToe(unsigned int seed)
    : generator(seed) {
    reset();
}

void ObstaclesTicTacToe::reset() {
    for (auto& row : board) {
        row.fill(EMPTY);
    }
}

bool ObstaclesTicTacToe::isInside(int row, int col) const {
    return row >= 0 && row < SIZE && col >= 0 && col < SIZE;
}

bool ObstaclesTicTacToe::isValidMove(int row, int col) const {
    return isInside(row, col) && board[row][col] == EMPTY;
}

bool ObstaclesTicTacToe::makeMove(int row, int col, char symbol) {
    if (!isValidMove(row, col) || symbol == EMPTY || symbol == OBSTACLE) {
        return false;
    }
    board[row][col] = symbol;
    return true;
}

int ObstaclesTicTacToe::addObstacles() {
    std::vector<std::pair<int, int>> emptyCells;
    emptyCells.reserve(SIZE * SIZE);

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (board[r][c] == EMPTY) {
                emptyCells.emplace_back(r, c);
            }
        }
    }

    if (emptyCells.empty()) {
        return 0;
    }

    int placed = 0;
    int toPlace = OBSTACLES_PER_ROUND;
    if (static_cast<int>(emptyCells.size()) < toPlace) {
        toPlace = static_cast<int>(emptyCells.size());
    }

    for (int i = 0; i < toPlace; ++i) {
        std::uniform_int_distribution<std::size_t> dist(0, emptyCells.size() - 1);
        std::size_t idx = dist(generator);
        auto [r, c] = emptyCells[idx];
        board[r][c] = OBSTACLE;
        emptyCells.erase(emptyCells.begin() + static_cast<std::ptrdiff_t>(idx));
        ++placed;
    }

    return placed;
}

bool ObstaclesTicTacToe::hasLine(int row, int col, int rowStep, int colStep, char symbol) const {
    for (int step = 0; step < WIN_LENGTH; ++step) {
        int r = row + step * rowStep;
        int c = col + step * colStep;
        if (!isInside(r, c) || board[r][c] != symbol) {
            return false;
        }
    }
    return true;
}

bool ObstaclesTicTacToe::checkWin(char symbol) const {
    static constexpr int directions[4][2] = {
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}
    };

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (board[r][c] != symbol) {
                continue;
            }
            for (const auto& dir : directions) {
                if (hasLine(r, c, dir[0], dir[1], symbol)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool ObstaclesTicTacToe::isFull() const {
    for (const auto& row : board) {
        for (char cell : row) {
            if (cell == EMPTY) {
                return false;
            }
        }
    }
    return true;
}

bool ObstaclesTicTacToe::isDraw() const {
    return isFull() && !checkWin('X') && !checkWin('O');
}

char ObstaclesTicTacToe::getCell(int row, int col) const {
    if (!isInside(row, col)) {
        return EMPTY;
    }
    return board[row][col];
}
