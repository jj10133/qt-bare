// BareIPC.cpp

#include "BareIPC.h"
#include "BareWorklet.h"

BareIPC::BareIPC() {}

BareIPC::~BareIPC() {
    close();
}

bool BareIPC::init(BareWorklet &worklet) {
    // Alloc + init IPC — worklet must already be started
    if (bare_ipc_alloc(&m_ipc) != 0) return false;
    if (bare_ipc_init(m_ipc, worklet.handle()) != 0) return false;

    // Alloc + init poll
    if (bare_ipc_poll_alloc(&m_poll) != 0) return false;
    if (bare_ipc_poll_init(m_poll, m_ipc) != 0) return false;

    bare_ipc_poll_set_data(m_poll, this);
    return true;
}

void BareIPC::setReadable(std::function<void(QByteArray)> cb) {
    m_onReadable = std::move(cb);
    // Start epoll watching for incoming JS data
    bare_ipc_poll_start(m_poll, bare_ipc_readable, pollCallback);
}

bool BareIPC::write(const QByteArray &data) {
    if (!m_ipc) return false;
    return bare_ipc_write(
        m_ipc,
        data.constData(),
        static_cast<size_t>(data.size())
    ) >= 0;
}

void BareIPC::close() {
    if (m_poll) { bare_ipc_poll_destroy(m_poll); free(m_poll); m_poll = nullptr; }
    if (m_ipc)  { bare_ipc_destroy(m_ipc);       free(m_ipc);  m_ipc  = nullptr; }
}

// Static epoll callback — fires on bare-kit's epoll thread
void BareIPC::pollCallback(bare_ipc_poll_t *poll, int events) {
    if (!(events & bare_ipc_readable)) return;

    BareIPC    *self = static_cast<BareIPC *>(bare_ipc_poll_get_data(poll));
    bare_ipc_t *ipc  = bare_ipc_poll_get_ipc(poll);
    if (!self->m_onReadable) return;

    void  *data = nullptr;
    size_t len  = 0;

    while (bare_ipc_read(ipc, &data, &len) == 0 && data && len > 0) {
        self->m_onReadable(
            QByteArray(static_cast<const char *>(data), len)
        );
    }
}
