// Drives the real window with mouse clicks and key presses.
// Set GUI_SHOTS=<folder> to also save a screenshot of every step.
#include "gui/MainWindow.h"

#include <QElapsedTimer>
#include <QtTest>

class TestGui : public QObject {
    Q_OBJECT

    std::unique_ptr<MainWindow> window;

    GamePage* page() { return window->findChild<GamePage*>(); }
    BoardWidget* board() { return window->findChild<BoardWidget*>(); }
    const GameSession& game() { return *page()->current(); }
    QString status() { return window->findChild<QLabel*>("status")->text(); }

    void shot(const QString& name) {
        const QString folder = qEnvironmentVariable("GUI_SHOTS");
        if (folder.isEmpty()) return;
        QTest::qWait(300);
        window->grab().save(folder + "/" + name + ".png");
    }

    void press(const QString& text, int nth = 0) {
        for (auto* b : window->findChildren<QAbstractButton*>())
            if (b->isVisible() && b->text() == text && nth-- == 0) {
                QVERIFY2(b->isEnabled(), qPrintable(text));
                QTest::mouseClick(b, Qt::LeftButton);
                return;
            }
        QFAIL(qPrintable("No button: " + text));
    }

    void click(int r, int c) { QTest::mouseClick(board(), Qt::LeftButton, {}, board()->cell_center(r, c)); }

