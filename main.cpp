#include "Memory.h"
#include "Numerical.h"
#include "TicTacToe5x5.h"
#include "WordTicTacToe.h"
#include "FourByFour.h"
#include "Pyramid.h"
#include "Obstacles.h"
#include <iostream>
#include <limits>
#include <memory>
#include <optional>

using namespace std;
using namespace bgf;

static void play_memory() {
    

    auto ui = make_shared<MemoryConsoleUI>();
    auto board = make_shared<MemoryBoard>();

    auto players = ui->setup_players();

    GameEngine<char> engine(board, players);

    ui->print_clean_board(board->get_display_matrix());

    while (engine.get_status() == GameStatus::IN_PROGRESS) {
        const Player<char>& active = engine.get_current_player();

        auto fetch_move = [&]() -> optional<Move<char>> {
            if (active.get_type() == PlayerType::HUMAN) {
                return ui->get_human_move(active);
            }
            // Non-const pointer access for AI/Random move selection
            shared_ptr<Player<char>> active_ptr =
                (players[0].get() == &active) ? players[0] : players[1];
            return active_ptr->choose_move();
        };

        optional<Move<char>> move = fetch_move();
        while (!move || !engine.submit_move(*move)) {
            ui->display_message("Invalid move. Try again.");
            move = fetch_move();
        }

        ui->print_clean_board(board->get_display_matrix());
    }

    ui->display_message(engine.get_status_message());
}

static void play_numerical() {
    auto ui = make_shared<NumericalConsoleUI>();
    auto board = make_shared<NumericalBoard>();

    auto players = ui->setup_players();

    GameEngine<int> engine(board, players, ui);
    engine.run();
}
   static void play_5x5() {
    auto ui = make_shared<TicTacToe5x5UI>();
    auto board = make_shared<TicTacToe5x5Board>();

    auto players = ui->setup_players();

    GameEngine<char> engine(board, players, ui);
    engine.run();
}
static void play_word_tic_tac_toe() {
    try {
        auto ui = make_shared<WordTicTacToeUI>();
        auto board = make_shared<WordTicTacToeBoard>("dic.txt");

        auto players = ui->setup_players();

        GameEngine<char> engine(board, players, ui);

        engine.run();
    }
    catch (const exception& ex) {
        cerr << "Could not start Word Tic-Tac-Toe: "
             << ex.what() << '\n';
    }
}

// Games #7, #8, #10 share one console UI and the standard engine loop
static void play_xo(shared_ptr<Board<char>> board, shared_ptr<XOConsoleUI> ui) {
    GameEngine<char> engine(board, ui->setup_players(), ui);
    engine.run();
}

int main() {
    while (true) {
        cout << "\n==============================\n";
        cout << "       Board Games Menu       \n";
        cout << "==============================\n";
        cout << " 1. Memory Tic-Tac-Toe\n";
        cout << " 2. Numerical Tic-Tac-Toe\n";
        cout << " 3. 5 x 5 Tic Tac Toe\n"; 
        cout << " 4. Word Tic-Tac-Toe\n";
        cout << " 5. 4 x 4 Tic-Tac-Toe\n";
        cout << " 6. Pyramid Tic-Tac-Toe\n";
        cout << " 7. Obstacles Tic-Tac-Toe\n";
        cout << " 0. Exit\n";
        cout << "==============================\n";
        cout << "> ";

        int choice = 0;
        if (!(cin >> choice)) {
            if (cin.eof()) return 0;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
           cout << "Invalid input. Enter a number from 0 to 7.\n";
            continue;
        }

        if (choice == 0) {
            return 0;
        } else if (choice == 1) {
            play_memory();
        } else if (choice == 2) {
            play_numerical();
        }  else if (choice == 3) {                 
            play_5x5();
        }  else if (choice == 4) {
             play_word_tic_tac_toe();
        }  else if (choice == 5) {
            play_xo(make_shared<FourByFourBoard>(), make_shared<FourByFourUI>());
        }  else if (choice == 6) {
            play_xo(make_shared<PyramidBoard>(), make_shared<XOConsoleUI>(3, 9));   // AI searches whole game
        }  else if (choice == 7) {
            play_xo(make_shared<ObstaclesBoard>(), make_shared<XOConsoleUI>(4, 4));
        }  else {
            cout << "Invalid choice. Try again.\n";
        }
    }
}
