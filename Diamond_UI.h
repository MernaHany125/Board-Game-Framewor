#pragma once
// ============================================================
// Diamond_UI.h : console display + input
// ============================================================
#include "Diamond_Board.h"

class Diamond_ConsoleUI : public bgf::ConsoleUI<char> {
public:
    Diamond_ConsoleUI() : bgf::ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
            std::string name = prompt_player_name(label);
            bgf::PlayerType type = prompt_player_type(label);
            switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
            case bgf::PlayerType::AI:
                return std::make_shared<Diamond_AI_Player>(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
            }
        };
        return { create_player("Player X", 'X'), create_player("Player O", 'O') };
    }

    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override {
        int r, c;
        std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
                  << "), enter row and column (0 to 4): ";
        while (!(std::cin >> r >> c) || r < 0 || r > 4 || c < 0 || c > 4) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input. Enter two numbers between 0 and 4: ";
        }
        return bgf::Move<char>(r, c, player.get_symbol());
    }

    // Draw the board as a diamond
    void display_board_matrix(const std::vector<std::vector<char>>& m) const override {
        std::cout << "\n";
        for (int r = 0; r < 5; r++) {
            std::cout << std::string(std::abs(r - 2) * 4, ' ');
            for (int c = 0; c < 5; c++) {
                if (!DiamondCore::valid(r, c)) continue;
                char ch = (m[r][c] == ' ') ? '.' : m[r][c];
                std::cout << "(" << r << "," << c << ") " << ch << " ";
            }
            std::cout << "\n\n";
        }
    }
};
