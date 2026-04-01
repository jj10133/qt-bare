#pragma once
// BareWorker.h — Qt/QML bridge
// Register in main.cpp: qmlRegisterType<BareWorker>("BareKit", 1, 0, "BareWorker");

#include <QThread>
#include <QString>
#include "BareWorklet.h"
#include "BareIPC.h"

class BareWorker : public QThread
{
    Q_OBJECT
    Q_PROPERTY(QString jsPath READ jsPath  WRITE setJsPath NOTIFY jsPathChanged)
    Q_PROPERTY(bool    ready  READ isReady                 NOTIFY readyChanged)

public:
    explicit BareWorker(QObject *parent = nullptr);

    QString jsPath() const   { return m_jsPath; }
    void setJsPath(const QString &p) { m_jsPath = p; emit jsPathChanged(); }
    bool isReady() const     { return m_ready; }

signals:
    void received(const QString &data);
    void readyChanged();
    void jsPathChanged();
    void error(const QString &msg);

public slots:
    Q_INVOKABLE void send(const QString &data);
    Q_INVOKABLE void suspend(int lingerMs = 0);
    Q_INVOKABLE void resume();
    Q_INVOKABLE void terminate();

protected:
    void run() override;

private:
    QString     m_jsPath;
    bool        m_ready = false;
    BareWorklet m_worklet;
    BareIPC     m_ipc;
};
