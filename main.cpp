#include <iostream>
#include <memory>
#include <limits>
#include <string>
#include <array>
#include <functional>

#include "BoardGame_Framework.h"
#include "GameCommon.h"
#include "SUS_Game.h"
#include "Four in row.h"
#include "TicTacToe5x5.h"
#include "WordTicTacToe.h"
#include "Misere_UI.h"
#include "Diamond_UI.h"
#include "FourByFour.h"
#include "Pyramid.h"
#include "Numerical.h"
#include "Memory.h"
#include "Obstacles_UI.h"

using namespace bgf;

enum class MatchMode { HUMAN_HUMAN = 1, HUMAN_RANDOM = 2, HUMAN_SMART = 3 };

static std::string read_name(const std::string& prompt) {
    std::string name;
    do {
        std::cout << prompt;
        std::getline(std::cin >> std::ws, name);
    } while (name.empty());
    return name;
}

static int read_choice(const std::string& prompt, int low, int high) {
    int v;
    while (true) {
        std::cout << prompt;
        if (std::cin >> v && v >= low && v <= high) return v;
        if (std::cin.eof()) std::exit(0);
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Try again.\n";
    }
}

static MatchMode choose_mode(bool smart_supported) {
    std::cout << "\nChoose match type:\n"
              << "1. Human vs Human\n"
              << "2. Human vs Random Computer\n";
    if (smart_supported) std::cout << "3. Human vs Smart AI\n";
    else std::cout << "3. Human vs Smart AI (not available for this game)\n";
    int c = read_choice("Your choice: ", 1, 3);
    if (c == 3 && !smart_supported) {
        std::cout << "Smart AI is not implemented for this game in the supplied source files.\n";
        return static_cast<MatchMode>(0);
    }
    return static_cast<MatchMode>(c);
}

template<class T, class SmartFactory>
static std::array<std::shared_ptr<Player<T>>, 2>
make_players(T first_symbol, T second_symbol, MatchMode mode,
             SmartFactory make_smart,
             const std::string& symbol1 = "Player 1",
             const std::string& symbol2 = "Player 2") {
    std::array<std::shared_ptr<Player<T>>, 2> p;
    std::string n1 = read_name("Enter Player 1 name: ");
    p[0] = std::make_shared<Player<T>>(n1, first_symbol, PlayerType::HUMAN);

    if (mode == MatchMode::HUMAN_HUMAN) {
        std::string n2 = read_name("Enter Player 2 name: ");
        p[1] = std::make_shared<Player<T>>(n2, second_symbol, PlayerType::HUMAN);
    } else if (mode == MatchMode::HUMAN_RANDOM) {
        p[1] = std::make_shared<RandomPlayer<T>>("Random Computer", second_symbol);
    } else {
        p[1] = make_smart("Smart AI", second_symbol);
    }
    std::cout << "\nStarting game!\n" << p[0]->get_name() << " vs "
              << p[1]->get_name() << "\n\n";
    return p;
}

template<class BoardT, class UIT, class PlayerArray>
static void run_char_game(const std::string& game_name,
                          std::shared_ptr<BoardT> board,
                          std::shared_ptr<UIT> ui,
                          PlayerArray players) {
    std::cout << "\n========== " << game_name << " ==========\n";
    GameEngine<char> game(board, players, ui);
    game.run();
}

static void play_sus() {
    auto ui = std::make_shared<SUS_ConsoleUI>();
    auto board = std::make_shared<SUS_Board>();
    auto mode = choose_mode(true); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<char>('S', 'U', mode,
        [](std::string n, char s) { return std::make_shared<SUS_MinimaxPlayer>(n, s); });
    run_char_game("SUS", board, ui, p);
}

static void play_four_in_a_row() {
    auto ui = std::make_shared<Four_ConsoleUI>();
    auto board = std::make_shared<Four_Board>();
    auto mode = choose_mode(true); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<char>('X', 'O', mode,
        [](std::string n, char s) { return std::make_shared<Four_MinimaxPlayer>(n, s); });
    run_char_game("Four-in-a-row", board, ui, p);
}

static void play_5x5() {
    auto ui = std::make_shared<TicTacToe5x5UI>();
    auto board = std::make_shared<TicTacToe5x5Board>();
    auto mode = choose_mode(true); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<char>('X', 'O', mode,
        [](std::string n, char s) { return std::make_shared<TicTacToe5x5AI>(n, s); });
    run_char_game("5 x 5 Tic Tac Toe", board, ui, p);
}

