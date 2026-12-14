#include <iostream>
#include <memory>
#include <limits>
#include <string>
#include <array>
#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "Four in row.h"
#include "TicTacToe5x5.h"
#include "WordTicTacToe.h"
#include "Misere_UI.h"
#include "Diamond_UI.h"
#include "FourByFour.h"
#include "Pyramid.h"
#include "Numerical.h"
#include "Obstacles_UI.h"
#include "Memory.h"

static void play_sus() {
    auto ui = std::make_shared<SUS_ConsoleUI>();
    auto board = std::make_shared<SUS_Board>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}
static void play_four_in_a_row() {
    auto ui = std::make_shared<Four_ConsoleUI>();
    auto board = std::make_shared<Four_Board>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}
static void play_5x5() {
    auto ui = std::make_shared<bgf::TicTacToe5x5UI>();
    auto board = std::make_shared<bgf::TicTacToe5x5Board>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}
static void play_word() {
    auto ui = std::make_shared<bgf::WordTicTacToeUI>();
    auto board = std::make_shared<bgf::WordTicTacToeBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}
static void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}
static void play_diamond() {
    auto ui = std::make_shared<Diamond_ConsoleUI>();
    auto board = std::make_shared<Diamond_Board>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}

// 4x4 is a token-sliding game: input is from_row from_col to_row to_col.
class FourByFourMenuUI : public bgf::ConsoleUI<char> {
public:
    FourByFourMenuUI() : ConsoleUI<char>(3) {}
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        std::array<std::shared_ptr<bgf::Player<char>>, 2> p;
        for (int i = 0; i < 2; ++i) {
            char s = i == 0 ? 'X' : 'O';
            std::string label = std::string("Player ") + char('1' + i);
            std::cout << label << " (" << s << ") type: 1-Human, 2-Random: ";
            int choice;
            while (!(std::cin >> choice) || choice < 1 || choice > 2) {
                std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Enter 1 or 2: ";
            }
            if (choice == 1) p[i] = std::make_shared<bgf::Player<char>>(prompt_player_name(label), s, bgf::PlayerType::HUMAN);
            else p[i] = std::make_shared<bgf::RandomPlayer<char>>("Random " + label, s);
        }
        return p;
    }
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& p) override {
        int fr, fc, tr, tc;
        std::cout << p.get_name() << " enter FROM row col then TO row col (0-3): ";
        if (!(std::cin >> fr >> fc >> tr >> tc)) {
            if (std::cin.eof()) std::exit(0);
            std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return bgf::Move<char>(tr, tc, p.get_symbol(), fr, fc);
    }
};
static void play_4x4() {
    auto ui = std::make_shared<FourByFourMenuUI>();
    auto board = std::make_shared<bgf::FourByFourBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}
static void play_pyramid() {
    auto ui = std::make_shared<bgf::XOConsoleUI>(3, 5);
    auto board = std::make_shared<bgf::PyramidBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}
static void play_numerical() {
    auto ui = std::make_shared<bgf::NumericalConsoleUI>();
    auto board = std::make_shared<bgf::NumericalBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<int> game(board, players, ui); game.run();
}
static void play_obstacles() { ObstaclesUI ui; ui.play(); }
static void play_memory_tic_tac_toe() {
    auto ui = std::make_shared<bgf::MemoryConsoleUI>();
    auto board = std::make_shared<bgf::MemoryBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui); game.run();
}

int main() {
    while (true) {
        std::cout << "\n========== BOARD GAMES MENU ==========\n"
                  << "1. SUS\n2. Four-in-a-row\n3. 5 x 5 Tic Tac Toe\n"
                  << "4. Word Tic-tac-toe\n5. Misere Tic Tac Toe\n6. Diamond Tic-Tac-Toe\n"
                  << "7. 4 x 4 Tic-Tac-Toe\n8. Pyramid Tic-Tac-Toe\n"
                  << "9. Numerical Tic-Tac-Toe (Group)\n10. Obstacles Tic-Tac-Toe (Group)\n"
                  << "11. Infinity Tic-Tac-Toe (missing source)\n12. Ultimate Tic Tac Toe (missing source)\n"
                  << "13. Memory Tic-Tac-Toe (Group)\n0. Exit\nChoose a game: ";
        int choice;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Please enter a number.\n"; continue;
        }
        switch (choice) {
        case 1: play_sus(); break;
        case 2: play_four_in_a_row(); break;
        case 3: play_5x5(); break;
        case 4: play_word(); break;
        case 5: play_misere(); break;
        case 6: play_diamond(); break;
        case 7: play_4x4(); break;
        case 8: play_pyramid(); break;
        case 9: play_numerical(); break;
        case 10: play_obstacles(); break;
        case 11: case 12: std::cout << "This game is not present in the ZIP you provided.\n"; break;
        case 13: play_memory_tic_tac_toe(); break;
        case 0: return 0;
        default: std::cout << "Invalid choice. Try again.\n"; break;
        }
    }
    return 0;
}
