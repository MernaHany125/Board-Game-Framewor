#pragma once
// Connects the GUI to the framework. Games use Board<char> or Board<int>; GameSession hides
// that difference so the widgets only deal with cells, steps and players.

#include "BoardGame_Framework.h"

#include <QString>
#include <QStringList>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

// What to draw in one cell. owner is 0 or 1 (which player it belongs to), -1 for nobody.
struct Cell {
    enum Kind { Empty, Mark, Text, Hidden, Blocked, Outside };
    Kind kind = Empty;
    int owner = -1;
    QString text;
};

// A completed line, from its first to its last cell.
struct Line { int r1, c1, r2, c2; };

// A move without the template parameter. value is the mark, number or letter being placed.
struct Step {
    int row, col, value;
    std::optional<std::pair<int, int>> from;
};

struct PlayerSetup {
    QString name;
    bgf::PlayerType type;
};

class GameSession {
public:
    virtual ~GameSession() = default;

    virtual int rows() const = 0;
    virtual int cols() const = 0;
    virtual Cell cell(int r, int c) const = 0;
    virtual std::vector<Line> lines() const = 0;        // lines to highlight right now

    virtual int turn() const = 0;                       // 0 or 1
    virtual QString player_name(int i) const = 0;
    virtual bool is_human(int i) const = 0;
    virtual bool is_over() const = 0;
    virtual int winner() const = 0;                     // 0 or 1, -1 for a draw

    virtual int mark() const = 0;                       // the current player's symbol
    virtual std::vector<Step> legal_steps() const = 0;
    virtual bool play(const Step& step) = 0;

    // Picks the computer's move. Safe to run on another thread as long as play() waits for it.
    virtual std::function<std::optional<Step>()> thinker() const = 0;

    virtual QString score(int) const { return {}; }     // shown beside a player's name
    virtual QString progress() const { return {}; }     // e.g. "Move 3 of 100"
};

// How a human enters a move.
enum class Input { Place, Drop, Slide, Number, Letter };

struct GameInfo {
    QString name, blurb, rules;
    Input input;
    bool has_smart_ai;
    QString symbols;                                    // how each player's pen is shown, e.g. "XO"
    QStringList preview;                                // sample position for the menu
    std::function<std::unique_ptr<GameSession>(const std::array<PlayerSetup, 2>&)> create;
};

const std::vector<GameInfo>& all_games();
Cell preview_cell(const GameInfo& game, QChar ch);
Cell player_mark(const GameInfo& game, int player);     // what a player's own mark looks like
