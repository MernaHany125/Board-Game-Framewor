#pragma once
// The window and its three pages: pick a game, choose the players, play.

#include "BoardWidget.h"
#include "GameSession.h"

#include <QButtonGroup>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QPushButton>
#include <QStackedWidget>

class QGridLayout;

// A menu entry: a sheet of paper with a sample position, the game's name and a short description.
class GameCard : public QAbstractButton {
public:
    GameCard(const GameInfo& game, QWidget* parent = nullptr);
    QSize sizeHint() const override { return { 340, 150 }; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    QString blurb;
    BoardScene scene;
};

class SetupPage : public QWidget {
    Q_OBJECT
public:
    explicit SetupPage(QWidget* parent = nullptr);
    void set_game(const GameInfo& game);
    std::array<PlayerSetup, 2> players() const;

signals:
    void back();
    void start();

private:
    bgf::PlayerType type(int i) const;
    void refresh();

    QLabel *title, *rules, *labels[2], *note;
    QButtonGroup* types[2];
    QLineEdit* names[2];
    bool has_smart_ai = true;
};

class GamePage : public QWidget {
    Q_OBJECT
public:
    explicit GamePage(QWidget* parent = nullptr);
    void start(const GameInfo& game, const std::array<PlayerSetup, 2>& players);
    void stop();                                        // forget the current game

    void focus_board() { board->setFocus(); }
    const GameSession* current() const { return session.get(); }

signals:
    void back();
    void change_players();

private:
    void restart();
    void pick(int row, int col);
    void choose_value(int value);
    void commit(const Step& step);
    void next_turn();
    void let_computer_play();
    void refresh(bool animate = false);
    void build_tray();
    void refresh_tray();
    bool human_turn() const;

    GameInfo info;
    std::array<PlayerSetup, 2> setup;
    std::unique_ptr<GameSession> session;
    int generation = 0;                                 // changes with every game, so late AI moves are dropped

    std::optional<int> value;                           // chosen number or letter
    std::optional<std::pair<int, int>> selected;        // counter picked up in 4 x 4
    std::optional<Step> last;

    BoardWidget* board;
    QLabel *title, *status, *progress, *rules, *tray_label;
    QWidget* player_rows[2];
    QLabel *marks[2], *player_names[2], *scores[2];
    QWidget* tray;
    QGridLayout* tray_grid;
    QMap<int, QPushButton*> tray_buttons;               // by number or letter
    QPushButton *again, *change;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();

private:
    QWidget* build_menu();

    QStackedWidget* pages;
    SetupPage* setup;
    GamePage* game;
    int chosen = 0;
};
