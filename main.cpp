#include "Memory.h"
#include "Numerical.h"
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

int main() {
    cout << "Choose a game:\n"
         << "1. Memory Tic-Tac-Toe\n"
         << "2. Numerical Tic-Tac-Toe\n> ";

    int choice = 0;
    while (!(cin >> choice) || choice < 1 || choice > 2) {
        if (cin.eof()) return 0;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid choice. Enter 1 or 2: ";
    }

    if (choice == 1) play_memory();
    else             play_numerical();

        int choice = 0;
        if (!(cin >> choice)) {
            if (cin.eof()) return 0;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Enter 0, 1 or 2.\n";
            continue;
        } 

        
        if (choice == 0) return 0;
        else if (choice == 1) play_memory();
        else if (choice == 2) play_numerical();
        else cout << "Invalid choice. Try again.\n";
    }
}

