#include "MainWindow.h"

#include <QElapsedTimer>
#include <QFutureWatcher>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrentRun>

using bgf::PlayerType;

namespace {

    const QColor Desk("#1E2740"), OnDesk("#F2F4F8"), Muted("#AEB8CC");
    constexpr int ComputerPause = 500;                  // ms, so computer moves can be followed

    const char* StyleSheet = R"(
        QWidget { background: #1E2740; color: #F2F4F8; font-size: 15px; }
        QLabel[role="title"] { font-size: 28px; font-weight: 700; }
        QLabel[role="status"] { font-size: 21px; font-weight: 600; }
        QLabel[role="muted"] { color: #AEB8CC; }
        QLabel[role="name"] { font-size: 16px; font-weight: 600; background: transparent; }
        QLabel[role="score"] { font-size: 21px; font-weight: 700; background: transparent; }
        QLabel[role="mark"] { background: transparent; }

        QPushButton { background: #33405F; border: 2px solid #33405F; border-radius: 6px; padding: 8px 16px; }
        QPushButton:hover { background: #40507A; border-color: #40507A; }
        QPushButton:pressed { background: #2A3552; }
        QPushButton:focus { border-color: #F2F4F8; }
        QPushButton:disabled { background: #232D49; border-color: #232D49; color: #66718C; }
        QPushButton:checked { background: #FBFBF6; border-color: #FBFBF6; color: #1E2740; }
        QPushButton:checked:focus { border-color: #FFE14D; }
        QPushButton[role="primary"] { background: #FFE14D; border-color: #FFE14D; color: #1E2740; font-weight: 700; }
        QPushButton[role="primary"]:hover { background: #FFEA80; border-color: #FFEA80; }
        QPushButton[role="primary"]:focus { border-color: #FFFFFF; }
        QPushButton[role="tray"] { padding: 0; font-size: 17px; font-weight: 600; }

        QLineEdit { background: #FBFBF6; color: #1E2740; border: 2px solid #FBFBF6; border-radius: 6px;
                    padding: 8px 10px; selection-background-color: #1D4FC4; }
        QLineEdit:focus { border-color: #FFE14D; }

        QWidget[role="player"] { background: transparent; border: 2px solid transparent; border-radius: 6px; }
        QWidget[role="player"][active="true"] { background: #33405F; border-color: #FFE14D; }
        QWidget[role="player"] QLabel { border: none; }
    )";

    template <class W>
    W* with_role(W* w, const char* role) { w->setProperty("role", role); return w; }

    QLabel* label(const QString& text, const char* role = nullptr, bool wrap = false) {
        auto* l = new QLabel(text);
        l->setTextFormat(Qt::PlainText);                // player names are typed by the user
        if (role) with_role(l, role);
        l->setWordWrap(wrap);
        return l;
    }

    // A scrap of paper showing a player's pen: X, O, 1 or 2
    QPixmap badge(const Cell& cell) {
        const int size = 40;
        QPixmap pm(size * 2, size * 2);
        pm.setDevicePixelRatio(2);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(ink::Paper);
        p.drawRoundedRect(0, 0, size, size, 4, 4);
        paint_mark(p, QRectF(0, 0, size, size), cell, false);
        return pm;
    }

} // namespace

// ---------------- GameCard ----------------

GameCard::GameCard(const GameInfo& game, QWidget* parent) : QAbstractButton(parent), blurb(game.blurb) {
    setText(game.name);
    setAccessibleDescription(game.blurb);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(260, 120);
    scene.rows = game.preview.size();
    scene.cols = game.preview[0].size();
    scene.counters = game.input == Input::Slide || game.input == Input::Drop;
    for (const QString& row : game.preview)
        for (QChar ch : row) scene.cells.push_back(preview_cell(game, ch));
}

void GameCard::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool hot = underMouse() || hasFocus();
    const qreal side = std::min(height() - 6.0, width() * 0.5);
    const QRectF sheet(3, (height() - side) / 2, side, side);
    const QRectF words(sheet.right() + 14, sheet.top() + 4, width() - sheet.right() - 16, side - 8);
    paint_board(p, sheet, scene);
    if (hot) {
        p.setPen(QPen(ink::Highlighter, 3));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(sheet, 4, 4);
    }
    QFont f = font();
    f.setPixelSize(18);
    f.setBold(true);
    p.setFont(f);
    p.setPen(hot ? ink::Highlighter : OnDesk);
    p.drawText(words, Qt::AlignLeft | Qt::AlignTop, text());
    f.setPixelSize(13);
    f.setBold(false);
    p.setFont(f);
    p.setPen(Muted);
    p.drawText(words.adjusted(0, 28, 0, 0), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, blurb);
}

// ---------------- SetupPage ----------------

SetupPage::SetupPage(QWidget* parent) : QWidget(parent) {
    auto* outer = new QHBoxLayout(this);
    auto* column = new QWidget;
    column->setMaximumWidth(620);
    outer->addStretch(1);
    outer->addWidget(column, 100);
    outer->addStretch(1);

    auto* v = new QVBoxLayout(column);
    v->setContentsMargins(32, 28, 32, 32);
    v->setSpacing(10);
    auto* back_button = new QPushButton("All games");
    v->addWidget(back_button, 0, Qt::AlignLeft);
    v->addSpacing(24);
    v->addWidget(title = label({}, "title"));
    v->addWidget(rules = label({}, "muted", true));
    v->addSpacing(20);

    for (int i = 0; i < 2; i++) {
        v->addWidget(labels[i] = label({}, "name"));
        auto* row = new QHBoxLayout;
        row->setSpacing(8);
        types[i] = new QButtonGroup(this);
        const char* options[] = { "Person", "Random computer", "Smart AI" };
        for (int t = 0; t < 3; t++) {
            auto* b = new QPushButton(options[t]);
            b->setCheckable(true);
            types[i]->addButton(b, t);
            row->addWidget(b);
        }
        row->addStretch();
        v->addLayout(row);
        names[i] = new QLineEdit(QString("Player %1").arg(i + 1));
        names[i]->setMaxLength(24);
        QSizePolicy keep_space = names[i]->sizePolicy();
        keep_space.setRetainSizeWhenHidden(true);       // the form must not jump when a computer is chosen
        names[i]->setSizePolicy(keep_space);
        names[i]->setAccessibleName(QString("Player %1 name").arg(i + 1));
        v->addWidget(names[i]);
        v->addSpacing(16);
        connect(types[i], &QButtonGroup::idClicked, this, &SetupPage::refresh);
        connect(names[i], &QLineEdit::returnPressed, this, &SetupPage::start);
    }
    types[0]->button(0)->setChecked(true);
    types[1]->button(2)->setChecked(true);

    v->addWidget(note = label("This game has no Smart AI. The computer picks its moves at random.", "muted", true));
    auto* start_button = with_role(new QPushButton("Start game"), "primary");
    start_button->setObjectName("start");
    v->addWidget(start_button, 0, Qt::AlignLeft);
    v->addStretch();
    connect(back_button, &QPushButton::clicked, this, &SetupPage::back);
    connect(start_button, &QPushButton::clicked, this, &SetupPage::start);
}

PlayerType SetupPage::type(int i) const {
    const PlayerType ids[] = { PlayerType::HUMAN, PlayerType::RANDOM, PlayerType::AI };
    const PlayerType t = ids[types[i]->checkedId()];
    return t == PlayerType::AI && !has_smart_ai ? PlayerType::RANDOM : t;
}

void SetupPage::set_game(const GameInfo& game) {
    has_smart_ai = game.has_smart_ai;
    title->setText(game.name);
    rules->setText(game.rules);
    const bool numbers = game.input == Input::Number, letters = game.input == Input::Letter;
    labels[0]->setText(numbers ? QString("Player 1, odd numbers") : letters ? QString("Player 1, blue") : "Player 1, " + game.symbols.left(1));
    labels[1]->setText(numbers ? QString("Player 2, even numbers") : letters ? QString("Player 2, red") : "Player 2, " + game.symbols.right(1));
    for (auto* group : types) {
        group->button(2)->setVisible(has_smart_ai);
        if (!has_smart_ai && group->checkedId() == 2) group->button(1)->setChecked(true);
    }
    note->setVisible(!has_smart_ai);
    refresh();
}

void SetupPage::refresh() {
    for (int i = 0; i < 2; i++) names[i]->setVisible(type(i) == PlayerType::HUMAN);
}

std::array<PlayerSetup, 2> SetupPage::players() const {
    std::array<PlayerSetup, 2> p;
    for (int i = 0; i < 2; i++) {
        p[i].type = type(i);
        const QString typed = names[i]->text().trimmed();
        p[i].name = p[i].type == PlayerType::AI ? "Smart AI"
            : p[i].type == PlayerType::RANDOM ? "Random computer"
            : typed.isEmpty() ? QString("Player %1").arg(i + 1) : typed;
    }
    if (p[0].name == p[1].name)
        for (int i = 0; i < 2; i++) p[i].name += QString(" %1").arg(i + 1);
    return p;
}

// ---------------- GamePage ----------------

GamePage::GamePage(QWidget* parent) : QWidget(parent) {
    auto* h = new QHBoxLayout(this);
    h->setContentsMargins(28, 28, 28, 28);
    h->setSpacing(28);
    h->addWidget(board = new BoardWidget, 1);

    auto* side = new QWidget;
    side->setFixedWidth(330);
    h->addWidget(side);
    auto* v = new QVBoxLayout(side);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(10);

    auto* top = new QHBoxLayout;
    auto* back_button = new QPushButton("All games");
    auto* restart_button = new QPushButton("Restart");
    back_button->setFocusPolicy(Qt::TabFocus);
    restart_button->setFocusPolicy(Qt::TabFocus);
    top->addWidget(back_button);
    top->addStretch();
    top->addWidget(restart_button);
    v->addLayout(top);
    v->addSpacing(8);
    v->addWidget(title = label({}, "title"));

    for (int i = 0; i < 2; i++) {
        auto* row = with_role(new QWidget, "player");
        row->setAttribute(Qt::WA_StyledBackground);
        auto* rh = new QHBoxLayout(row);
        rh->setContentsMargins(8, 8, 14, 8);
        rh->setSpacing(12);
        rh->addWidget(marks[i] = label({}, "mark"));
        rh->addWidget(player_names[i] = label({}, "name"), 1);
        rh->addWidget(scores[i] = label({}, "score"));
        v->addWidget(player_rows[i] = row);
    }
    v->addSpacing(8);
    v->addWidget(status = label({}, "status", true));
    status->setObjectName("status");
    v->addWidget(progress = label({}, "muted"));

    auto* end = new QHBoxLayout;
    end->addWidget(again = with_role(new QPushButton("Play again"), "primary"));
    end->addWidget(change = new QPushButton("Change players"));
    again->setObjectName("again");
    end->addStretch();
    v->addLayout(end);

    v->addWidget(tray_label = label({}, "muted"));
    v->addWidget(tray = new QWidget);
    tray_grid = new QGridLayout(tray);
    tray_grid->setContentsMargins(0, 0, 0, 0);
    tray_grid->setSpacing(5);
    v->addStretch();
    v->addWidget(rules = label({}, "muted", true));

    connect(back_button, &QPushButton::clicked, this, &GamePage::back);
    connect(restart_button, &QPushButton::clicked, this, &GamePage::restart);
    connect(again, &QPushButton::clicked, this, &GamePage::restart);
    connect(change, &QPushButton::clicked, this, &GamePage::change_players);
    connect(board, &BoardWidget::picked, this, &GamePage::pick);
    connect(board, &BoardWidget::typed, this, [this](QChar key) {
        if (info.input == Input::Number) choose_value(key.digitValue());
        if (info.input == Input::Letter) choose_value(key.unicode());
    });
}

void GamePage::start(const GameInfo& game, const std::array<PlayerSetup, 2>& players) {
    info = game;
    setup = players;
    title->setText(info.name);
    rules->setText(info.rules);
    for (int i = 0; i < 2; i++) marks[i]->setPixmap(badge(player_mark(info, i)));
    build_tray();
    restart();
}

void GamePage::stop() {
    generation++;
    session.reset();
}

void GamePage::restart() {
    stop();
    session = info.create(setup);
    for (int i = 0; i < 2; i++) player_names[i]->setText(session->player_name(i));
    last.reset();
    focus_board();
    next_turn();
}

bool GamePage::human_turn() const {
    return session && !session->is_over() && session->is_human(session->turn());
}

void GamePage::pick(int row, int col) {
    if (!human_turn()) return;
    if (info.input == Input::Drop) {
        for (const Step& s : session->legal_steps())
            if (s.col == col) { commit(s); return; }
        status->setText("That column is full");
        return;
    }
    const Cell cell = session->cell(row, col);

    if (info.input == Input::Slide) {
        if (cell.kind == Cell::Mark) {
            if (cell.owner == session->turn() && selected != std::make_pair(row, col)) selected = { row, col };
            else selected.reset();
            refresh();
        } else if (selected) {
            commit({ row, col, session->mark(), selected });
        } else {
            status->setText("Pick one of your counters first");
        }
        return;
    }
    if (cell.kind != Cell::Empty) return;
    if (info.input == Input::Place) commit({ row, col, session->mark(), std::nullopt });
    else if (value) commit({ row, col, *value, std::nullopt });
    else status->setText(info.input == Input::Number ? "Pick a number first" : "Pick a letter first");
}

void GamePage::choose_value(int v) {
    if (!human_turn()) return;
    for (const Step& s : session->legal_steps())
        if (s.value == v) {
            value = v;
            refresh();
            return;
        }
}

void GamePage::commit(const Step& step) {
    if (!session->play(step)) {
        status->setText(selected ? "Counters move one step, not diagonally" : "That move is not allowed");
        return;
    }
    last = step;
    next_turn();
}

void GamePage::next_turn() {
    value.reset();
    selected.reset();
    refresh(last.has_value());
    if (!session->is_over() && !human_turn()) let_computer_play();
}

void GamePage::let_computer_play() {
    // The search runs on a worker thread so the window stays responsive
    auto* watcher = new QFutureWatcher<std::optional<Step>>(this);
    QElapsedTimer clock;
    clock.start();
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, clock, game = generation] {
        watcher->deleteLater();
        const auto step = watcher->result();
        const int wait = std::max<qint64>(0, ComputerPause - clock.elapsed());
        QTimer::singleShot(wait, this, [this, step, game] {
            if (game != generation) return;             // the player left or restarted meanwhile
            if (step) commit(*step);
            else status->setText("The computer has no move. Restart to play again.");
        });
    });
    watcher->setFuture(QtConcurrent::run(session->thinker()));
}

void GamePage::refresh(bool animate) {
    const int turn = session->turn();
    const bool over = session->is_over(), human = human_turn();

    BoardScene scene;
    scene.rows = session->rows();
    scene.cols = session->cols();
    scene.drop = info.input == Input::Drop;
    scene.counters = info.input == Input::Slide || scene.drop;
    for (int r = 0; r < scene.rows; r++)
        for (int c = 0; c < scene.cols; c++) scene.cells.push_back(session->cell(r, c));
    scene.lines = session->lines();
    scene.selected = selected;
    if (last) {
        scene.last = { last->row, last->col };
        scene.last_from = last->from;
        if (scene.drop) scene.last_from = { -1, last->col };   // fall in from above the board
    }
    if (human) {
        for (const Step& s : session->legal_steps()) {
            if (info.input == Input::Slide) {
                scene.targets.insert(*s.from);
                if (s.from == selected) scene.targets.insert({ s.row, s.col });
            } else if (info.input == Input::Place || scene.drop || s.value == value) {
                scene.targets.insert({ s.row, s.col });
            }
        }
        if (info.input == Input::Number && value) scene.ghost = { Cell::Text, turn, QString::number(*value) };
        else if (info.input == Input::Letter && value) scene.ghost = { Cell::Text, turn, QString(QChar(*value)) };
        else scene.ghost = player_mark(info, turn);
    }
    board->set_scene(std::move(scene), animate);

    const QString name = session->player_name(turn);
    if (over) status->setText(session->winner() < 0 ? "It’s a draw"
                                                    : session->player_name(session->winner()) + " wins!");
    else if (!human) status->setText(name + " is thinking…");
    else if (info.input == Input::Slide)
        status->setText(selected ? "Now pick an empty square next to it" : name + ", pick a counter to move");
    else if (info.input == Input::Drop) status->setText(name + ", pick a column");
    else if (info.input == Input::Place) status->setText(name + ", pick a square");
    else if (value) status->setText("Now pick a square");
    else status->setText(name + (info.input == Input::Number ? ", pick a number" : ", pick a letter"));

    for (int i = 0; i < 2; i++) {
        const bool active = over ? session->winner() == i : turn == i;
        player_rows[i]->setProperty("active", active);
        player_rows[i]->style()->unpolish(player_rows[i]);
        player_rows[i]->style()->polish(player_rows[i]);
        scores[i]->setText(session->score(i));
    }
    progress->setText(session->progress());
    progress->setVisible(!progress->text().isEmpty());
    again->setVisible(over);
    change->setVisible(over);
    refresh_tray();
}

void GamePage::build_tray() {
    qDeleteAll(tray_buttons);
    tray_buttons.clear();
    if (info.input != Input::Number && info.input != Input::Letter) return;

    const bool numbers = info.input == Input::Number;
    tray_label->setText(numbers ? "Numbers (click or type)" : "Letters (click or type)");
    const int first = numbers ? 1 : 'A', count = numbers ? 9 : 26, columns = numbers ? 5 : 7;
    for (int i = 0; i < count; i++) {
        const int v = first + i;
        auto* b = with_role(new QPushButton(numbers ? QString::number(v) : QString(QChar(v))), "tray");
        b->setFixedSize(numbers ? 56 : 41, numbers ? 50 : 38);
        b->setCheckable(true);
        b->setFocusPolicy(Qt::NoFocus);                 // keyboard players type the value instead
        connect(b, &QPushButton::clicked, this, [this, v] { choose_value(v); });
        tray_grid->addWidget(b, i / columns, i % columns);
        tray_buttons[v] = b;
    }
}

void GamePage::refresh_tray() {
    const bool show = !tray_buttons.empty() && !session->is_over();
    tray->setVisible(show);
    tray_label->setVisible(show);
    std::set<int> usable;
    if (human_turn())
        for (const Step& s : session->legal_steps()) usable.insert(s.value);
    for (auto it = tray_buttons.begin(); it != tray_buttons.end(); ++it) {
        it.value()->setChecked(value == it.key());
        it.value()->setEnabled(usable.count(it.key()));
    }
}

// ---------------- MainWindow ----------------

MainWindow::MainWindow() {
    setWindowTitle("Board Games");
    setStyleSheet(StyleSheet);
    setMinimumSize(920, 660);
    resize(1120, 760);
    setCentralWidget(pages = new QStackedWidget);
    pages->addWidget(build_menu());
    pages->addWidget(setup = new SetupPage);
    pages->addWidget(game = new GamePage);

    auto show_menu = [this] {
        game->stop();
        pages->setCurrentIndex(0);
        pages->currentWidget()->setFocus();             // no card starts out highlighted
    };
    pages->currentWidget()->setFocus();
    connect(setup, &SetupPage::back, this, show_menu);
    connect(game, &GamePage::back, this, show_menu);
    connect(game, &GamePage::change_players, this, [this] {
        game->stop();
        pages->setCurrentWidget(setup);
    });
    connect(setup, &SetupPage::start, this, [this] {
        try {
            game->start(all_games()[chosen], setup->players());
            pages->setCurrentWidget(game);
            game->focus_board();
        } catch (const std::exception& e) {
            QMessageBox::warning(this, "Could not start the game", e.what());
        }
    });
}

QWidget* MainWindow::build_menu() {
    auto* page = new QWidget;
    auto* v = new QVBoxLayout(page);
    v->setContentsMargins(32, 28, 32, 28);
    v->setSpacing(20);
    v->addWidget(label("Pick a tic-tac-toe", "title"));
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(22);
    grid->setVerticalSpacing(18);
    v->addLayout(grid, 1);
    const auto& games = all_games();
    for (int i = 0; i < (int)games.size(); i++) {
        auto* card = new GameCard(games[i]);
        grid->addWidget(card, i / 3, i % 3);
        connect(card, &GameCard::clicked, this, [this, i] {
            chosen = i;
            setup->set_game(all_games()[i]);
            pages->setCurrentWidget(setup);
            setup->setFocus();
        });
    }
    for (int c = 0; c < 3; c++) grid->setColumnStretch(c, 1);
    return page;
}
