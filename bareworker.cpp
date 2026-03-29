#include "bareworker.h"

#include <QDebug>
#include <QFile>

#define BARE_KIT_LINUX
#include <worklet.h>
#include <ipc.h>

#include <cstring>

static void on_ipc_readable(bare_ipc_poll_t *poll, int events) {
    if (!(events & bare_ipc_readable)) return;

    BareWorker *worker = static_cast<BareWorker *>(bare_ipc_poll_get_data(poll));
    bare_ipc_t *ipc    = bare_ipc_poll_get_ipc(poll);

    void  *data = nullptr;
    size_t len  = 0;

    while (bare_ipc_read(ipc, &data, &len) == 0 && data && len > 0) {
        qDebug() << "[bare] IPC readable, len:" << len;
        emit worker->messageFromJS(QByteArray(static_cast<const char *>(data), len));
    }
}

BareWorker::BareWorker(const QString &appJsPath, QObject *parent)
    : QThread(parent), m_appJsPath(appJsPath)
{}

BareWorker::~BareWorker() {
    if (m_poll)    { bare_ipc_poll_destroy(m_poll);   free(m_poll); }
    if (m_ipc)     { bare_ipc_destroy(m_ipc);         free(m_ipc); }
    if (m_worklet) { bare_worklet_destroy(m_worklet); free(m_worklet); }
}

void BareWorker::sendToJS(const QByteArray &data) {
    if (!m_ipc) return;
    bare_ipc_write(m_ipc, data.constData(), static_cast<size_t>(data.size()));
}

void BareWorker::run() {
    qDebug() << "[bare] run() started";

    // 1. Allocate + init worklet
    int rc = bare_worklet_alloc(&m_worklet);
    qDebug() << "[bare] worklet_alloc rc:" << rc;
    if (rc != 0) { emit runtimeError("bare_worklet_alloc failed"); return; }

    bare_worklet_options_t opts;
    memset(&opts, 0, sizeof(opts));
    opts.memory_limit = 32 * 1024 * 1024;
    rc = bare_worklet_init(m_worklet, &opts);
    qDebug() << "[bare] worklet_init rc:" << rc;
    if (rc != 0) { emit runtimeError("bare_worklet_init failed"); return; }

    // 2. Load app.js source
    QFile file(m_appJsPath);
    if (!file.open(QIODevice::ReadOnly)) {
        emit runtimeError("Cannot open app.js: " + m_appJsPath);
        return;
    }
    QByteArray source = file.readAll();
    file.close();
    qDebug() << "[bare] app.js loaded, size:" << source.size();

    uv_buf_t source_buf = uv_buf_init(
        source.data(), static_cast<unsigned int>(source.size()));

    // 3. Start worklet FIRST — the uv_barrier inside bare_worklet_start blocks
    //    until the JS thread has initialised and set worklet->incoming/outgoing.
    //    Only after this point are the pipe fds valid for bare_ipc_init.
    QByteArray filename = m_appJsPath.toUtf8();
    rc = bare_worklet_start(m_worklet, filename.constData(), &source_buf, 0, nullptr);
    qDebug() << "[bare] worklet_start rc:" << rc;
    qDebug() << "[bare] worklet incoming fd:" << m_worklet->incoming;
    qDebug() << "[bare] worklet outgoing fd:" << m_worklet->outgoing;
    if (rc != 0) { emit runtimeError(QString("bare_worklet_start failed: %1").arg(rc)); return; }

    // 4. NOW init IPC — pipe fds are valid after worklet_start returns
    rc = bare_ipc_alloc(&m_ipc);
    qDebug() << "[bare] ipc_alloc rc:" << rc;
    if (rc != 0) { emit runtimeError("bare_ipc_alloc failed"); return; }

    rc = bare_ipc_init(m_ipc, m_worklet);
    qDebug() << "[bare] ipc_init rc:" << rc;
    qDebug() << "[bare] ipc incoming fd:" << m_ipc->incoming;
    qDebug() << "[bare] ipc outgoing fd:" << m_ipc->outgoing;
    if (rc != 0) { emit runtimeError("bare_ipc_init failed"); return; }

    // 5. Set up poll AFTER IPC has valid fds
    rc = bare_ipc_poll_alloc(&m_poll);
    if (rc != 0) { emit runtimeError("bare_ipc_poll_alloc failed"); return; }

    rc = bare_ipc_poll_init(m_poll, m_ipc);
    if (rc != 0) { emit runtimeError("bare_ipc_poll_init failed"); return; }

    bare_ipc_poll_set_data(m_poll, this);
    rc = bare_ipc_poll_start(m_poll, bare_ipc_readable, on_ipc_readable);
    qDebug() << "[bare] poll_start rc:" << rc;

    qDebug() << "[bare] all set — waiting for JS messages";
    emit runtimeReady();

    exec(); // keep thread alive for poll callbacks
}
