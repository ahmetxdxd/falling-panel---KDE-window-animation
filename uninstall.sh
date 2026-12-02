#!/usr/bin/env bash
set -euo pipefail

EFFECT_ID="kwin6_effect_paintingdrop"
CONFIG_ID="kwin_paintingdrop_config"

echo "==> Unloading ${EFFECT_ID} from KWin..."
if command -v qdbus6 >/dev/null 2>&1; then
    qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect "${EFFECT_ID}" >/dev/null 2>&1 || true
fi

QTPATHS_BIN="$(command -v qtpaths6 || command -v qtpaths-qt6 || command -v /usr/lib/qt6/bin/qtpaths || true)"
if [[ -n "${QTPATHS_BIN}" ]]; then
    PLUGIN_DIR="$("${QTPATHS_BIN}" --plugin-dir)"
else
    PLUGIN_DIR="/usr/lib/qt6/plugins"
fi

echo "==> Removing installed plugin binaries from ${PLUGIN_DIR} (requires sudo)..."
sudo rm -f \
    "${PLUGIN_DIR}/kwin/effects/plugins/${EFFECT_ID}.so" \
    "${PLUGIN_DIR}/kwin/effects/configs/${CONFIG_ID}.so"

# Also clean up legacy JS install if it exists
rm -rf "${HOME}/.local/share/kwin/effects/${EFFECT_ID}"

if command -v qdbus6 >/dev/null 2>&1; then
    qdbus6 org.kde.KWin /KWin org.kde.KWin.reconfigure >/dev/null 2>&1 || true
fi

echo "Done! Painting Drop has been uninstalled."
