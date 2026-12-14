#include "GameSession.h"

#include "Diamond_Board.h"
#include "Four in row.h"
#include "FourByFour.h"
#include "Memory.h"
#include "Misere_Game.h"
#include "Numerical.h"
#include "Obstacles.h"
#include "Pyramid.h"
#include "SUS_Game.h"
#include "TicTacToe5x5.h"
#include "WordTicTacToe.h"

#include <QFile>
#include <QSet>
#include <QTemporaryFile>

using namespace bgf;

namespace {

    template <typename T>
    using Players = std::array<std::shared_ptr<Player<T>>, 2>;

    // The per-game differences. Everything else is shared by EngineSession.
    template <typename T>
    struct Rules {
        std::function<Cell(T value, int owner, bool over)> cell;
        std::vector<int> line_lengths{ 3 };
        std::function<bool(const std::vector<T>&)> is_line;
        bool lines_while_playing = false;               // for games that count lines
        bool winner_only = false;                       // ignore lines that start on the loser's mark
        bool point_per_line = false;                    // completing a line scores a point
        std::function<QString(const Board<T>&, int player)> score;
        std::function<QString(const Board<T>&)> progress;
    };

    template <typename T>
    class EngineSession : public GameSession {
        std::shared_ptr<Board<T>> board;
        Players<T> players;
        GameEngine<T> engine;
        Rules<T> rules;
        std::vector<std::vector<int>> owner;            // who played each cell

        int points[2] = { 0, 0 };

    public:
        EngineSession(std::shared_ptr<Board<T>> b, Players<T> p, Rules<T> r)
            : board(b), players(p), engine(b, p), rules(std::move(r)),
              owner(b->get_rows(), std::vector<int>(b->get_columns(), -1)) {}

        int rows() const override { return board->get_rows(); }
        int cols() const override { return board->get_columns(); }

        Cell cell(int r, int c) const override {
            return rules.cell(board->get_cell(r, c), owner[r][c], is_over());
        }

        std::vector<Line> lines() const override {
            std::vector<Line> found;
            if (!rules.lines_while_playing && (!is_over() || winner() < 0)) return found;
            const int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };
            for (int length : rules.line_lengths)
                for (int r = 0; r < rows(); r++)
                    for (int c = 0; c < cols(); c++)
                        for (auto& d : dirs) {
                            const int er = r + (length - 1) * d[0], ec = c + (length - 1) * d[1];
                            if (!board->in_bounds(er, ec)) continue;
                            if (rules.winner_only && owner[r][c] != winner()) continue;
                            std::vector<T> cells;
                            for (int k = 0; k < length; k++) cells.push_back(board->get_cell(r + k * d[0], c + k * d[1]));
                            if (rules.is_line(cells)) found.push_back({ r, c, er, ec });
                        }
            return found;
        }

        int turn() const override { return &engine.get_current_player() == players[0].get() ? 0 : 1; }
        QString player_name(int i) const override { return QString::fromStdString(players[i]->get_name()); }
        bool is_human(int i) const override { return players[i]->get_type() == PlayerType::HUMAN; }
        bool is_over() const override { return engine.get_status() != GameStatus::IN_PROGRESS; }

        int winner() const override {
            // The engine keeps the turn on whoever made the last move
            if (engine.get_status() == GameStatus::WIN) return turn();
            if (engine.get_status() == GameStatus::LOSE) return 1 - turn();
            return -1;
        }

        int mark() const override { return players[turn()]->get_symbol(); }

        std::vector<Step> legal_steps() const override {
            std::vector<Step> steps;
            if (is_over()) return steps;
            for (auto& m : board->get_valid_moves(players[turn()]->get_symbol())) steps.push_back(to_step(m));
            return steps;
        }

        bool play(const Step& s) override {
            const int player = turn();
            const size_t lines_before = rules.point_per_line ? lines().size() : 0;
            if (!engine.submit_move(Move<T>(s.row, s.col, static_cast<T>(s.value), s.from))) return false;
            owner[s.row][s.col] = player;
            if (rules.point_per_line) points[player] += int(lines().size() - lines_before);
            return true;
        }

        std::function<std::optional<Step>()> thinker() const override {
            // Holding the board keeps it alive if the game is closed while the AI is thinking
            return [board = board, player = players[turn()]]() -> std::optional<Step> {
                auto move = player->choose_move();
                if (!move) return std::nullopt;
                return to_step(*move);
            };
        }

