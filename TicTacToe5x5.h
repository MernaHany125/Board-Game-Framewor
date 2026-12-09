#pragma once

#include "BoardGame_Framework.h"

#include <algorithm>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace bgf {

    // ======================= Board =======================
    class TicTacToe5x5Board : public Board<char> {
    public:
        // عدد تسلسلات ال 3 المتتالية للرمز (أفقي - رأسي - قطري)
        int count_sequences(char s) const {
            static const int dx[4] = { 0, 1, 1, 1 };
            static const int dy[4] = { 1, 0, 1, -1 };
            int count = 0;
            for (int i = 0; i < rows; ++i)
                for (int j = 0; j < columns; ++j)
                    for (int d = 0; d < 4; ++d) {
                        bool ok = true;
                        for (int k = 0; k < 3; ++k) {
                            int a = i + dx[d] * k;
                            int b = j + dy[d] * k;
                            if (!in_bounds(a, b) || board[a][b] != s) { ok = false; break; }
                        }
                        if (ok) ++count;
                    }
            return count;
        }

        static char other(char s) { return s == 'X' ? 'O' : 'X'; }

        TicTacToe5x5Board() : Board<char>(5, 5, ' ') {}

        bool update_board(const Move<char>& move) override {
            int x = move.get_x();
            int y = move.get_y();
            if (!in_bounds(x, y) || board[x][y] != ' ' || n_moves >= 24) return false;
            board[x][y] = move.get_symbol();
            ++n_moves;
            return true;
        }

        bool undo_move(const Move<char>& move) override {
            int x = move.get_x();
            int y = move.get_y();
            if (!in_bounds(x, y) || board[x][y] == ' ') return false;
            board[x][y] = ' ';
            --n_moves;
            return true;
        }

        std::unique_ptr<Board<char>> clone() const override {
            return std::make_unique<TicTacToe5x5Board>(*this);
        }

        // اللعبة بتخلص بعد 24 حركة، واللي معاه تسلسلات أكتر بيكسب
        bool is_win(const Player<char>& player) const override {
            if (n_moves < 24) return false;
            char s = player.get_symbol();
            return count_sequences(s) > count_sequences(other(s));
        }

        bool is_lose(const Player<char>& player) const override {
            if (n_moves < 24) return false;
            char s = player.get_symbol();
            return count_sequences(s) < count_sequences(other(s));
        }

        bool is_draw(const Player<char>& player) const override {
            if (n_moves < 24) return false;
            char s = player.get_symbol();
            return count_sequences(s) == count_sequences(other(s));
        }

        std::vector<Move<char>> get_valid_moves(char symbol) const override {
            std::vector<Move<char>> moves;
            if (n_moves >= 24) return moves;
            for (int i = 0; i < rows; ++i)
                for (int j = 0; j < columns; ++j)
                    if (board[i][j] == ' ')
                        moves.emplace_back(i, j, symbol);
            return moves;
        }
    };

    // ======================= Smart AI =======================
    // Minimax مع Alpha-Beta بعمق محدود (اللعبة كبيرة فمش ممكن نحلها كلها)
    class TicTacToe5x5AI : public Player<char> {
    private:
        int depth;

        int evaluate(const TicTacToe5x5Board& b, char me) const {
            return b.count_sequences(me) - b.count_sequences(TicTacToe5x5Board::other(me));
        }

        int minimax(TicTacToe5x5Board& b, int d, int alpha, int beta, bool maximizing, char me) const {
            char turn = maximizing ? me : TicTacToe5x5Board::other(me);
            auto moves = b.get_valid_moves(turn);
            if (d == 0 || moves.empty()) return evaluate(b, me);

            if (maximizing) {
                int best = std::numeric_limits<int>::min();
                for (auto& m : moves) {
                    b.update_board(m);
                    best = std::max(best, minimax(b, d - 1, alpha, beta, false, me));
                    b.undo_move(m);
                    alpha = std::max(alpha, best);
                    if (beta <= alpha) break;
                }
                return best;
            }
            int best = std::numeric_limits<int>::max();
            for (auto& m : moves) {
                b.update_board(m);
                best = std::min(best, minimax(b, d - 1, alpha, beta, true, me));
                b.undo_move(m);
                beta = std::min(beta, best);
                if (beta <= alpha) break;
            }
            return best;
        }

    public:
        TicTacToe5x5AI(std::string name, char symbol, int depth = 3)
            : Player<char>(name, symbol, PlayerType::AI), depth(depth) {}

        std::optional<Move<char>> choose_move() override {
            const Board<char>* real = this->get_board_ptr();
            if (!real) return std::nullopt;

            auto copy = real->clone();
            auto* b = dynamic_cast<TicTacToe5x5Board*>(copy.get());
            if (!b) return std::nullopt;

            auto moves = b->get_valid_moves(symbol);
            if (moves.empty()) return std::nullopt;

            int bestScore = std::numeric_limits<int>::min();
            Move<char> bestMove = moves[0];
            for (auto& m : moves) {
                b->update_board(m);
                int score = minimax(*b, depth - 1,
                    std::numeric_limits<int>::min(), std::numeric_limits<int>::max(),
                    false, symbol);
                b->undo_move(m);
                if (score > bestScore) { bestScore = score; bestMove = m; }
            }
            return bestMove;
        }
    };

    // ======================= UI (X أخضر - O أحمر) =======================
    class TicTacToe5x5UI : public ConsoleUI<char> {
    private:
        static std::string colored(char c) {
            if (c == 'X') return "\033[1;32mX\033[0m";
            if (c == 'O') return "\033[1;31mO\033[0m";
            return std::string(1, c);
        }

    public:
        TicTacToe5x5UI() : ConsoleUI<char>(3) {
#ifdef _WIN32
            HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD mode = 0;
            if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode))
                SetConsoleMode(h, mode | 0x0004); // تفعيل ألوان ANSI
