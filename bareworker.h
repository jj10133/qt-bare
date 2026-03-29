#pragma once
#include <QThread>
#include <QString>

// Forward declare bare-kit types so we don't need to include bare-kit
// headers in this header file.
typedef struct bare_worklet_s bare_worklet_t;
typedef struct bare_ipc_s     bare_ipc_t;
typedef struct bare_ipc_poll_s bare_ipc_poll_t;

class BareWorker : public QThread
{
    Q_OBJECT
public:
    explicit BareWorker(const QString &appJsPath, QObject *parent = nullptr);
    ~BareWorker();

signals:
    void messageFromJS(const QByteArray &data);
    void runtimeReady();
    void runtimeError(const QString &error);

public slots:
    // Send raw bytes to JS (BareKit.IPC receives them)
    void sendToJS(const QByteArray &data);

protected:
    void run() override;

private:
    QString          m_appJsPath;
    bare_worklet_t  *m_worklet = nullptr;
    bare_ipc_t      *m_ipc     = nullptr;
    bare_ipc_poll_t *m_poll    = nullptr;
};
