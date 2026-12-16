#pragma once
// Game #7 - 4x4 Tic-Tac-Toe: move one of your 4 tokens one step (up/down/left/right)
// into an empty cell. First to get 3 in a line wins.
#include "GameCommon.h"

namespace bgf {

    class FourByFourBoard : public GridBoard {
    public:
        FourByFourBoard();

        // Move(to_x, to_y, symbol, from_x, from_y)
        bool update_board(const Move<char>& m) override;
        bool undo_move(const Move<char>& m) override;
        std::vector<Move<char>> get_valid_moves(char s) const override;
        bool is_draw(const Player<char>& p) const override;
        std::unique_ptr<Board<char>> clone() const override;
    };

    class FourByFourUI : public XOConsoleUI {
    public:
        FourByFourUI();
        std::optional<Move<char>> get_human_move(const Player<char>& p) override;
    };

} // namespace bgf
