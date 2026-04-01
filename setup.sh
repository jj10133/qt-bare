#!/bin/bash
# setup.sh — run once to build bare-kit and populate bare-sdk/

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SDK_DIR="$SCRIPT_DIR/bare-sdk"
BARE_KIT_REPO="${BARE_KIT_REPO:-https://github.com/holepunchto/bare-kit}"
BARE_KIT_DIR="$SCRIPT_DIR/.bare-kit-src"

echo ""
echo "╔══════════════════════════════════════════╗"
echo "║        qt-bare-template setup            ║"
echo "╚══════════════════════════════════════════╝"
echo ""

# ── Check dependencies ────────────────────────────────────────────────────────

check() {
  if ! command -v "$1" &>/dev/null; then
    echo "❌  $1 not found. $2"
    exit 1
  fi
  echo "✅  $1 found"
}

echo "Checking dependencies..."
check git "sudo dnf install git"
check node "https://nodejs.org or: nvm install 20"
check npm "comes with node"
check cmake "sudo dnf install cmake"
check make "sudo dnf install make"
check cc "sudo dnf install gcc"
echo ""

# ── Install bare-make ─────────────────────────────────────────────────────────

if ! command -v bare-make &>/dev/null; then
  echo "Installing bare-make..."
  npm config set prefix "$HOME/.npm-global"
  export PATH="$HOME/.npm-global/bin:$PATH"
  npm install -g bare-make
  echo "✅  bare-make installed"
  echo ""
  echo "⚠️   Add to ~/.bashrc: export PATH=\"\$HOME/.npm-global/bin:\$PATH\""
  echo ""
else
  echo "✅  bare-make found"
fi

# ── Clone bare-kit ────────────────────────────────────────────────────────────

if [ ! -d "$BARE_KIT_DIR" ]; then
  echo "Cloning bare-kit..."
  git clone "$BARE_KIT_REPO" "$BARE_KIT_DIR"
  echo "✅  bare-kit cloned"
else
  echo "✅  bare-kit already cloned (skipping)"
fi
echo ""

# ── Install bare-kit npm deps ─────────────────────────────────────────────────

echo "Installing bare-kit npm dependencies..."
cd "$BARE_KIT_DIR"
npm install
echo "✅  npm install done"
echo ""

# ── Generate + build bare-kit ─────────────────────────────────────────────────

echo "Generating build system (downloads V8 — may take a few minutes)..."
bare-make generate
echo "✅  build system generated"
echo ""

echo "Building bare-kit..."
bare-make build
echo "✅  bare-kit built"
echo ""

# ── Build libutf ──────────────────────────────────────────────────────────────

LIBUTF_SRC="$BARE_KIT_DIR/build/_deps/github+holepunchto+libutf-src"
LIBUTF_BUILD="$LIBUTF_SRC/build"

if [ ! -f "$LIBUTF_BUILD/libutf.a" ]; then
  echo "Building libutf..."
  mkdir -p "$LIBUTF_BUILD"
  cd "$LIBUTF_BUILD"
  cmake .. -DCMAKE_BUILD_TYPE=Release
  make -j"$(nproc)"
  echo "✅  libutf built"
else
  echo "✅  libutf already built (skipping)"
fi
echo ""

# ── Populate bare-sdk/ ────────────────────────────────────────────────────────

echo "Populating bare-sdk/..."

# Create directories first
mkdir -p "$SDK_DIR/include/linux"
mkdir -p "$SDK_DIR/include/posix"
mkdir -p "$SDK_DIR/lib"

DEPS="$BARE_KIT_DIR/build/_deps"

# Headers
cp "$BARE_KIT_DIR/shared/worklet.h" "$SDK_DIR/include/"
cp "$BARE_KIT_DIR/shared/ipc.h" "$SDK_DIR/include/"
cp "$BARE_KIT_DIR/shared/suspension.h" "$SDK_DIR/include/"
cp "$BARE_KIT_DIR/shared/linux/ipc.h" "$SDK_DIR/include/linux/"
cp "$BARE_KIT_DIR/shared/linux/suspension.h" "$SDK_DIR/include/linux/"
cp "$BARE_KIT_DIR/shared/posix/ipc.h" "$SDK_DIR/include/posix/"
cp "$DEPS/github+holepunchto+bare-src/include/bare.h" "$SDK_DIR/include/"
cp "$DEPS/github+holepunchto+libjs-src/include/js.h" "$SDK_DIR/include/"
cp "$DEPS/github+holepunchto+libutf-src/include/utf.h" "$SDK_DIR/include/"
cp -r "$DEPS/github+holepunchto+libutf-src/include/utf" "$SDK_DIR/include/"
cp "$DEPS/github+libuv+libuv-src/include/uv.h" "$SDK_DIR/include/"

# Libraries
cp "$BARE_KIT_DIR/build/linux/libbare-kit.so" "$SDK_DIR/lib/"
cp "$DEPS/github+libuv+libuv-build/libuv.so" "$SDK_DIR/lib/"
find "$DEPS/github+libuv+libuv-build" -name "libuv.so*" \
  -exec cp {} "$SDK_DIR/lib/" \; 2>/dev/null || true

echo "✅  bare-sdk/ populated"
echo ""

# ── Done ──────────────────────────────────────────────────────────────────────

echo "╔══════════════════════════════════════════╗"
echo "║            Setup complete!               ║"
echo "╚══════════════════════════════════════════╝"
echo ""
echo "Now build:"
echo "  mkdir -p build && cd build"
echo "  cmake -DCMAKE_PREFIX_PATH=/home/\$USER/Qt/6.11.0/gcc_64 .."
echo "  make -j\$(nproc)"
echo "  ./hello-bare-qt"
echo ""
