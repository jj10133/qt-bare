#pragma once
// BareWorklet.h — C++ wrapper around bare_worklet_t
// Mirrors the ObjC BareKit API for familiarity.

#include <QString>
#include <QByteArray>

#define BARE_KIT_LINUX
#include <worklet.h>
#include <ipc.h>

class BareWorklet {
public:
    BareWorklet();
    ~BareWorklet();

    // Configure before calling start()
    void setMemoryLimit(size_t bytes);
    void setAssets(const QString &path);

    // Start the JS runtime — loads file, spawns thread
    // Supports .js and .bundle (bare detects by extension)
    bool start(const QString &jsPath);

    // Lifecycle — matches bare-ios API exactly
    void suspend(int lingerMs = 0);
    void resume();
    void terminate();

    // Internal — used by BareIPC
    bare_worklet_t *handle() { return m_worklet; }
    bool isStarted() const   { return m_started; }

private:
    bare_worklet_t         *m_worklet  = nullptr;
    bare_worklet_options_t  m_opts     = {};
    bool                    m_started  = false;
    QByteArray              m_source;     // keeps JS source buffer alive
    QByteArray              m_assetsPath; // keeps assets path string alive
};
