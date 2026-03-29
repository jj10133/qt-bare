#pragma once
#include <QMainWindow>
#include <QTextEdit>
#include <QLabel>

class BareWorker;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onMessageFromJS(const QByteArray &data);
    void onRuntimeReady();
    void onRuntimeError(const QString &error);

private:
    void log(const QString &prefix, const QString &text, const QString &color);

    BareWorker *m_worker = nullptr;
    QTextEdit  *m_log    = nullptr;
    QLabel     *m_status = nullptr;
};