#endif
        }

        void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override {
            int rows = static_cast<int>(matrix.size());
            int cols = static_cast<int>(matrix[0].size());

            std::cout << "\n    ";
            for (int j = 0; j < cols; ++j)
                std::cout << std::setw(cell_width + 1) << j;
            std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";

            for (int i = 0; i < rows; ++i) {
                std::cout << std::setw(2) << i << " |";
                for (int j = 0; j < cols; ++j)
                    std::cout << "  " << colored(matrix[i][j]) << " |";
                std::cout << "\n   " << std::string((cell_width + 2) * cols, '-') << "\n";
            }
            std::cout << std::endl;
        }

        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override {
            std::array<std::shared_ptr<Player<char>>, 2> players;

            std::cout << "Who do you want to play against?\n"
                << "1. Human\n"
                << "2. Random Computer\n"
                << "3. Smart AI\n> ";
            int choice = 0;
            while (!(std::cin >> choice) || choice < 1 || choice > 3) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Invalid choice. Enter 1, 2, or 3: ";
            }

            std::string name1 = prompt_player_name("your");
            players[0] = std::make_shared<Player<char>>(name1, 'X', PlayerType::HUMAN);

            if (choice == 1) {
                std::string name2 = prompt_player_name("the second player");
                players[1] = std::make_shared<Player<char>>(name2, 'O', PlayerType::HUMAN);
            }
            else if (choice == 2) {
                players[1] = std::make_shared<RandomPlayer<char>>("Random Computer", 'O');
                std::cout << "Random Computer is playing against you.\n";
            }
            else {
                players[1] = std::make_shared<TicTacToe5x5AI>("Smart AI", 'O');
                std::cout << "Smart AI is playing against you.\n";
            }
            return players;
        }

        std::optional<Move<char>> get_human_move(const Player<char>& player) override {
            std::cout << player.get_name() << " enter row and column (0-4): ";
            int x, y;
            if (!(std::cin >> x >> y)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                return std::nullopt;
            }
            return Move<char>(x, y, player.get_symbol());
        }
    };

} // namespace bgf
