#pragma once

#include "BoardGame_Framework.h"
#include <vector>
#include <array>
#include <memory>
#include <optional>

namespace bgf {

    class MemoryBoard : public Board<char> {
    public:
        MemoryBoard();

        bool update_board(const Move<char>& move) override;
        bool is_win(const Player<char>& player) const override;
        bool is_draw(const Player<char>& player) const override;

        std::vector<Move<char>> get_valid_moves(char symbol) const override;

        // Empty cells show '1'-'9', occupied cells show '?'
        std::vector<std::vector<char>> get_display_matrix() const override;
    };

    class MemoryConsoleUI : public ConsoleUI<char> {
    public:
        MemoryConsoleUI();
        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override;
        std::optional<Move<char>> get_human_move(const Player<char>& player) override;

        // Prints clean 3x3 board without 0/1/2 headers and colors '?' bold green with reset
        void print_clean_board(const std::vector<std::vector<char>>& matrix) const;
    };

} // namespace bgf
