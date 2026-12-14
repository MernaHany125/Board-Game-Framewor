#pragma once

#include "BoardGame_Framework.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

// Misere Tic-Tac-Toe: the player who completes 3-in-a-row LOSES.
class MisereBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    bool has_line(char symbol) const;

public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;

    // In Misere, making a line means losing, not winning.
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Minimax AI player for Misere Tic-Tac-Toe.
class MisereMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const;

public:
    MisereMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};
