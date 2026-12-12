#ifndef OBSTACLES_TICTACTOE_H
#define OBSTACLES_TICTACTOE_H

#include <array>
#include <random>

class ObstaclesTicTacToe {
public:
    static constexpr int SIZE = 6;
    static constexpr int WIN_LENGTH = 4;
    static constexpr int OBSTACLES_PER_ROUND = 2;
    static constexpr char EMPTY = '.';
    static constexpr char OBSTACLE = '#';

    ObstaclesTicTacToe();
    explicit ObstaclesTicTacToe(unsigned int seed);

    void reset();
    bool isValidMove(int row, int col) const;
    bool makeMove(int row, int col, char symbol);
    int addObstacles();
    bool checkWin(char symbol) const;
    bool isFull() const;
    bool isDraw() const;
    char getCell(int row, int col) const;

private:
    std::array<std::array<char, SIZE>, SIZE> board;
    std::mt19937 generator;

    bool isInside(int row, int col) const;
    bool hasLine(int row, int col, int rowStep, int colStep, char symbol) const;
};

#endif
