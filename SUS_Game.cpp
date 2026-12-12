#include "SUS_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== SUS_Board ====================

SUS_Board::SUS_Board()
    : bgf::Board<char>(3, 3, BLANK), score_p1(0), score_p2(0) {
}

bool SUS_Board::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    int points = count_sus(x, y);
    if (sym == 'S') {
        score_p1 += points;
    } else {
        score_p2 += points;
    }
    return true;
}

bool SUS_Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }
     int points = count_sus(x, y);
    if (sym == 'S') {
        score_p1 -= points;
    } else {
        score_p2 -= points;
    }
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int SUS_Board::count_sus(int row, int col) const {
int count = 0;
char c = board[row][col];

int dr[4] = {0, 1, 1, 1};
int dc[4] = {1, 0, 1, -1};

for (int k = 0; k < 4; k++) {
    int prev_row = row - dr[k];  // row of the cell before
    int prev_col = col - dc[k];   // col of the cell before
    int next_row = row + dr[k];   // row of the cell after
    int next_col = col + dc[k];   // col of the cell after
    if (in_bounds(prev_row, prev_col) && in_bounds(next_row, next_col) &&c == 'U' && board[prev_row][prev_col] == 'S' &&board[next_row][next_col] == 'S') {
    count++;
} 
    int prev2_row = row - 2*dr[k];  // 2row of the cell before
    int prev2_col = col - 2*dc[k];   // 2col of the cell before
    int next2_row = row + 2*dr[k];   // 2row of the cell after
    int next2_col = col + 2*dc[k];   // 2col of the cell after
    if (in_bounds(next_row, next_col) && in_bounds(next2_row, next2_col) &&c == 'S' && board[next_row][next_col] == 'U' &&board[next2_row][next2_col] == 'S') {
    count++;
} 
    if (in_bounds(prev2_row, prev2_col) && in_bounds(prev_row, prev_col) &&c == 'S' && board[prev_row][prev_col] == 'U' &&board[prev2_row][prev2_col] == 'S') {
    count++;
} 
}

return count;
}

//////////////////////////*is win,is lose,is draw,clone,get_valid_moves*////////////////////////////

bool SUS_Board::is_win(const bgf::Player<char>& player) const {
     char s = player.get_symbol();
     int my_score, opp_score;
    if (s == 'S') {
        my_score = score_p1;
        opp_score = score_p2;
    } else {
        my_score = score_p2;
        opp_score = score_p1;
    }
    return n_moves == rows * columns && my_score > opp_score;
}
bool SUS_Board::is_lose(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    int my_score, opp_score;
    if (s == 'S') {
        my_score = score_p1;
        opp_score = score_p2;
    } else {
        my_score = score_p2;
        opp_score = score_p1;
    }
    return n_moves == rows * columns && my_score < opp_score;
}
bool SUS_Board::is_draw(const bgf::Player<char>& player) const {
    char s = player.get_symbol();
    int my_score, opp_score;
    if (s == 'S') {
        my_score = score_p1;
        opp_score = score_p2;
    } else {
        my_score = score_p2;
        opp_score = score_p1;
    }
    return n_moves == rows * columns && my_score == opp_score;
}
std::unique_ptr<bgf::Board<char>> SUS_Board::clone() const {
    return std::make_unique<SUS_Board>(*this);
}

std::vector<bgf::Move<char>> SUS_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
//////////////////////////*console*////////////////////////////

    SUS_ConsoleUI::SUS_ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUS_ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUS_MinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player S", 'S'),
        create_player("Player U", 'U')
    };
}

std::optional<bgf::Move<char>> SUS_ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

//////////////////////////*minimax*////////////////////////////

    SUS_MinimaxPlayer::SUS_MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char SUS_MinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUS_MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 10;
    if (sim_board.is_draw(self_probe)) return 0;

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> SUS_MinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}