#!/usr/bin/env bash
set -euo pipefail

EFFECT_ID="kwin6_effect_paintingdrop"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
OLD_JS_DIR="${HOME}/.local/share/kwin/effects/${EFFECT_ID}"

echo "==> Building Painting Drop (Native C++ KWin 6 OffscreenEffect)..."

GENERATOR_ARGS=()
if command -v ninja >/dev/null 2>&1; then
    GENERATOR_ARGS=(-G Ninja)
fi

cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" "${GENERATOR_ARGS[@]}" -DCMAKE_BUILD_TYPE=Release
cmake --build "${BUILD_DIR}" -j"$(nproc)"

echo "==> Unloading any previous version from KWin..."
if command -v qdbus6 >/dev/null 2>&1; then
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect "${EFFECT_ID}" >/dev/null 2>&1 || true
fi

# Remove legacy scripted JS version so KWin cannot load it instead of the C++ binary
if [[ -d "${OLD_JS_DIR}" ]]; then
    echo "==> Removing legacy JS scripted effect from ${OLD_JS_DIR}..."
    rm -rf "${OLD_JS_DIR}"
fi

echo "==> Installing native C++ plugin into Qt 6 KWin plugin directory (requires sudo)..."
sudo cmake --install "${BUILD_DIR}"

# Enable Painting Drop and disable conflicting window open/close effects in kwinrc
if command -v kwriteconfig6 >/dev/null 2>&1; then
    echo "==> Configuring kwinrc to enable ${EFFECT_ID}..."
    kwriteconfig6 --file kwinrc --group Plugins --key "${EFFECT_ID}Enabled" true
    for conflicting in scale fade glide fallapart kwin6_effect_fire bouncingWindows kwin-effect-dusen-pencere; do
        kwriteconfig6 --file kwinrc --group Plugins --key "${conflicting}Enabled" false
    done
fi

echo "==> Reloading KWin and loading native C++ plugin..."
LOADED="false"
if command -v qdbus6 >/dev/null 2>&1; then
    for conflicting in scale fade glide fallapart kwin6_effect_fire bouncingWindows; do
        qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect "${conflicting}" >/dev/null 2>&1 || true
    done
    qdbus6 org.kde.KWin /KWin org.kde.KWin.reconfigure >/dev/null 2>&1 || true
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect "${EFFECT_ID}" >/dev/null 2>&1 || true
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect "${EFFECT_ID}" >/dev/null 2>&1 || true

    if qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadedEffects 2>/dev/null | grep -qw "${EFFECT_ID}"; then
        LOADED="true"
    fi
fi

echo ""
if [[ "${LOADED}" == "true" ]]; then
    echo "SUCCESS! Native C++ '${EFFECT_ID}' is installed and ACTIVE in KWin right now."
    echo "Close any window to test it immediately!"
else
    echo "Installed! KWin has not loaded the new native .so yet."
    echo "Please log out and log back in once, or run: kcmshell6 kcm_animations"
fi
echo ""
echo "Settings: System Settings -> Animations -> Window open/close animation -> Painting Drop"
