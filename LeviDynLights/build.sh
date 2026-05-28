#!/data/data/com.termux/files/usr/bin/bash
set -e

# ============================================================
# LeviDynLights — Termux build script
# Target: arm64-v8a, Android API 21, NDK r26d
# ============================================================

NDK_VER="r26d"
NDK_DIR="$HOME/android-ndk-${NDK_VER}"
NDK_ZIP="android-ndk-${NDK_VER}-linux.zip"
NDK_URL="https://dl.google.com/android/repository/${NDK_ZIP}"
ABI="arm64-v8a"
API="21"

ROOT_DIR="$(cd "$(dirname "$0")" && pwd)"
EXT_DIR="${ROOT_DIR}/external"
DOBBY_DIR="${EXT_DIR}/dobby"
BUILD_DIR="${ROOT_DIR}/build"

echo "🛠️  LeviDynLights build starting..."

# ---------- 1. Termux deps ----------
echo "📦 Ensuring Termux packages..."
pkg install -y clang cmake ninja make wget unzip git python || true

# ---------- 2. Android NDK ----------
if [ ! -d "${NDK_DIR}" ]; then
    echo "⬇️  Downloading Android NDK ${NDK_VER}..."
    cd "$HOME"
    wget -q --show-progress "${NDK_URL}" -O "${NDK_ZIP}"
    echo "📂 Extracting NDK..."
    unzip -q "${NDK_ZIP}"
    rm -f "${NDK_ZIP}"
fi
export ANDROID_NDK_HOME="${NDK_DIR}"
echo "✅ ANDROID_NDK_HOME=${ANDROID_NDK_HOME}"

# ---------- 3. Dobby ----------
mkdir -p "${EXT_DIR}"
if [ ! -d "${DOBBY_DIR}" ]; then
    echo "⬇️  Cloning Dobby (inline hooking)..."
    git clone --depth 1 https://github.com/jmpews/Dobby.git "${DOBBY_DIR}"
fi

# ---------- 4. Configure & build ----------
mkdir -p "${BUILD_DIR}"
cd "${ROOT_DIR}"

cmake -S . -B "${BUILD_DIR}/cmake" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="${ANDROID_NDK_HOME}/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="${ABI}" \
    -DANDROID_PLATFORM="android-${API}" \
    -DANDROID_STL=c++_static \
    -DCMAKE_BUILD_TYPE=Release

cmake --build "${BUILD_DIR}/cmake" --parallel

echo ""
echo "✅ Build completed successfully."
echo ""
echo "📦 Output:"
echo "   ${BUILD_DIR}/libDynLights.so"
echo ""
echo "🚀 Ready for Levi Launchroid."
