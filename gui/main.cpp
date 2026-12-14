#include "MainWindow.h"

#include <QApplication>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Board Games");
    QApplication::setStyle("Fusion");
    MainWindow window;
    window.show();
    return app.exec();
}
