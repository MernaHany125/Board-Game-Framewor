// Tests for games #7 (4x4), #8 (Pyramid), #10 (Obstacles).
// Build & run from the project folder:
//   g++ -std=c++17 -I. tests/test_games.cpp -o test_games && ./test_games
#include "FourByFour.h"
#include "Pyramid.h"
#include "Obstacles.h"
#include <iostream>

using namespace bgf;
using namespace std;

static int passed = 0, failed = 0;
#define CHECK(cond) do { if (cond) passed++; else { failed++; \
    cout << "FAIL line " << __LINE__ << ": " #cond "\n"; } } while (0)

static Player<char> X("X", 'X', PlayerType::HUMAN), O("O", 'O', PlayerType::HUMAN);

static int count_cells(const Board<char>& b, char c) {
    int n = 0;
    for (auto& row : b.get_board_matrix()) n += count(row.begin(), row.end(), c);
    return n;
}

// Asks a Smart AI for its move on board b
static Move<char> ai_move(const Board<char>& b, char s, int len, int depth) {
    SmartAI ai("AI", s, len, depth);
    ai.set_board_ptr(&b);
    return *ai.choose_move();
}

// Plays full games through the real GameEngine; returns how many games the Smart AI lost
template <class B>
static int ai_losses_vs_random(int games, int len, int depth) {
    int losses = 0;
    for (int g = 0; g < games; g++) {
        auto ai = make_shared<SmartAI>("AI", g % 2 ? 'O' : 'X', len, depth);
        auto rnd = make_shared<RandomPlayer<char>>("Random", g % 2 ? 'X' : 'O');
        array<shared_ptr<Player<char>>, 2> p = g % 2 ? array<shared_ptr<Player<char>>, 2>{ rnd, ai }
                                                     : array<shared_ptr<Player<char>>, 2>{ ai, rnd };
        GameEngine<char> e(make_shared<B>(), p);
        while (e.get_status() == GameStatus::IN_PROGRESS)
            if (!e.step_ai()) break;
        if (e.get_status() == GameStatus::IN_PROGRESS) { losses++; continue; }  // stuck = failure
        if (e.get_status() == GameStatus::WIN && e.get_status_message() == "Random wins!") losses++;
    }
    return losses;
}

static void test_four_by_four() {
    FourByFourBoard b;
    // Start: row 0 = O X O X, row 3 = X O X O
    CHECK(b.get_cell(0, 1) == 'X' && b.get_cell(3, 0) == 'X' && b.get_cell(0, 0) == 'O');
    CHECK(b.get_valid_moves('X').size() == 4);                       // each X can only step inward
    CHECK(!b.update_board(Move<char>(1, 1, 'X')));                    // no origin -> rejected
    CHECK(!b.update_board(Move<char>(1, 0, 'X', 0, 1)));              // diagonal step
    CHECK(!b.update_board(Move<char>(1, 0, 'X', 0, 0)));              // moving opponent's token
    CHECK(!b.update_board(Move<char>(2, 1, 'X', 0, 1)));              // two steps (jump)
    CHECK(!b.update_board(Move<char>(0, 2, 'X', 0, 1)));              // target occupied
    CHECK(b.update_board(Move<char>(1, 1, 'X', 0, 1)));               // legal step down
    CHECK(b.get_cell(1, 1) == 'X' && b.get_cell(0, 1) == '.' && b.get_n_moves() == 1);
    CHECK(b.undo_move(Move<char>(1, 1, 'X', 0, 1)));
    CHECK(b.get_cell(0, 1) == 'X' && b.get_cell(1, 1) == '.' && b.get_n_moves() == 0);

    // X threatens row 1: X at (1,1),(1,3) and (2,2) can step up into (1,2)
    FourByFourBoard t;
    t.update_board(Move<char>(1, 1, 'X', 0, 1)); t.update_board(Move<char>(1, 0, 'O', 0, 0));
    t.update_board(Move<char>(1, 3, 'X', 0, 3)); t.update_board(Move<char>(2, 0, 'O', 1, 0));
    t.update_board(Move<char>(2, 2, 'X', 3, 2));
    CHECK(!t.is_win(X) && !t.is_draw(X));
    Move<char> m = ai_move(t, 'O', 3, 6);                             // O must block (0,2)->(1,2)
    CHECK(m.get_x() == 1 && m.get_y() == 2);

    t.update_board(Move<char>(2, 1, 'O', 2, 0));                      // O ignores the threat
    m = ai_move(t, 'X', 3, 6);                                        // X must win with (2,2)->(1,2)
    CHECK(m.get_x() == 1 && m.get_y() == 2 && *m.get_origin() == make_pair(2, 2));
    t.update_board(m);
    CHECK(t.is_win(X) && !t.is_win(O));

    // Draw rule: 100 moves with no winner
    FourByFourBoard d;
    for (int i = 0; i < 50; i++) {
        d.update_board(Move<char>(1, 1, 'X', 0, 1)); d.update_board(Move<char>(0, 1, 'X', 1, 1));
    }
    CHECK(d.get_n_moves() == 100 && d.is_draw(X));

    CHECK(ai_losses_vs_random<FourByFourBoard>(20, 3, 6) == 0);
}

