#include "Numerical.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

using namespace std;

namespace bgf {

    // ---------------- NumericalBoard ----------------

    NumericalBoard::NumericalBoard() : Board<int>(3, 3, 0) {}

    bool NumericalBoard::is_used(int number) const {
        return number >= 1 && number <= 9 && used[number];
    }

    bool NumericalBoard::update_board(const Move<int>& move) {
        int r = move.get_x();
        int c = move.get_y();
        int num = move.get_symbol();

        if (!in_bounds(r, c)) return false;          // outside the board
        if (board[r][c] != 0) return false;          // cell already taken
        if (num < 1 || num > 9) return false;        // only 1..9 allowed
        if (used[num]) return false;                 // each number only once

        // Player 1 (odd) moves on even move counts, Player 2 (even) on odd counts
        bool num_is_odd = (num % 2 == 1);
        if (num_is_odd != odd_turn()) return false;  // wrong parity for this turn

        board[r][c] = num;
        used[num] = true;
        n_moves++;
        return true;
    }

    bool NumericalBoard::line_is_15(int r1, int c1, int r2, int c2, int r3, int c3) const {
        int a = board[r1][c1], b = board[r2][c2], c = board[r3][c3];
        // All three cells must be filled, and their sum must be exactly 15
        return a != 0 && b != 0 && c != 0 && a + b + c == 15;
    }

    // The engine calls is_win right after the active player's move,
    // so any line summing to 15 was completed by that player.
    bool NumericalBoard::is_win(const Player<int>&) const {
        for (int i = 0; i < 3; i++) {
            if (line_is_15(i, 0, i, 1, i, 2)) return true;   // row i
            if (line_is_15(0, i, 1, i, 2, i)) return true;   // column i
        }
        if (line_is_15(0, 0, 1, 1, 2, 2)) return true;       // main diagonal
        if (line_is_15(0, 2, 1, 1, 2, 0)) return true;       // anti diagonal
        return false;
    }

    bool NumericalBoard::is_draw(const Player<int>& player) const {
        return n_moves == 9 && !is_win(player);
    }

    vector<Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
        vector<Move<int>> moves;
        int parity = symbol % 2;                     // 1 -> odd numbers, 0 -> even numbers

        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                if (board[i][j] != 0) continue;
                for (int n = 1; n <= 9; n++) {
                    if (n % 2 == parity && !used[n])
                        moves.push_back(Move<int>(i, j, n));
                }
            }
        }
        return moves;
    }

    // ---------------- NumericalConsoleUI ----------------

    NumericalConsoleUI::NumericalConsoleUI() : ConsoleUI<int>(3) {}

    array<shared_ptr<Player<int>>, 2> NumericalConsoleUI::setup_players() {
        array<shared_ptr<Player<int>>, 2> players;
        const string labels[2] = { "Player 1 (odd: 1,3,5,7,9)", "Player 2 (even: 2,4,6,8)" };

        for (int i = 0; i < 2; i++) {
            int side = i + 1;                        // 1 = odd side, 2 = even side
            PlayerType type = prompt_player_type(labels[i]);

            if (type == PlayerType::HUMAN) {
                string name = prompt_player_name(labels[i]);
                players[i] = make_shared<Player<int>>(name, side, PlayerType::HUMAN);
            }
            else {
                // No smart AI for this group game, so both computer options play randomly
                string name = (i == 0) ? "Computer (odd)" : "Computer (even)";
                players[i] = make_shared<RandomPlayer<int>>(name, side);
            }
        }
        return players;
    }

    optional<Move<int>> NumericalConsoleUI::get_human_move(const Player<int>& player) {
        bool odd_side = (player.get_symbol() % 2 == 1);

        // Show the numbers this player can still use
        cout << player.get_name() << ", your available numbers: ";
        const auto* nb = dynamic_cast<const NumericalBoard*>(player.get_board_ptr());
        for (int n = odd_side ? 1 : 2; n <= 9; n += 2) {
            if (!nb || !nb->is_used(n)) cout << n << ' ';
        }
        cout << "\nEnter row, column (0-2) and number: ";

        int r, c, num;
        if (!(cin >> r >> c >> num)) {
            if (cin.eof()) {                         // input closed: stop instead of looping forever
                cout << "\nInput ended. Exiting.\n";
                exit(0);
            }
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return nullopt;                          // engine prints "Invalid move"
        }
        // Full validation (bounds, taken cell, parity, reuse) is done by the board
        return Move<int>(r, c, num);
    }

    void NumericalConsoleUI::display_board_matrix(const vector<vector<int>>& matrix) const {
        cout << "\n     0   1   2\n";
        cout << "   +---+---+---+\n";
        for (size_t i = 0; i < matrix.size(); i++) {
            cout << ' ' << i << " |";
            for (int v : matrix[i]) {
                if (v == 0) cout << " . |";
                else        cout << ' ' << v << " |";
            }
            cout << "\n   +---+---+---+\n";
        }
        cout << endl;
    }

} // namespace bgf
