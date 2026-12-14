// ============================================================
// Diamond_Game.cpp : runs the game and wires the classes together
// Add to main.cpp:   void play_diamond();   and a menu case that calls it.
// ============================================================
#include "Diamond_UI.h"

void play_diamond() {
    auto ui = std::make_shared<Diamond_ConsoleUI>();
    auto board = std::make_shared<Diamond_Board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