        QString score(int i) const override {
            if (rules.point_per_line) return QString::number(points[i]);
            return rules.score ? rules.score(*board, i) : QString();
        }
        QString progress() const override { return rules.progress ? rules.progress(*board) : QString(); }

    private:
        static Step to_step(const Move<T>& m) {
            return { m.get_x(), m.get_y(), static_cast<int>(m.get_symbol()), m.get_origin() };
        }
    };

    // ---------------- Players ----------------

    // make_ai(name, symbol) builds the game's own Smart AI
    template <typename T, typename MakeAI>
    Players<T> make_players(const std::array<PlayerSetup, 2>& setup, T first, T second, MakeAI make_ai) {
        const T symbols[2] = { first, second };
        Players<T> p;
        for (int i = 0; i < 2; i++) {
            const std::string name = setup[i].name.toStdString();
            if (setup[i].type == PlayerType::HUMAN)
                p[i] = std::make_shared<Player<T>>(name, symbols[i], PlayerType::HUMAN);
            else if (setup[i].type == PlayerType::AI)
                p[i] = make_ai(name, symbols[i]);
            else
                p[i] = std::make_shared<RandomPlayer<T>>(name, symbols[i]);
        }
        return p;
    }

    // ---------------- Rules for X/O boards ----------------

    Cell xo_cell(char v) {
        switch (v) {
        case 'X': return { Cell::Mark, 0, "X" };
        case 'O': return { Cell::Mark, 1, "O" };
        case '#': return { Cell::Blocked, -1, {} };
        default:  return {};
        }
    }

    Rules<char> xo_rules(int line_length) {
        Rules<char> r;
        r.cell = [](char v, int, bool) { return xo_cell(v); };
        r.line_lengths = { line_length };
        r.is_line = [](const std::vector<char>& cells) {
            return (cells[0] == 'X' || cells[0] == 'O')
                && std::count(cells.begin(), cells.end(), cells[0]) == (int)cells.size();
        };
        return r;
    }

    // Games #7, #8 and #10: shared SmartAI with the same depths as the console version
    template <typename B>
    std::unique_ptr<GameSession> make_grid_game(const std::array<PlayerSetup, 2>& setup,
                                                int len, int depth, Rules<char> rules) {
        auto players = make_players<char>(setup, 'X', 'O', [=](const std::string& name, char s) {
            return std::make_shared<bgf::SmartAI>(name, s, len, depth);
        });
        return std::make_unique<EngineSession<char>>(std::make_shared<B>(), players, std::move(rules));
    }

    // ---------------- One factory per game ----------------

    std::unique_ptr<GameSession> make_memory(const std::array<PlayerSetup, 2>& setup) {
        auto rules = xo_rules(3);
        // Marks stay hidden until the game ends
        rules.cell = [](char v, int, bool over) {
            return (v == ' ' || over) ? xo_cell(v) : Cell{ Cell::Hidden, -1, "?" };
        };
        auto players = make_players<char>(setup, 'X', 'O', [](const std::string& name, char s) {
            return std::make_shared<RandomPlayer<char>>(name, s);
        });
        return std::make_unique<EngineSession<char>>(std::make_shared<MemoryBoard>(), players, rules);
    }

    std::unique_ptr<GameSession> make_numerical(const std::array<PlayerSetup, 2>& setup) {
        Rules<int> rules;
        rules.cell = [](int v, int, bool) {
            return v ? Cell{ Cell::Text, v % 2 ? 0 : 1, QString::number(v) } : Cell{};
        };
        rules.is_line = [](const std::vector<int>& n) {
            return n[0] && n[1] && n[2] && n[0] + n[1] + n[2] == 15;
        };
        auto players = make_players<int>(setup, 1, 2, [](const std::string& name, int s) {
            return std::make_shared<RandomPlayer<int>>(name, s);
        });
        return std::make_unique<EngineSession<int>>(std::make_shared<NumericalBoard>(), players, rules);
    }

    std::unique_ptr<GameSession> make_5x5(const std::array<PlayerSetup, 2>& setup) {
        auto rules = xo_rules(3);
        rules.lines_while_playing = true;
        rules.score = [](const Board<char>& b, int i) {
            return QString::number(static_cast<const TicTacToe5x5Board&>(b).count_sequences("XO"[i]));
        };
        rules.progress = [](const Board<char>& b) { return QString("%1 of 24 moves played").arg(b.get_n_moves()); };
        auto players = make_players<char>(setup, 'X', 'O', [](const std::string& name, char s) {
            return std::make_shared<TicTacToe5x5AI>(name, s);
        });
        return std::make_unique<EngineSession<char>>(std::make_shared<TicTacToe5x5Board>(), players, rules);
    }

    std::unique_ptr<GameSession> make_word(const std::array<PlayerSetup, 2>& setup) {
        // dic.txt is compiled into the program, but the board reads a real file: give it a temporary copy
        QFile dictionary(":/dic.txt");
        if (!dictionary.open(QIODevice::ReadOnly)) throw std::runtime_error("The word list is missing.");
        const QByteArray text = dictionary.readAll();
        QTemporaryFile copy;
        if (!copy.open() || copy.write(text) != text.size() || !copy.flush())
            throw std::runtime_error("The word list could not be loaded.");
        auto board = std::make_shared<WordTicTacToeBoard>(QFile::encodeName(copy.fileName()).toStdString());

        QSet<QByteArray> words;
        for (const QByteArray& w : text.simplified().toUpper().split(' ')) words.insert(w);

        Rules<char> rules;
        rules.cell = [](char v, int owner, bool) {
            return v == ' ' ? Cell{} : Cell{ Cell::Text, owner, QString(QChar(v)) };
        };
        rules.is_line = [words](const std::vector<char>& w) { return words.contains(QByteArray(w.data(), 3)); };
        auto players = make_players<char>(setup, 'X', 'O', [](const std::string& name, char s) {
            return std::make_shared<WordTicTacToeAIPlayer>(name, s);
        });
        return std::make_unique<EngineSession<char>>(board, players, rules);
    }

    std::unique_ptr<GameSession> make_4x4(const std::array<PlayerSetup, 2>& setup) {
        auto rules = xo_rules(3);
        rules.progress = [](const Board<char>& b) { return QString("%1 of 100 moves played").arg(b.get_n_moves()); };
        return make_grid_game<FourByFourBoard>(setup, 3, 6, rules);
    }

    std::unique_ptr<GameSession> make_pyramid(const std::array<PlayerSetup, 2>& setup) {
        auto rules = xo_rules(3);
        rules.cell = [](char v, int, bool) { return v == '#' ? Cell{ Cell::Outside, -1, {} } : xo_cell(v); };
        return make_grid_game<PyramidBoard>(setup, 3, 9, rules);
    }

    std::unique_ptr<GameSession> make_obstacles(const std::array<PlayerSetup, 2>& setup) {
        return make_grid_game<ObstaclesBoard>(setup, 4, 4, xo_rules(4));
    }

    // S and U instead of X and O: completing S-U-S scores for whoever placed the last letter
    std::unique_ptr<GameSession> make_sus(const std::array<PlayerSetup, 2>& setup) {
        Rules<char> rules;
        rules.cell = [](char v, int owner, bool) {
            return v == ' ' ? Cell{} : Cell{ Cell::Text, owner, QString(QChar(v)) };
        };
        rules.is_line = [](const std::vector<char>& w) { return w[0] == 'S' && w[1] == 'U' && w[2] == 'S'; };
        rules.lines_while_playing = true;
        rules.point_per_line = true;
        auto players = make_players<char>(setup, 'S', 'U', [](const std::string& name, char s) {
            return std::make_shared<SUS_MinimaxPlayer>(name, s);
        });
        return std::make_unique<EngineSession<char>>(std::make_shared<SUS_Board>(), players, rules);
    }

    std::unique_ptr<GameSession> make_four_in_a_row(const std::array<PlayerSetup, 2>& setup) {
        auto players = make_players<char>(setup, 'X', 'O', [](const std::string& name, char s) {
            return std::make_shared<Four_MinimaxPlayer>(name, s);
        });
        return std::make_unique<EngineSession<char>>(std::make_shared<Four_Board>(), players, xo_rules(4));
    }

    std::unique_ptr<GameSession> make_misere(const std::array<PlayerSetup, 2>& setup) {
        auto players = make_players<char>(setup, 'X', 'O', [](const std::string& name, char s) {
            return std::make_shared<MisereMinimaxPlayer>(name, s);
        });
        return std::make_unique<EngineSession<char>>(std::make_shared<MisereBoard>(), players, xo_rules(3));
    }

    std::unique_ptr<GameSession> make_diamond(const std::array<PlayerSetup, 2>& setup) {
        auto rules = xo_rules(3);
        rules.cell = [](char v, int, bool) { return v == '#' ? Cell{ Cell::Outside, -1, {} } : xo_cell(v); };
        rules.line_lengths = { 4, 3 };                  // a win needs one of each
        rules.winner_only = true;
        auto players = make_players<char>(setup, 'X', 'O', [](const std::string& name, char s) {
            return std::make_shared<Diamond_AI_Player>(name, s);
        });
        return std::make_unique<EngineSession<char>>(std::make_shared<Diamond_Board>(), players, rules);
    }

} // namespace

