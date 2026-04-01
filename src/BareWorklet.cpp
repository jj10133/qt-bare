// BareWorklet.cpp

#include "BareWorklet.h"

#include <QFile>
#include <cstring>

// ── Bootstrap ─────────────────────────────────────────────────────────────────
// Injected before user's app.js/.bundle
// Forwards console.log/warn/error to Qt via IPC so they appear in the UI
// instead of going silently to journald.

static const char *BOOTSTRAP = R"JS(
// Forward console output to Qt via IPC
const _ipc = BareKit.IPC
const _send = (level, args) => {
  const text = args.map(a => {
    if (typeof a === 'string') return a
    try { return JSON.stringify(a) } catch (_) { return String(a) }
  }).join(' ')
  _ipc.write(Buffer.from(JSON.stringify({ type: 'console', level, text })))
}

const _console = global.console
global.console = {
  log:   (...a) => { _send('log',   a); _console.log(...a) },
  warn:  (...a) => { _send('warn',  a); _console.warn(...a) },
  error: (...a) => { _send('error', a); _console.error(...a) },
  info:  (...a) => { _send('info',  a); _console.info(...a) },
}
)JS";

BareWorklet::BareWorklet() {
    memset(&m_opts, 0, sizeof(m_opts));
    m_opts.memory_limit = 32 * 1024 * 1024;
}

BareWorklet::~BareWorklet() {
    if (m_worklet) {
        if (m_started) bare_worklet_terminate(m_worklet);
        bare_worklet_destroy(m_worklet);
        free(m_worklet);
        m_worklet = nullptr;
    }
}

void BareWorklet::setMemoryLimit(size_t bytes) {
    m_opts.memory_limit = bytes;
}

void BareWorklet::setAssets(const QString &path) {
    m_assetsPath = path.toUtf8();
    m_opts.assets = m_assetsPath.constData();
}

bool BareWorklet::start(const QString &jsPath) {
    if (bare_worklet_alloc(&m_worklet) != 0) return false;
    if (bare_worklet_init(m_worklet, &m_opts) != 0) return false;

    // Load user source
    QFile file(jsPath);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QByteArray userSource = file.readAll();
    file.close();

    // Prepend bootstrap — console.log forwarding + then user code
    // For .bundle files skip bootstrap injection (bundle handles its own console)
    if (jsPath.endsWith(".bundle")) {
        m_source = userSource;
    } else {
        m_source = QByteArray(BOOTSTRAP) + "\n" + userSource;
    }

    uv_buf_t buf = uv_buf_init(
        m_source.data(),
        static_cast<unsigned int>(m_source.size())
    );

    QByteArray filename = jsPath.toUtf8();
    int rc = bare_worklet_start(m_worklet, filename.constData(), &buf, 0, nullptr);
    if (rc != 0) return false;

    m_started = true;
    return true;
}

void BareWorklet::suspend(int lingerMs) {
    if (m_worklet && m_started) bare_worklet_suspend(m_worklet, lingerMs);
}

void BareWorklet::resume() {
    if (m_worklet && m_started) bare_worklet_resume(m_worklet);
}

void BareWorklet::terminate() {
    if (m_worklet && m_started) {
        bare_worklet_terminate(m_worklet);
        m_started = false;
    }
}
