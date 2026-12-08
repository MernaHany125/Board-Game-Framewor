#include "Memory.h"
#include <cctype>
#include <iostream>
#include <limits>
#include <string>

using namespace std;

namespace bgf {

    namespace {
        constexpr const char* BOLD_GREEN = "\033[1;32m";
        constexpr const char* RESET_COLOR = "\033[0m";
    }

    MemoryBoard::MemoryBoard() : Board<char>(3, 3, ' ') {}

    bool MemoryBoard::update_board(const Move<char>& move) {
        int r = move.get_x();
        int c = move.get_y();

        char sym = static_cast<char>(
            toupper(static_cast<unsigned char>(move.get_symbol()))
        );

        if (!in_bounds(r, c))
            return false;

        if (board[r][c] != ' ')
            return false;

        if (sym != 'X' && sym != 'O')
            return false;

        board[r][c] = sym;
        n_moves++;

        return true;
    }

    vector<vector<char>> MemoryBoard::get_display_matrix() const {
        vector<vector<char>> display(
            rows, vector<char>(columns, ' ')
        );

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (board[i][j] != ' ')
                    display[i][j] = '?';
                else
                    display[i][j] = static_cast<char>('1' + i * 3 + j);
            }
        }

        return display;
    }

    bool MemoryBoard::is_win(const Player<char>& player) const {
        char s = static_cast<char>(
            toupper(static_cast<unsigned char>(player.get_symbol()))
        );

        for (int i = 0; i < 3; i++) {
            if (board[i][0] == s &&
                board[i][1] == s &&
                board[i][2] == s)
                return true;

            if (board[0][i] == s &&
                board[1][i] == s &&
                board[2][i] == s)
                return true;
        }

        if (board[0][0] == s &&
            board[1][1] == s &&
            board[2][2] == s)
            return true;

        if (board[0][2] == s &&
            board[1][1] == s &&
            board[2][0] == s)
            return true;

        return false;
    }

    bool MemoryBoard::is_draw(const Player<char>& player) const {
        return n_moves == 9 && !is_win(player);
    }

    vector<Move<char>> MemoryBoard::get_valid_moves(char symbol) const {
        vector<Move<char>> moves;

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (board[i][j] == ' ')
                    moves.push_back(Move<char>(i, j, symbol));
            }
        }

        return moves;
    }

    MemoryConsoleUI::MemoryConsoleUI() : ConsoleUI<char>(3) {}

    array<shared_ptr<Player<char>>, 2>
    MemoryConsoleUI::setup_players() {
        array<shared_ptr<Player<char>>, 2> players;

        // 1. Ask for Player 1 (X) name
        string name1 = prompt_player_name("Player 1 (X)");
        players[0] = make_shared<Player<char>>(name1, 'X', PlayerType::HUMAN);

        // 2. Ask what opponent/mode Player 1 wants
        PlayerType mode = prompt_player_type("Player 1 (X)");

        if (mode == PlayerType::HUMAN) {
            string name2 = prompt_player_name("Player 2 (O)");
            players[1] = make_shared<Player<char>>(name2, 'O', PlayerType::HUMAN);
        }
        else if (mode == PlayerType::AI) {
            players[1] = make_shared<RandomPlayer<char>>("Smart AI", 'O');
        }
        else {
            players[1] = make_shared<RandomPlayer<char>>("Random Computer", 'O');
        }

        return players;
    }

    optional<Move<char>>
    MemoryConsoleUI::get_human_move(const Player<char>& player) {
        int choice;

        cout << player.get_name()
             << " (" << player.get_symbol()
             << "), choose a square (1-9): ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input! Enter a number.\n";
            return nullopt;
        }

        if (choice < 1 || choice > 9) {
            cout << "Invalid choice! Choose from 1 to 9.\n";
            return nullopt;
        }

        int r = (choice - 1) / 3;
        int c = (choice - 1) % 3;

        return Move<char>(r, c, player.get_symbol());
    }

    void MemoryConsoleUI::print_clean_board(const vector<vector<char>>& matrix) const {
        if (matrix.empty() || matrix[0].empty()) return;

        int rows = static_cast<int>(matrix.size());
        int cols = static_cast<int>(matrix[0].size());

        const string border = "+---+---+---+";

        cout << "\n" << border << "\n";
        for (int i = 0; i < rows; i++) {
            cout << "|";
            for (int j = 0; j < cols; j++) {
                char cell = matrix[i][j];
                cout << " ";
                if (cell == '?') {
                    cout << BOLD_GREEN << '?' << RESET_COLOR;
                } else {
                    cout << cell;
                }
                cout << " |";
            }
            cout << "\n" << border << "\n";
        }
        cout << "\n";
    }

} // namespace bgf
