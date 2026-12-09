#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <cctype>
#include <fstream>
#include <limits>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace bgf {

class WordTicTacToeBoard : public Board<char> {
private:
    std::unordered_set<std::string> valid_words;
    char last_player_symbol = '\0';

    static char normalize_letter(char ch) {
        return static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }

    bool is_valid_word(const std::string& word) const {
        return valid_words.find(word) != valid_words.end();
    }

    bool has_word() const {
        for (int i = 0; i < 3; ++i) {
            std::string row, column;
            for (int j = 0; j < 3; ++j) {
                row += board[i][j];
                column += board[j][i];
            }
            if (is_valid_word(row) || is_valid_word(column)) return true;
        }

        std::string diagonal1, diagonal2;
        for (int i = 0; i < 3; ++i) {
            diagonal1 += board[i][i];
            diagonal2 += board[i][2 - i];
        }
        return is_valid_word(diagonal1) || is_valid_word(diagonal2);
    }

public:
    explicit WordTicTacToeBoard(const std::string& dictionary_file = "dic.txt")
        : Board<char>(3, 3, ' ') {
        std::ifstream file(dictionary_file);
        if (!file.is_open()) {
            throw std::runtime_error(
                "Could not open " + dictionary_file +
                ". Put dic.txt in the program's working directory."
            );
        }

        std::string word;
        while (file >> word) {
            if (word.size() != 3) continue;

            bool letters_only = true;
            for (char& ch : word) {
                if (!std::isalpha(static_cast<unsigned char>(ch))) {
                    letters_only = false;
                    break;
                }
                ch = normalize_letter(ch);
            }

            if (letters_only) valid_words.insert(word);
        }
    }

    bool update_board(const Move<char>& move) override {
        const int row = move.get_x();
        const int col = move.get_y();
        const char letter = normalize_letter(move.get_symbol());

        if (!in_bounds(row, col) || board[row][col] != ' ' ||
            !std::isalpha(static_cast<unsigned char>(letter))) {
            return false;
        }

        last_player_symbol = (n_moves % 2 == 0) ? 'X' : 'O';
        board[row][col] = letter;
        ++n_moves;
        return true;
    }

    bool is_win(const Player<char>& player) const override {
        return last_player_symbol == player.get_symbol() && has_word();
    }

    bool is_draw(const Player<char>&) const override {
        return n_moves == 9 && !has_word();
    }