static void play_word() {
    auto ui = std::make_shared<WordTicTacToeUI>();
    auto board = std::make_shared<WordTicTacToeBoard>();
    auto mode = choose_mode(true); if (static_cast<int>(mode) == 0) return;
    std::array<std::shared_ptr<Player<char>>, 2> p;
    std::string n1 = read_name("Enter Player 1 name: ");
    p[0] = std::make_shared<Player<char>>(n1, 'X', PlayerType::HUMAN);
    if (mode == MatchMode::HUMAN_HUMAN) {
        std::string n2 = read_name("Enter Player 2 name: ");
        p[1] = std::make_shared<Player<char>>(n2, 'O', PlayerType::HUMAN);
    } else if (mode == MatchMode::HUMAN_RANDOM) {
        p[1] = std::make_shared<WordTicTacToeRandomPlayer>("Random Computer", 'O');
    } else {
        p[1] = std::make_shared<WordTicTacToeAIPlayer>("Smart AI", 'O');
    }
    std::cout << "\\nStarting game!\\n" << p[0]->get_name() << " vs "
              << p[1]->get_name() << "\\n\\n";
    run_char_game("Word Tic-tac-toe", board, ui, p);
}

static void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto mode = choose_mode(true); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<char>('X', 'O', mode,
        [](std::string n, char s) { return std::make_shared<MisereMinimaxPlayer>(n, s); });
    run_char_game("Misere Tic Tac Toe", board, ui, p);
}

static void play_diamond() {
    auto ui = std::make_shared<Diamond_ConsoleUI>();
    auto board = std::make_shared<Diamond_Board>();
    auto mode = choose_mode(true); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<char>('X', 'O', mode,
        [](std::string n, char s) { return std::make_shared<Diamond_AI_Player>(n, s); });
    run_char_game("Diamond Tic-Tac-Toe", board, ui, p);
}

class FourByFourMenuUI : public ConsoleUI<char> {
public:
    FourByFourMenuUI() : ConsoleUI<char>(3) {}
    std::array<std::shared_ptr<Player<char>>, 2> setup_players() override {
        return {};
    }
    std::optional<Move<char>> get_human_move(const Player<char>& p) override {
        int fr, fc, tr, tc;
        std::cout << p.get_name()
                  << " enter FROM row col then TO row col (0-3): ";
        if (!(std::cin >> fr >> fc >> tr >> tc)) {
            if (std::cin.eof()) std::exit(0);
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }
        return Move<char>(tr, tc, p.get_symbol(), fr, fc);
    }
};
static void play_4x4() {
    auto ui = std::make_shared<FourByFourMenuUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto mode = choose_mode(false); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<char>('X', 'O', mode,
        [](std::string, char s) { return std::make_shared<RandomPlayer<char>>("Smart AI", s); });
    run_char_game("4 x 4 Tic-Tac-Toe", board, ui, p);
}

static void play_pyramid() {
    auto ui = std::make_shared<XOConsoleUI>(3, 5);
    auto board = std::make_shared<PyramidBoard>();
    auto mode = choose_mode(true); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<char>('X', 'O', mode,
        [](std::string n, char s) { return std::make_shared<bgf::SmartAI>(n, s, 3, 5); });
    run_char_game("Pyramid Tic-Tac-Toe", board, ui, p);
}

static void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto mode = choose_mode(false); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<int>(1, 2, mode,
        [](std::string, int s) { return std::make_shared<RandomPlayer<int>>("Smart AI", s); });
    std::cout << "\n========== Numerical Tic-Tac-Toe ==========\n";
    GameEngine<int> game(board, p, ui); game.run();
}

static void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto mode = choose_mode(false); if (static_cast<int>(mode) == 0) return;
    auto p = make_players<char>('X', 'O', mode,
        [](std::string, char s) { return std::make_shared<RandomPlayer<char>>("Smart AI", s); });
    run_char_game("Memory Tic-Tac-Toe", board, ui, p);
}

static void play_obstacles() {
    auto mode = choose_mode(false);
    if (static_cast<int>(mode) == 0) return;
    if (mode != MatchMode::HUMAN_HUMAN) {
        std::cout << "The supplied Obstacles game has its own two-human input loop; "
                     "computer-player support is not implemented in its source files yet.\n";
        return;
    }
    std::string p1 = read_name("Enter Player 1 name: ");
    std::string p2 = read_name("Enter Player 2 name: ");
    std::cout << "\nStarting Obstacles Tic-Tac-Toe!\n" << p1 << " vs " << p2 << "\n";
   ObstaclesUI ui;
   ui.play();
}

int main() {
    while (true) {
        std::cout << "\n========== BOARD GAMES MENU ==========\n"
                  << "1. SUS\n"
                  << "2. Four-in-a-row\n"
                  << "3. 5 x 5 Tic Tac Toe\n"
                  << "4. Word Tic-tac-toe\n"
                  << "5. Misere Tic Tac Toe\n"
                  << "6. Diamond Tic-Tac-Toe\n"
                  << "7. 4 x 4 Tic-Tac-Toe\n"
                  << "8. Pyramid Tic-Tac-Toe\n"
                  << "9. Numerical Tic-Tac-Toe (Group)\n"
                  << "10. Obstacles Tic-Tac-Toe (Group)\n"
                  << "11. Memory Tic-Tac-Toe (Group)\n"
                  << "0. Exit\n";
                  <<"===========================================\n";
        
        int c = read_choice("\n Choose a game: ", 0, 11);
        switch (c) {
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
            case 11: play_memory(); break;
            case 0: std::cout << "Goodbye!\n"; return 0;
        }
    }
}