static void test_pyramid() {
    PyramidBoard b;
    CHECK(b.get_valid_moves('X').size() == 9);                        // 1 + 3 + 5 cells
    CHECK(!b.update_board(Move<char>(0, 0, 'X')));                    // outside pyramid
    CHECK(!b.update_board(Move<char>(1, 4, 'X')));                    // outside pyramid
    CHECK(!b.update_board(Move<char>(5, 5, 'X')));                    // out of bounds
    CHECK(b.update_board(Move<char>(0, 2, 'X')));
    CHECK(!b.update_board(Move<char>(0, 2, 'O')));                    // occupied
    CHECK(b.get_display_matrix()[0][0] == ' ');                       // blocked cells hidden

    auto wins = [](vector<pair<int, int>> cells) {
        PyramidBoard p;
        for (auto [r, c] : cells) p.update_board(Move<char>(r, c, 'O'));
        return p.is_win(O);
    };
    CHECK(wins({ {0, 2}, {1, 3}, {2, 4} }));                          // diagonal (picture "O's win")
    CHECK(wins({ {0, 2}, {1, 1}, {2, 0} }));                          // other diagonal
    CHECK(wins({ {0, 2}, {1, 2}, {2, 2} }));                          // vertical
    CHECK(wins({ {1, 1}, {1, 2}, {1, 3} }));                          // middle row
    CHECK(wins({ {2, 2}, {2, 3}, {2, 4} }));                          // base row
    CHECK(!wins({ {2, 0}, {1, 1}, {2, 2} }));                         // not a line
    CHECK(!wins({ {1, 1}, {2, 1} }));                                 // only 2

    // Full board, no line -> draw
    PyramidBoard d;
    const int cells[9][3] = { {0,2,'X'},{1,1,'O'},{1,2,'X'},{1,3,'O'},{2,0,'O'},
                              {2,1,'X'},{2,2,'O'},{2,3,'X'},{2,4,'X'} };
    for (auto& c : cells) d.update_board(Move<char>(c[0], c[1], (char)c[2]));
    CHECK(!d.is_win(X) && !d.is_win(O) && d.is_draw(X));

    // AI takes the win: X at (2,0),(2,1) -> (2,2)
    PyramidBoard w;
    w.update_board(Move<char>(2, 0, 'X')); w.update_board(Move<char>(0, 2, 'O'));
    w.update_board(Move<char>(2, 1, 'X')); w.update_board(Move<char>(1, 3, 'O'));
    Move<char> m = ai_move(w, 'X', 3, 9);
    CHECK(m.get_x() == 2 && m.get_y() == 2);
    // AI as O blocks: X at (2,2),(2,3) and O to move must stop (2,4) or (2,1)...
    PyramidBoard bl;
    bl.update_board(Move<char>(1, 2, 'X')); bl.update_board(Move<char>(2, 0, 'O'));
    bl.update_board(Move<char>(2, 2, 'X'));                           // X threatens (0,2)
    m = ai_move(bl, 'O', 3, 9);
    CHECK(m.get_x() == 0 && m.get_y() == 2);

    CHECK(ai_losses_vs_random<PyramidBoard>(50, 3, 9) == 0);
}

static void test_obstacles() {
    ObstaclesBoard b;
    CHECK(b.update_board(Move<char>(0, 0, 'X')));
    CHECK(count_cells(b, '#') == 0);                                   // half a round: no obstacles
    CHECK(b.update_board(Move<char>(0, 1, 'O')));
    CHECK(count_cells(b, '#') == 2);                                   // full round: 2 obstacles
    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 6; c++)
            if (b.get_cell(r, c) == '#') CHECK(!b.update_board(Move<char>(r, c, 'X')));  // blocked
    CHECK(b.get_cell(0, 0) == 'X' && b.get_cell(0, 1) == 'O');         // obstacles never cover marks

    // Win rules on a clone (no random obstacles)
    auto w = ObstaclesBoard().clone();
    for (int c = 0; c < 3; c++) w->update_board(Move<char>(2, c, 'X'));
    CHECK(!w->is_win(X));                                              // 3 is not enough
    w->update_board(Move<char>(2, 3, 'X'));
    CHECK(w->is_win(X) && count_cells(*w, '#') == 0);                  // 4 wins, clone spawns nothing
    auto diag = ObstaclesBoard().clone();
    for (int k = 0; k < 4; k++) diag->update_board(Move<char>(k + 1, 4 - k, 'O'));
    CHECK(diag->is_win(O));                                            // anti-diagonal

    // Fill the board: draw when no empty cells (obstacles count as filled)
    ObstaclesBoard full;
    int moves = 0;
    while (!full.get_valid_moves('X').empty()) {
        auto mv = full.get_valid_moves(moves % 2 ? 'O' : 'X');
        full.update_board(mv[0]);
        moves++;
    }
    CHECK(full.get_valid_moves('X').empty() && moves < 36);           // obstacles took some cells

    // AI takes a win / blocks a 3-in-a-row
    auto a = ObstaclesBoard().clone();
    for (int c = 0; c < 3; c++) a->update_board(Move<char>(5, c, 'X'));
    a->update_board(Move<char>(0, 0, 'O'));
    Move<char> m = ai_move(*a, 'X', 4, 4);
    CHECK(m.get_x() == 5 && m.get_y() == 3);                           // completes the row
    m = ai_move(*a, 'O', 4, 4);
    CHECK(m.get_x() == 5 && m.get_y() == 3);                           // O blocks it

    CHECK(ai_losses_vs_random<ObstaclesBoard>(10, 4, 4) == 0);
}

int main() {
    test_four_by_four();
    test_pyramid();
    test_obstacles();
    cout << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}
