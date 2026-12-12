#include "Obstacles_UI.h"

#include <iostream>
#include <limits>

void ObstaclesUI::play() {
    game.reset();
    const char players[2] = {'X', 'O'};
    int turn = 0;

    std::cout << "\n--- Obstacles Tic-Tac-Toe (6x6, 4 in a row to win) ---\n";

    while (true) {
        displayBoard();
        char currentPlayer = players[turn % 2];

        int row = -1;
        int col = -1;
        if (!readMove(currentPlayer, row, col)) {
            std::cout << "Input stream closed. Exiting game.\n";
            return;
        }

        game.makeMove(row, col, currentPlayer);

        if (game.checkWin(currentPlayer)) {
            displayBoard();
            std::cout << "Player " << currentPlayer << " wins!\n";
            return;
        }

        if (game.isFull()) {
            displayBoard();
            std::cout << "Game over! Draw.\n";
            return;
        }

        int added = game.addObstacles();
        if (added > 0) {
            std::cout << added << " obstacle(s) ('" << ObstaclesTicTacToe::OBSTACLE << "') added.\n";
        }

        if (game.checkWin(currentPlayer)) {
            displayBoard();
            std::cout << "Player " << currentPlayer << " wins!\n";
            return;
        }

        if (game.checkWin(players[(turn + 1) % 2])) {
            displayBoard();
            std::cout << "Player " << players[(turn + 1) % 2] << " wins!\n";
            return;
        }

        if (game.isFull()) {
            displayBoard();
            std::cout << "Game over! Draw.\n";
            return;
        }

        ++turn;
    }
}

void ObstaclesUI::displayBoard() const {
    std::cout << "\n   ";
    for (int c = 0; c < ObstaclesTicTacToe::SIZE; ++c) {
        std::cout << c << ' ';
    }
    std::cout << '\n';

    for (int r = 0; r < ObstaclesTicTacToe::SIZE; ++r) {
        std::cout << r << "  ";
        for (int c = 0; c < ObstaclesTicTacToe::SIZE; ++c) {
            std::cout << game.getCell(r, c) << ' ';
        }
        std::cout << '\n';
    }
}

bool ObstaclesUI::readMove(char symbol, int& row, int& col) const {
    while (true) {
        std::cout << "Player " << symbol << " - enter row and col (0-"
                  << (ObstaclesTicTacToe::SIZE - 1) << "): ";

        if (!(std::cin >> row >> col)) {
            if (std::cin.eof()) {
                return false;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Please enter two integers.\n";
            continue;
        }

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (!game.isValidMove(row, col)) {
            std::cout << "Invalid move. Cell must be empty and inside bounds.\n";
            continue;
        }

        return true;
    }
}