// Same order as the console menu
const std::vector<GameInfo>& all_games() {
    static const std::vector<GameInfo> games = {
        { "SUS", "Spell S-U-S to score",
          "Player 1 writes S and player 2 writes U. Whoever completes S-U-S across, down or diagonally scores a "
          "point. When the board is full, the player with more points wins.",
          Input::Place, true, "SU", { "SUS", " U ", "S  " }, make_sus },
        { "Four in a row", "Drop counters into columns",
          "Pick a column and your counter falls to the lowest free square. Get four in a row across, down or "
          "diagonally to win.",
          Input::Drop, true, "XO", { "       ", "       ", "   O   ", "   XX  ", "  OXO  ", " XOOXX " }, make_four_in_a_row },
        { "5 × 5", "Most threes in 24 moves",
          "Make as many threes in a row as you can: across, down or diagonally. The game ends after 24 moves, "
          "with one square left empty, and the player with more threes wins.",
          Input::Place, true, "XO", { "X O  ", " XXO ", " OX  ", "O  X ", "  O  " }, make_5x5 },
        { "Word", "Spell a three-letter word",
          "Take turns writing any letter. Complete a three-letter English word across, down or diagonally to "
          "win. Words read left to right or top to bottom, and any letters on the board can be used.",
          Input::Letter, true, "AB", { "Ca ", " pE", "  t" }, make_word },
        { "Misère", "Three in a row loses",
          "Regular tic-tac-toe turned around: whoever gets three in a row loses. If the board fills up without "
          "a line, it is a draw.",
          Input::Place, true, "XO", { "X O", "OX ", " X " }, make_misere },
        { "Diamond", "One four and one three to win",
          "To win you need four in a row and three in a row at the same time, in two different directions. The "
          "two lines may share a square.",
          Input::Place, true, "XO", { "__ __", "_OXO_", "OXXXX", "_ O _", "__ __" }, make_diamond },
        { "4 × 4", "Slide your counters into a three",
          "Each player starts with four counters. Move one of yours a single step up, down, left or right "
          "into an empty square. First to line up three wins. After 100 moves it is a draw.",
          Input::Slide, true, "XO", { "O OX", " X  ", "  O ", "XOX " }, make_4x4 },
        { "Pyramid", "Three in a row on steps",
          "The board is a pyramid with rows of one, three and five squares. Get three in a row across, down "
          "or diagonally to win.",
          Input::Place, true, "XO", { "__X__", "_OX _", " O  X" }, make_pyramid },
        { "Numerical", "Make a line add up to 15",
          "Player 1 uses the odd numbers and player 2 the even ones, each only once. Complete a row, column "
          "or diagonal that adds up to 15 to win. You can build on your opponent's numbers.",
          Input::Number, false, "12", { "2 6", " 5 ", "  3" }, make_numerical },
        { "Obstacles", "Four in a row as squares vanish",
          "Get four in a row on a 6 × 6 board. After each round, two random empty squares are crossed out and "
          "nobody can use them.",
          Input::Place, true, "XO", { " #    ", "  X O ", " X#O  ", "  XO #", " #    ", "    # " }, make_obstacles },
        { "Memory", "Marks are hidden once played",
          "Get three in a row on a 3 × 3 board. Every mark turns into a question mark as soon as it is "
          "played, so you have to remember who went where. The board is revealed at the end.",
          Input::Place, false, "XO", { "? ?", " ? ", "?  " }, make_memory },
    };
    return games;
}

Cell preview_cell(const GameInfo& game, QChar ch) {
    if (ch == ' ') return {};
    if (ch == '_') return { Cell::Outside, -1, {} };
    if (ch == '?') return { Cell::Hidden, -1, "?" };
    if (game.input == Input::Number) return { Cell::Text, ch.digitValue() % 2 ? 0 : 1, ch };
    if (game.input == Input::Letter) return { Cell::Text, ch.isLower() ? 1 : 0, ch.toUpper() };
    if (const int i = game.symbols.indexOf(ch); i >= 0) return player_mark(game, i);
    return xo_cell(ch.toLatin1());
}

Cell player_mark(const GameInfo& game, int player) {
    return { game.symbols == "XO" ? Cell::Mark : Cell::Text, player, QString(game.symbols[player]) };
}
