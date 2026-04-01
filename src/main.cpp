#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "BareWorker.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("hello-bare-qt");

    qmlRegisterType<BareWorker>("BareKit", 1, 0, "BareWorker");

    QQmlApplicationEngine engine;

    QString jsDir = QCoreApplication::applicationDirPath() + "/js";
    engine.rootContext()->setContextProperty("jsDir", jsDir);

    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
