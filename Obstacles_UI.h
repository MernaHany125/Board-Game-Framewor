#ifndef OBSTACLES_UI_H
#define OBSTACLES_UI_H

#include "Obstacles_TicTacToe.h"

class ObstaclesUI {
public:
    void play();

private:
    ObstaclesTicTacToe game;

    void displayBoard() const;
    bool readMove(char symbol, int& row, int& col) const;
};

#endif
