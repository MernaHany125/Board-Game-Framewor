// Board Games menu: one entry point for every game in the framework.
#include "BoardGame_Framework.h"
#include "Four in row.h"
#include "FourByFour.h"
#include "Memory.h"
#include "Misere_UI.h"
#include "Numerical.h"
#include "Obstacles.h"
#include "Pyramid.h"
#include "SUS_Game.h"
#include "TicTacToe5x5.h"
#include "WordTicTacToe.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>

using namespace bgf;

// The engine calls display_board_matrix(), so route it to Memory's own board printer.
class MemoryGameUI : public MemoryConsoleUI {
public:
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override {
        print_clean_board(matrix);
    }
};

// Creates the players, then runs one full game.
template <typename T>
void play(std::shared_ptr<Board<T>> board, std::shared_ptr<UI<T>> ui) {
    auto players = ui->setup_players();
    GameEngine<T> engine(board, players, ui);
    engine.run();
}

template <class BoardT, class UIT>
void playChar() {
    play<char>(std::make_shared<BoardT>(), std::make_shared<UIT>());
}

// XOConsoleUI needs the line length and the Smart AI search depth.
template <class BoardT>
void playXO(int len, int depth) {
    play<char>(std::make_shared<BoardT>(), std::make_shared<XOConsoleUI>(len, depth));
}

void showMenu() {
    std::cout << "\n=============== BOARD GAMES ===============\n"
              << " 1. SUS\n"
              << " 2. Four in a Row\n"
              << " 3. 5x5 Tic-Tac-Toe\n"
              << " 4. Word Tic-Tac-Toe\n"
              << " 5. Misere Tic-Tac-Toe\n"
              << " 6. 4x4 Moving Tic-Tac-Toe\n"
              << " 7. Pyramid Tic-Tac-Toe\n"
              << " 8. Numerical Tic-Tac-Toe\n"
              << " 9. Obstacles Tic-Tac-Toe\n"
              << "10. Memory Tic-Tac-Toe\n"
              << " 0. Exit\n"
              << "Choose a game: ";
}

int main() {
    while (true) {
        showMenu();

        int choice;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Please enter a number.\n";
            continue;
        }
        if (choice == 0) break;

        try {
            switch (choice) {
            case 1:  playChar<SUS_Board, SUS_ConsoleUI>(); break;
            case 2:  playChar<Four_Board, Four_ConsoleUI>(); break;
            case 3:  playChar<TicTacToe5x5Board, TicTacToe5x5UI>(); break;
            case 4:  playChar<WordTicTacToeBoard, WordTicTacToeUI>(); break;
            case 5:  playChar<MisereBoard, MisereConsoleUI>(); break;
            case 6:  playChar<FourByFourBoard, FourByFourUI>(); break;
            case 7:  playXO<PyramidBoard>(3, 9); break;
            case 8:  play<int>(std::make_shared<NumericalBoard>(),
                               std::make_shared<NumericalConsoleUI>()); break;
            case 9:  playXO<ObstaclesBoard>(4, 4); break;
            case 10: playChar<MemoryBoard, MemoryGameUI>(); break;
            default: std::cout << "Choose a number from 0 to 10.\n";
            }
        }
        catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";  // e.g. dic.txt not found
        }
    }

    std::cout << "Goodbye!\n";
    return 0;
}
