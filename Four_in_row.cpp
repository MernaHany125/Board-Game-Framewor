#include "Four in row.h"
#include <algorithm>
#include <iostream>
#include <limits>
/*/////////////////////////////four board//////////////////////////////////*/
Four_Board::Four_Board()
    : bgf::Board<char>(6, 7, BLANK) {
}

    //////////////////////////*is win,is draw,get free row/////////////////////////*/

bool Four_Board::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    // Directions: horizontal, vertical, diagonal, anti-diagonal
    int dr[4] = {0, 1, 1, 1};
    int dc[4] = {1, 0, 1, -1};

    for (int r = 0; r < 6; ++r) {
        for (int c = 0; c < 7; ++c) {
            for (int k = 0; k < 4; ++k) {

                // Last cell of the line starting at (r, c)
                int last_row = r + 3 * dr[k];
                int last_col = c + 3 * dc[k];

                // Skip this direction if the line goes outside the board
                if (!in_bounds(last_row, last_col)) continue;

                // Count how many of the 4 cells belong to the player
                int count = 0;
                for (int i = 0; i < 4; ++i) {
                    int rr = r + i * dr[k];
                    int cc = c + i * dc[k];
                    if (board[rr][cc] == s) {
                        ++count;
                    }
                }

                if (count == 4) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool Four_Board::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows*columns && !is_win(player);
}

int Four_Board::get_free_row(int col) const {
    if (col < 0 || col >= columns) {
        return -1;
    }

    for (int i = rows - 1; i >= 0; --i) {
        if (board[i][col] == BLANK) {
            return i;
        }
    }

    return -1;
}

bool Four_Board::update_board(const bgf::Move<char>& move) {
 int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || get_free_row(y) != x) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

////////////////////////////////*undo move, get valid ,clone////////////////////////////////*/

bool Four_Board::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> Four_Board::clone() const {
    return std::make_unique<Four_Board>(*this);
}

std::vector<bgf::Move<char>> Four_Board::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(columns);
    for(int i=0;i<columns;i++){
        int row= get_free_row(i);
        if (row!=-1){
            moves.emplace_back( row , i , symbol );
        }
    }
    return moves;
}

  

  //////////////////////////*Four_ConsoleUI , four_MinimaxPlayer*///////////////////////////////

  Four_MinimaxPlayer::Four_MinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char Four_MinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int Four_MinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 10 - depth;
    if (depth >= 5) return 0;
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
 
std::optional<bgf::Move<char>> Four_MinimaxPlayer::choose_move() {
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

/*ConsoleUI*/

Four_ConsoleUI::Four_ConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> Four_ConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<Four_MinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> Four_ConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter column (0 to 6): ";

    while (!(std::cin >> col) || col < 0 || col > 6 ) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter a number between 0 and 6: ";
    }
    const Four_Board* b = dynamic_cast<const Four_Board*>(player.get_board_ptr());
    int row = b->get_free_row(col);
    if (row == -1) return std::nullopt;
    return bgf::Move<char>(row, col, player.get_symbol());
}


