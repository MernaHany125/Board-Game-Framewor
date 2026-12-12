#include "Misere_Game.h"

#include <algorithm>
#include <limits>
#include <utility>

// ==================== MisereBoard ====================

MisereBoard::MisereBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool MisereBoard::update_board(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    const char symbol = move.get_symbol();

    // Accept only X/O, coordinates inside the board, and empty cells.
    if (!in_bounds(x, y) ||
        (symbol != 'X' && symbol != 'O') ||
        board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;
    return true;
}

bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();

    // Do not erase another player's mark or an already empty cell.
    if (!in_bounds(x, y) ||
        board[x][y] == BLANK ||
        board[x][y] != move.get_symbol()) {
        return false;
    }

    board[x][y] = BLANK;
    if (n_moves > 0) {
        --n_moves;
    }
    return true;
}

bool MisereBoard::has_line(char symbol) const {
    for (int i = 0; i < 3; ++i) {
        // Check row i and column i.
        if ((board[i][0] == symbol &&
             board[i][1] == symbol &&
             board[i][2] == symbol) ||
            (board[0][i] == symbol &&
             board[1][i] == symbol &&
             board[2][i] == symbol)) {
            return true;
        }
    }

    // Check both diagonals.
    return (board[0][0] == symbol &&
            board[1][1] == symbol &&
            board[2][2] == symbol) ||
           (board[0][2] == symbol &&
            board[1][1] == symbol &&
            board[2][0] == symbol);
}

bool MisereBoard::is_win(const bgf::Player<char>&) const {
    // A player never wins by completing a line in Misere.
    return false;
}

bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    // The player who completes a line loses.
    return has_line(player.get_symbol());
}

bool MisereBoard::is_draw(const bgf::Player<char>&) const {
    // A full board with no line for either player is a draw.
    return n_moves == 9 && !has_line('X') && !has_line('O');
}

std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(static_cast<std::size_t>(std::max(0, 9 - n_moves)));

    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < columns; ++col) {
            if (board[row][col] == BLANK) {
                moves.emplace_back(row, col, symbol);
            }
        }
    }

    return moves;
}

// ==================== MisereMinimaxPlayer ====================

MisereMinimaxPlayer::MisereMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char MisereMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int MisereMinimaxPlayer::minimax(
    bgf::Board<char>& sim_board,
    int depth,
    bool is_maximizing
) const {
    bgf::Player<char> self_probe(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponent_probe(
        "Opponent", opponent_symbol(), bgf::PlayerType::HUMAN
    );

    // Terminal states are evaluated from the AI's point of view.
    if (sim_board.is_lose(self_probe)) {
        return depth - 10;       // AI made a line, so AI loses.
    }
    if (sim_board.is_lose(opponent_probe)) {
        return 10 - depth;       // Opponent made a line, so AI wins.
    }
    if (sim_board.is_draw(self_probe)) {
        return 0;
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();

        for (const auto& move : sim_board.get_valid_moves(symbol)) {
            if (!sim_board.update_board(move)) {
                continue;
            }

            const int score = minimax(sim_board, depth + 1, false);
            sim_board.undo_move(move);
            best_score = std::max(best_score, score);
        }

        return best_score;
    }

    int best_score = std::numeric_limits<int>::max();

    for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
        if (!sim_board.update_board(move)) {
            continue;
        }

        const int score = minimax(sim_board, depth + 1, true);
        sim_board.undo_move(move);
        best_score = std::min(best_score, score);
    }

    return best_score;
}

std::optional<bgf::Move<char>> MisereMinimaxPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (current_board == nullptr) {
        return std::nullopt;
    }

    // Search on a copy so the real game board is never modified.
    std::unique_ptr<bgf::Board<char>> simulation = current_board->clone();
    if (simulation == nullptr) {
        return std::nullopt;
    }

    const auto candidates = simulation->get_valid_moves(symbol);
    if (candidates.empty()) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : candidates) {
        if (!simulation->update_board(move)) {
            continue;
        }

        const int score = minimax(*simulation, 1, false);
        simulation->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}
