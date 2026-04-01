// BareWorker.cpp

#include "BareWorker.h"
#include <QMetaObject>
#include <QCoreApplication>

BareWorker::BareWorker(QObject *parent) : QThread(parent) {
    // Clean shutdown when Qt app quits
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this]() {
        terminate();
        quit();
        wait(3000);
    });
}

void BareWorker::send(const QString &data)  { m_ipc.write(data.toUtf8()); }
void BareWorker::suspend(int lingerMs)       { m_worklet.suspend(lingerMs); }
void BareWorker::resume()                    { m_worklet.resume(); }
void BareWorker::terminate()                 { m_worklet.terminate(); }

void BareWorker::run() {
    // 1. Start worklet
    if (!m_worklet.start(m_jsPath)) {
        emit error("Failed to start worklet: " + m_jsPath);
        return;
    }

    // 2. Init IPC after worklet started — pipe fds are valid now
    if (!m_ipc.init(m_worklet)) {
        emit error("Failed to init IPC");
        return;
    }

    // 3. Readable callback — forward JS data to Qt signal (queued, thread-safe)
    m_ipc.setReadable([this](QByteArray data) {
        QMetaObject::invokeMethod(this, [this, data]() {
            emit received(QString::fromUtf8(data));
        }, Qt::QueuedConnection);
    });

    // 4. Signal ready on the Qt main thread
    QMetaObject::invokeMethod(this, [this]() {
        m_ready = true;
        emit readyChanged();
    }, Qt::QueuedConnection);

    exec(); // keep thread alive for IPC poll callbacks
}
