#include "Memory.h"
#include <iostream>
#include <memory>
#include <optional>

using namespace std;
using namespace bgf;

int main() {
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

    return 0;
}
