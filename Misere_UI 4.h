#pragma once

#include "Misere_Game.h"

#include <array>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <string>

class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    MisereConsoleUI() : bgf::ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override {
        auto create_player = [this](
            const std::string& label,
            char symbol
        ) -> std::shared_ptr<bgf::Player<char>> {
            const std::string name = prompt_player_name(label);
            const bgf::PlayerType type = prompt_player_type(label);

            switch (type) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

            case bgf::PlayerType::AI:
                return std::make_shared<MisereMinimaxPlayer>(name, symbol);

            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(
                    name, symbol, bgf::PlayerType::HUMAN
                );
            }
        };

        return {
            create_player("Player X", 'X'),
            create_player("Player O", 'O')
        };
    }

    std::optional<bgf::Move<char>> get_human_move(
        const bgf::Player<char>& player
    ) override {
        int row = -1;
        int col = -1;

        while (true) {
            std::cout << "\n" << player.get_name()
                      << " (" << player.get_symbol()
                      << "), enter row and column (0 to 2): ";

            if (std::cin >> row >> col &&
                row >= 0 && row <= 2 &&
                col >= 0 && col <= 2) {
                return bgf::Move<char>(row, col, player.get_symbol());
            }

            if (std::cin.eof()) {
                return std::nullopt;
            }

            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid input. Enter two numbers from 0 to 2.\n";
        }
    }
};
