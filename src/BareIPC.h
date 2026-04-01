#pragma once
// BareIPC.h — C++ wrapper around bare_ipc_t
// Mirrors the ObjC BareIPC API.

#include <functional>
#include <QByteArray>

#define BARE_KIT_LINUX
#include <ipc.h>

class BareWorklet;

class BareIPC {
public:
    BareIPC();
    ~BareIPC();

    // Init IPC from a started worklet — call AFTER BareWorklet::start()
    bool init(BareWorklet &worklet);

    // Write data to JS (Qt → JS)
    bool write(const QByteArray &data);

    // Callback fired when JS writes data (JS → Qt)
    // Called from a background epoll thread — use Qt::QueuedConnection
    // if you post to the UI from here.
    void setReadable(std::function<void(QByteArray)> cb);

    void close();

private:
    bare_ipc_t      *m_ipc  = nullptr;
    bare_ipc_poll_t *m_poll = nullptr;
    std::function<void(QByteArray)> m_onReadable;

    static void pollCallback(bare_ipc_poll_t *poll, int events);
};