    void open(const QString& name, const QString& p1 = "Person", const QString& p2 = "Person") {
        press(name);
        shot("setup-" + name);
        press(p1, 0);
        press(p2, 1);
        press("Start game");
        QVERIFY(page()->current());
    }

private slots:
    void init() {
        QApplication::setStyle("Fusion");
        window = std::make_unique<MainWindow>();
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window.get()));
    }

    void menu() {
        QCOMPARE(window->findChildren<QAbstractButton*>().size() >= 11, true);
        shot("menu");
        window->resize(window->minimumSize());          // nothing may be cut off in the smallest window
        shot("menu-small");
        open("Word");
        shot("word-small");
    }

    void memory_hides_then_reveals() {
        open("Memory");
        click(0, 0);
        QCOMPARE(game().cell(0, 0).kind, Cell::Hidden);
        click(0, 0);                                    // taken: still player 2's turn
        QCOMPARE(game().turn(), 1);
        click(1, 0); click(0, 1); click(1, 1);
        shot("memory-playing");
        click(0, 2);
        QCOMPARE(status(), "Player 1 wins!");
        QCOMPARE(game().cell(0, 0).text, "X");
        QCOMPARE(game().lines().size(), size_t(1));
        shot("memory-over");
        press("Play again");
        QVERIFY(!game().is_over());
        QCOMPARE(game().cell(0, 0).kind, Cell::Empty);
    }

    void numerical() {
        open("Numerical");
        click(0, 0);
        QCOMPARE(status(), "Pick a number first");
        press("5"); click(0, 0);
        QCOMPARE(game().cell(0, 0).text, "5");
        QTest::keyClick(board(), Qt::Key_9);            // odd number on the even player's turn
        click(0, 1);
        QCOMPARE(game().cell(0, 1).kind, Cell::Empty);
        press("8");
        shot("numerical-playing");
        click(0, 1);
        QTest::keyClick(board(), Qt::Key_1); click(2, 2);
        press("2"); click(0, 2);                        // 5 + 8 + 2 = 15
        QCOMPARE(status(), "Player 2 wins!");
        shot("numerical-over");
    }

    void word_by_keyboard() {
        open("Word");
        // The cursor starts in the middle: spell CAT down the middle column
        QTest::keyClick(board(), Qt::Key_A);
        QTest::keyClick(board(), Qt::Key_Down);
        QTest::keyClick(board(), Qt::Key_Return);
        QCOMPARE(game().cell(1, 1).text, "A");
        QTest::keyClick(board(), Qt::Key_Up);
        QTest::keyClick(board(), Qt::Key_C);
        QTest::keyClick(board(), Qt::Key_Return);
        press("T");
        shot("word-playing");
        click(2, 1);
        QCOMPARE(status(), "Player 1 wins!");
        shot("word-over");
    }

    void four_by_four_slides() {
        open("4 × 4");
        click(1, 1);
        QCOMPARE(status(), "Pick one of your counters first");
        click(0, 1);
        shot("4x4-selected");
        click(2, 1);                                    // two steps
        QCOMPARE(game().turn(), 0);
        click(1, 1);
        QCOMPARE(game().cell(1, 1).text, "X");
        QCOMPARE(game().cell(0, 1).kind, Cell::Empty);
        QCOMPARE(game().turn(), 1);
    }

    void obstacles_appear() {
        open("Obstacles");
        click(0, 0); click(5, 5);
        int blocked = 0;
        for (int r = 0; r < 6; r++)
            for (int c = 0; c < 6; c++) blocked += game().cell(r, c).kind == Cell::Blocked;
        QCOMPARE(blocked, 2);
    }

    void sus_scores() {
        open("SUS");
        click(0, 0); click(0, 1); click(0, 2);          // player 1 completes S-U-S
        QCOMPARE(game().score(0), "1");
        QCOMPARE(game().score(1), "0");
        click(1, 1); click(2, 2);                       // S-U-S on the diagonal
        QCOMPARE(game().score(0), "2");
        shot("sus-playing");
        click(1, 0); click(2, 0);                       // the other diagonal and the left column
        QCOMPARE(game().score(0), "4");
        click(2, 1);                                    // player 2 completes the bottom row
        QCOMPARE(game().score(1), "1");
        click(1, 2);                                    // S in the middle of the right column: no points
        QCOMPARE(status(), "Player 1 wins!");
        shot("sus-over");
    }

    void four_in_a_row_drops() {
        open("Four in a row");
        click(0, 3);                                    // any square in the column works
        QCOMPARE(game().cell(5, 3).text, "X");
        QCOMPARE(game().cell(0, 3).kind, Cell::Empty);
        click(2, 3);
        QCOMPARE(game().cell(4, 3).text, "O");
        for (int i = 0; i < 4; i++) click(5, 3);
        QCOMPARE(game().turn(), 0);
        click(0, 3);
        QCOMPARE(status(), "That column is full");
        QCOMPARE(game().turn(), 0);
        for (int c : { 0, 0, 1, 1, 2, 2 }) click(0, c); // bottom row: X X X and the X in column 3
        QCOMPARE(status(), "Player 1 wins!");
        shot("four-over");
    }

    void misere_line_loses() {
        open("Misère");
        click(0, 0); click(1, 0); click(0, 1); click(1, 1); click(0, 2);
        QCOMPARE(status(), "Player 2 wins!");
        QCOMPARE(game().lines().size(), size_t(1));
        shot("misere-over");
    }

    void diamond_needs_a_four_and_a_three() {
        open("Diamond");
        click(0, 0);                                    // outside the diamond
        QCOMPARE(game().turn(), 0);
        click(2, 0); click(1, 1); click(2, 1); click(1, 3); click(2, 2); click(3, 1); click(2, 3);
        QVERIFY(!game().is_over());                     // four across is not enough
        click(3, 3); click(1, 2); click(0, 2); click(3, 2);
        QCOMPARE(status(), "Player 1 wins!");
        shot("diamond-over");
    }

    void leaving_while_the_ai_thinks() {
        open("Obstacles", "Person", "Smart AI");
        click(2, 2);
        press("All games");
        QVERIFY(!page()->current());
        QTest::qWait(1500);                             // the late move must be dropped
        QVERIFY(!page()->current());
        open("Pyramid");
        QTest::qWait(700);
        QCOMPARE(game().turn(), 0);
    }

    // Two computers play every game to the end through the window
    void computers_finish_data() {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("second");
        for (const auto& g : all_games())
            QTest::newRow(qPrintable(g.name)) << g.name << (g.has_smart_ai ? "Smart AI" : "Random computer");
    }
    void computers_finish() {
        QFETCH(QString, name);
        QFETCH(QString, second);
        open(name, "Random computer", second);
        QElapsedTimer clock;
        clock.start();
        QTRY_VERIFY_WITH_TIMEOUT(game().is_over(), 60000);
        qInfo() << name << status() << clock.elapsed() << "ms";
        shot("finished-" + name);
    }
};

QTEST_MAIN(TestGui)
#include "test_gui.moc"