    std::vector<Move<char>> get_valid_moves(char) const override {
        std::vector<Move<char>> moves;

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (board[row][col] == ' ') {
                    for (char letter = 'A'; letter <= 'Z'; ++letter) {
                        moves.emplace_back(row, col, letter);
                    }
                }
            }
        }

        return moves;
    }

    std::optional<Move<char>> choose_ai_move() const {
        struct Candidate {
            int row;
            int col;
            char letter;
            int matched;
        };

        std::vector<Candidate> candidates;

        const int lines[8][3][2] = {
            {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
            {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
            {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
        };

        for (const auto& word : valid_words) {
            for (const auto& line : lines) {
                bool compatible = true;
                int empty_count = 0;
                Candidate missing{};
                int matched = 0;

                for (int i = 0; i < 3; ++i) {
                    const int r = line[i][0];
                    const int c = line[i][1];

                    if (board[r][c] == ' ') {
                        ++empty_count;
                        missing = {r, c, word[i], matched};
                    } else if (board[r][c] == word[i]) {
                        ++matched;
                    } else {
                        compatible = false;
                        break;
                    }
                }

                if (compatible && empty_count > 0) {
                    missing.matched = matched;
                    candidates.push_back(missing);
                }
            }
        }

        if (!candidates.empty()) {
            auto best = candidates.front();
            for (const auto& candidate : candidates) {
                if (candidate.matched > best.matched) best = candidate;
            }
            return Move<char>(best.row, best.col, best.letter);
        }

        auto moves = get_valid_moves(' ');
        if (moves.empty()) return std::nullopt;

        static thread_local std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<std::size_t> dist(0, moves.size() - 1);
        return moves[dist(rng)];
    }
};

class WordTicTacToeRandomPlayer : public Player<char> {
private:
    std::mt19937 rng{std::random_device{}()};

public:
    WordTicTacToeRandomPlayer(const std::string& name, char symbol)
        : Player<char>(name, symbol, PlayerType::RANDOM) {}

    std::optional<Move<char>> choose_move() override {
        const Board<char>* current_board = this->get_board_ptr();
        if (!current_board) return std::nullopt;

        auto moves = current_board->get_valid_moves(this->get_symbol());
        if (moves.empty()) return std::nullopt;

        std::uniform_int_distribution<std::size_t> distribution(0, moves.size() - 1);
        return moves[distribution(rng)];
    }
};

class WordTicTacToeAIPlayer : public Player<char> {
public:
    WordTicTacToeAIPlayer(const std::string& name, char symbol)
        : Player<char>(name, symbol, PlayerType::AI) {}

    std::optional<Move<char>> choose_move() override {
        const auto* word_board =
            dynamic_cast<const WordTicTacToeBoard*>(this->get_board_ptr());

        if (!word_board) return std::nullopt;
        return word_board->choose_ai_move();
    }
};

class WordTicTacToeUI : public ConsoleUI<char> {
private:
    std::string prompt_player_name(const std::string& prompt) {
        std::string name;

        while (name.empty()) {
            std::cout << prompt;
            std::getline(std::cin >> std::ws, name);

            if (name.empty()) {
                std::cout << "Name cannot be empty. Try again.\n";
            }
        }

        return name;
    }

public:
    WordTicTacToeUI() : ConsoleUI<char>(3) {}

    std::array<std::shared_ptr<Player<char>>, 2> setup_players() override {
        std::array<std::shared_ptr<Player<char>>, 2> players;

        constexpr char PLAYER_ONE_SYMBOL = 'X';
        constexpr char PLAYER_TWO_SYMBOL = 'O';

        int mode = 0;

        std::cout << "\nChoose Game Type:\n"
                  << "1. Human vs Human\n"
                  << "2. Random Computer\n"
                  << "3. Smart AI\n"
                  << "Enter your choice: ";

        while (!(std::cin >> mode) || mode < 1 || mode > 3) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Please enter 1, 2, or 3: ";
        }

        // Player 1 is always the human player.
        const std::string human_name =
            prompt_player_name("Enter your name: ");

        players[0] = std::make_shared<Player<char>>(
            human_name, PLAYER_ONE_SYMBOL, PlayerType::HUMAN
        );

        if (mode == 1) {
            // Human vs Human: ask for the second human's name only.
            const std::string second_human_name =
                prompt_player_name("Enter Player 2 name: ");

            players[1] = std::make_shared<Player<char>>(
                second_human_name, PLAYER_TWO_SYMBOL, PlayerType::HUMAN
            );
        } else if (mode == 2) {
            // Random Computer: its name is assigned automatically.
            players[1] = std::make_shared<WordTicTacToeRandomPlayer>(
                "Random Computer", PLAYER_TWO_SYMBOL
            );
        } else {
            // Smart AI: its name is assigned automatically.
            players[1] = std::make_shared<WordTicTacToeAIPlayer>(
                "Smart AI", PLAYER_TWO_SYMBOL
            );
        }

        std::cout << "\nGame Starting!\n"
                  << players[0]->get_name() << " (X) vs "
                  << players[1]->get_name() << " (O)\n\n";

        return players;
    }

    std::optional<Move<char>> get_human_move(
        const Player<char>& player
    ) override {
        int row, col;
        char letter;

        std::cout << player.get_name()
                  << " (" << player.get_symbol()
                  << "), enter row, column and letter"
                  << " (example: 1 2 A): ";

        if (!(std::cin >> row >> col >> letter)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return std::nullopt;
        }

        letter = static_cast<char>(
            std::toupper(static_cast<unsigned char>(letter))
        );

        return Move<char>(row, col, letter);
    }
};

} // namespace bgf
