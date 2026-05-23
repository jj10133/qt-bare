# qt-bare

**Qt6 + Bare runtime template.** A C++/QML host that embeds a [Bare](https://github.com/holepunchto/bare) JS worklet via [bare-kit](https://github.com/holepunchto/bare-kit), with bidirectional IPC.

The same JS runs in Qt, Pear, mobile, and embedded — without Node.

---

## What you get

- **`BareWorker`** — a `QThread` that owns one Bare worklet + its IPC channel. Exposed to QML as `BareKit.BareWorker`.
- **`BareWorklet`** — C++ wrapper over `bare_worklet_*` (alloc, init, start, suspend, resume, terminate). Auto-prepends a `console.log` → IPC bootstrap so JS logs surface in your Qt UI instead of vanishing to journald.
- **`BareIPC`** — C++ wrapper over `bare_ipc_*` (alloc, init, write, poll-read via epoll/uv).
- **Lifecycle wired to the Qt window** — `bare.suspend(5000)` on minimize, `bare.resume()` on restore (mirrors `bare-ios`).
- **Structured JSON-over-IPC** message protocol (see `src/qml/Main.qml`'s `onReceived` for the parse pattern).

---

## Quick start

```bash
# 1. One-time setup — downloads + builds bare-kit, populates ./bare-sdk
./setup.sh

# 2. Build the Qt app
mkdir -p build && cd build
cmake -DCMAKE_PREFIX_PATH=/home/$USER/Qt/6.11.0/gcc_64 ..
make -j$(nproc)

# 3. Run
./hello-bare-qt
```

**Requirements:** git, node ≥ 20, npm, cmake ≥ 3.16, make, gcc/clang, Qt6 (Core, Widgets, Quick, Qml).

Currently Linux x64 only — see [Cross-platform notes](#cross-platform-notes) below.

---

## Editing the JS side

The Qt app loads `js/app.js` by default. Edit + restart the Qt app — no rebuild needed for JS changes:

```js
// js/app.js
const { IPC } = BareKit
const EventEmitter = require('bare-events')

IPC.on('data', chunk => {
  // bytes from Qt land here
})

IPC.write(Buffer.from(JSON.stringify({ type: 'hello', from: 'bare' })))
```

For production, bundle to a single file:

```bash
cd js && npm install && npm run bundle
# Then point BareWorker.jsPath at "app.bundle" instead of "app.js"
```

`BareWorklet` auto-skips the `console.log` bootstrap when the path ends in `.bundle` (the bundle is expected to handle its own console).

---

## Architecture

```
┌─────────────────────────────────────────────┐
│  Qt main thread                             │
│  ┌─────────────┐    ┌────────────────────┐ │
│  │  QML UI     │◄──►│ BareWorker (QML)   │ │
│  │  Main.qml   │    │  ─ jsPath          │ │
│  └─────────────┘    │  ─ send(str)       │ │
│                     │  ─ readyChanged    │ │
│                     │  ─ received(str)   │ │
│                     │  ─ error(str)      │ │
│                     └────────┬───────────┘ │
└──────────────────────────────┼─────────────┘
                               │ QThread
┌──────────────────────────────▼─────────────┐
│  BareWorker thread                          │
│  ┌──────────────┐   ┌────────────────────┐ │
│  │ BareWorklet  │◄─►│      BareIPC       │ │
│  │  ─ bare-kit  │   │  ─ uv epoll poll   │ │
│  │  ─ V8 runtime│   │  ─ bidirectional   │ │
│  └──────┬───────┘   └─────────┬──────────┘ │
└─────────┼─────────────────────┼────────────┘
          │ runs JS              │ pipe fds
┌─────────▼─────────────────────▼────────────┐
│  Bare runtime (your js/app.js)              │
│   ─ require('bare-events'), ('bare-fs'), … │
│   ─ BareKit.IPC.write / .on('data')        │
└─────────────────────────────────────────────┘
```

The IPC payload is bytes — both sides agree on the shape. This template uses JSON envelopes (`{ type, level, text }` for console forwarding) but you can use whatever you want: CBOR, length-prefixed frames, Protomux channels, raw bytes.

---

## Going further

Everything below is **optional**. The base template gives you the wiring; these are patterns that make qt-bare useful for real apps.

### Cross-platform notes

`CMakeLists.txt` and `setup.sh` are currently Linux/x64 only. The bare-kit headers and library names differ on each platform:

- **macOS:** `bare-kit/build/darwin/libbare-kit.dylib`, headers in `shared/darwin/` and `shared/posix/`. Use `bare-pack --target darwin-arm64` (or `darwin-x64`).
- **Windows:** `bare-kit/build/windows/bare-kit.dll`, headers in `shared/win32/`. Use `bare-pack --target win32-x64`.

Conditional `target_link_libraries` blocks in `CMakeLists.txt` + a `setup.sh` path switch get you most of the way.

### Typed RPC on top of `BareIPC::write`

The current `BareIPC` delivers raw bytes; each consumer rolls its own framing + dispatch. A small request/response correlator (id + JSON envelope) lets QML do `await bare.call('method', args)` instead of hand-matching events. ~30 lines on each side.

### Hot-reload of JS

Restart the worklet without tearing down Qt — huge DX win during development. `BareWorker::terminate()` + re-run is the building block; wire a `QFileSystemWatcher` on `jsPath` and you're done.

### Configurable memory limit

`BareWorklet::BareWorklet()` hardcodes 32 MB. Expose `setMemoryLimit` (and a QML property) so apps can opt into more (or less) without recompiling.

### Multiple worklets in one process

`BareWorker` currently hosts exactly one worklet. Refactoring to allow N worklets in the same Qt process (each on its own thread or sharing one event loop) lets you isolate different JS workloads — useful for plugin sandboxes, per-tab isolation, or one-worklet-per-feature decomposition.

---

## File map

```
.
├── CMakeLists.txt          # Qt + bare-kit linkage
├── setup.sh                # Builds bare-kit → bare-sdk/
├── src/
│   ├── main.cpp            # Qt app entry, registers BareWorker for QML
│   ├── BareWorklet.{h,cpp} # C++ wrapper over bare-kit's worklet API
│   ├── BareIPC.{h,cpp}     # C++ wrapper over bare-kit's IPC + uv poll
│   ├── BareWorker.{h,cpp}  # QThread that owns one worklet + IPC; QML-exposed
│   ├── qml.qrc             # Qt resource bundle
│   └── qml/Main.qml        # The actual UI
└── js/
    ├── app.js              # Your Bare-side JS (or app.bundle in prod)
    └── package.json        # bare-events + bare-pack
```

---

## License

(Inherit from upstream — set this however you like.)
