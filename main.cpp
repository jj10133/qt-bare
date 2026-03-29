#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("hello-bare-qt");
    MainWindow w;
    w.show();
    return app.exec();
}
