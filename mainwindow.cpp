#include "mainwindow.h"
#include "bareworker.h"

#include <QVBoxLayout>
#include <QDateTime>
#include <QScrollBar>
#include <QCoreApplication>
#include <QFile>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Bare JS + Qt — Hello World");
    resize(700, 400);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *layout = new QVBoxLayout(central);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(6);

    m_status = new QLabel("⏳  Starting Bare JS runtime...", this);
    m_status->setStyleSheet("font-weight:bold; padding:4px;");
    layout->addWidget(m_status);

    m_log = new QTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setFont(QFont("Monospace", 10));
    m_log->setStyleSheet("background:#1e1e2e; color:#cdd6f4;");
    layout->addWidget(m_log);

    // Find app.js
    QString appJsPath;
    for (const QString &dir : {
             QCoreApplication::applicationDirPath(),
             QCoreApplication::applicationDirPath() + "/../..",
         }) {
        QString c = dir + "/app.js";
        if (QFile::exists(c)) { appJsPath = c; break; }
    }

    if (appJsPath.isEmpty()) {
        log("[error]", "app.js not found", "#f38ba8");
        return;
    }

    log("[qt]", "Qt started", "#89b4fa");
    log("[qt]", "Loading app.js from: " + appJsPath, "#89b4fa");

    m_worker = new BareWorker(appJsPath, this);
    connect(m_worker, &BareWorker::messageFromJS, this, &MainWindow::onMessageFromJS);
    connect(m_worker, &BareWorker::runtimeReady,  this, &MainWindow::onRuntimeReady);
    connect(m_worker, &BareWorker::runtimeError,  this, &MainWindow::onRuntimeError);
    m_worker->start();
}

MainWindow::~MainWindow() {
    if (m_worker && m_worker->isRunning()) {
        m_worker->quit();
        m_worker->wait(2000);
    }
}

void MainWindow::onRuntimeReady() {
    m_status->setText("🟢  Bare JS runtime ready");
    m_status->setStyleSheet("font-weight:bold; padding:4px; color:green;");
    log("[qt]", "BareKit.IPC is live", "#89b4fa");
}

void MainWindow::onRuntimeError(const QString &err) {
    m_status->setText("🔴  " + err);
    m_status->setStyleSheet("font-weight:bold; padding:4px; color:red;");
    log("[error]", err, "#f38ba8");
}

void MainWindow::onMessageFromJS(const QByteArray &data) {
    log("[js]", QString::fromUtf8(data).trimmed(), "#a6e3a1");
}

void MainWindow::log(const QString &prefix, const QString &text, const QString &color) {
    QString ts   = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString html = QString(
        "<span style='color:#585b70;'>%1</span> "
        "<span style='color:%2;font-weight:bold;'>%3</span> "
        "<span style='color:#cdd6f4;'>%4</span>"
    ).arg(ts, color, prefix.toHtmlEscaped(), text.toHtmlEscaped());
    m_log->append(html);
    m_log->verticalScrollBar()->setValue(m_log->verticalScrollBar()->maximum());
}
