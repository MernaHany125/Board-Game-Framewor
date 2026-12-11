#pragma once
// Shared code for the X/O games #7, #8, #10: a grid board, one Smart AI and one console UI.

#include "BoardGame_Framework.h"
#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdlib>

namespace bgf {

    inline char other(char s) { return s == 'X' ? 'O' : 'X'; }

    // Calls f(cells) for every straight line of `len` cells: rows, columns and both diagonals.
    template <class F>
    void for_each_line(const std::vector<std::vector<char>>& g, int len, F f) {
        const int R = g.size(), C = g[0].size(), dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
        for (int r = 0; r < R; r++)
            for (int c = 0; c < C; c++)
                for (auto& d : dirs) {
                    int er = r + (len - 1) * d[0], ec = c + (len - 1) * d[1];
                    if (er < 0 || er >= R || ec < 0 || ec >= C) continue;
                    std::string cells;
                    for (int k = 0; k < len; k++) cells += g[r + k * d[0]][c + k * d[1]];
                    f(cells);
                }
    }

    /**
     * Board where players drop X/O on empty '.' cells; `len` in a line wins,
     * no empty cell left = draw. Any other char (e.g. '#') is a blocked cell.
     */
    class GridBoard : public Board<char> {
    protected:
        int len;

    public:
        static constexpr char BLANK = '.';

        GridBoard(int rows, int cols, int len) : Board<char>(rows, cols, BLANK), len(len) {}

        bool update_board(const Move<char>& m) override {
            int x = m.get_x(), y = m.get_y();
            char s = std::toupper(m.get_symbol());
            if (!in_bounds(x, y) || board[x][y] != BLANK || (s != 'X' && s != 'O')) return false;
            board[x][y] = s;
            n_moves++;
            return true;
        }

        bool undo_move(const Move<char>& m) override {
            board[m.get_x()][m.get_y()] = BLANK;
            n_moves--;
            return true;
        }

        bool is_win(const Player<char>& p) const override {
            bool won = false;
            for_each_line(board, len, [&](const std::string& cells) {
                won |= std::count(cells.begin(), cells.end(), p.get_symbol()) == len;
            });
            return won;
        }

        bool is_draw(const Player<char>& p) const override {
            return get_valid_moves(p.get_symbol()).empty() && !is_win(p);
        }

        std::vector<Move<char>> get_valid_moves(char s) const override {
            std::vector<Move<char>> moves;
            for (int r = 0; r < rows; r++)
                for (int c = 0; c < columns; c++)
                    if (board[r][c] == BLANK) moves.emplace_back(r, c, s);
            return moves;
        }
    };

    /**
     * Smart AI for any Board<char>: minimax with alpha-beta pruning on a clone()
     * of the board (update_board / undo_move). At the depth limit it scores every
     * open line of `len` cells: 1, 10, 100 ... for 1, 2, 3 ... marks in it.
     */
    class SmartAI : public Player<char> {
        int len, depth;
        Player<char> opp;
        std::mt19937 rng{ std::random_device{}() };

        int evaluate(const Board<char>& b) const {
            int score = 0;
            for_each_line(b.get_board_matrix(), len, [&](const std::string& cells) {
                int mine = std::count(cells.begin(), cells.end(), symbol);
                int theirs = std::count(cells.begin(), cells.end(), opp.get_symbol());
                int blank = std::count(cells.begin(), cells.end(), GridBoard::BLANK);
                if (mine + theirs + blank < len) return;          // line blocked by '#'
                static const int weight[] = { 0, 1, 10, 100, 1000 };
                if (!theirs) score += weight[mine];
                if (!mine)   score -= weight[theirs];
            });
            return score;
        }

        int search(Board<char>& b, int d, int alpha, int beta, bool my_turn) const {
            if (b.is_win(*this)) return 1000000 + d;              // + d: prefer faster wins
            if (b.is_win(opp)) return -1000000 - d;
            auto moves = b.get_valid_moves(my_turn ? symbol : opp.get_symbol());
            if (d == 0 || moves.empty()) return evaluate(b);

            for (auto& m : moves) {
                b.update_board(m);
                int v = search(b, d - 1, alpha, beta, !my_turn);
                b.undo_move(m);
                if (my_turn) alpha = std::max(alpha, v);
                else         beta = std::min(beta, v);
                if (alpha >= beta) break;                          // prune
            }
            return my_turn ? alpha : beta;
        }

    public:
        SmartAI(std::string name, char s, int len, int depth)
            : Player<char>(name, s, PlayerType::AI), len(len), depth(depth), opp("", other(s), PlayerType::AI) {}

        std::optional<Move<char>> choose_move() override {
            auto b = boardPtr->clone();                            // never touch the real board
            auto moves = b->get_valid_moves(symbol);
            std::shuffle(moves.begin(), moves.end(), rng);         // vary play between equal moves
            std::optional<Move<char>> best;
            int alpha = INT_MIN;
            for (auto& m : moves) {
                b->update_board(m);
                int v = search(*b, depth - 1, alpha, INT_MAX, false);
                b->undo_move(m);
                if (!best || v > alpha) { alpha = v; best = m; }
            }
            return best;
        }
    };

    // Console UI for X/O games: sets up Human / Random / Smart AI players, reads "row col".
    class XOConsoleUI : public ConsoleUI<char> {
        int len, depth;

    protected:
        // Reads n ints; nullopt on bad input (engine then says "Invalid move"), exits on EOF.
        static std::optional<std::vector<int>> read_ints(const std::string& prompt, int n) {
            std::cout << prompt;
            std::vector<int> v(n);
            for (int& x : v)
                if (!(std::cin >> x)) {
                    if (std::cin.eof()) std::exit(0);
                    std::cin.clear();
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    return std::nullopt;
                }
            return v;
        }

    public:
        XOConsoleUI(int len, int depth) : ConsoleUI<char>(1), len(len), depth(depth) {}

        std::array<std::shared_ptr<Player<char>>, 2> setup_players() override {
            std::array<std::shared_ptr<Player<char>>, 2> p;
            for (int i = 0; i < 2; i++) {
                char s = "XO"[i];
                std::string label = "Player " + std::to_string(i + 1) + " (" + s + ")";
                PlayerType t = prompt_player_type(label);
                if (t == PlayerType::HUMAN) p[i] = std::make_shared<Player<char>>(prompt_player_name(label), s, t);
                else if (t == PlayerType::AI) p[i] = std::make_shared<SmartAI>("Smart AI " + label, s, len, depth);
                else p[i] = std::make_shared<RandomPlayer<char>>("Random " + label, s);
            }
            return p;
        }

        std::optional<Move<char>> get_human_move(const Player<char>& p) override {
            auto v = read_ints(p.get_name() + ", enter row col: ", 2);
            if (!v) return std::nullopt;
            return Move<char>((*v)[0], (*v)[1], p.get_symbol());
        }
    };

} // namespace bgf
