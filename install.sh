#!/usr/bin/env bash
# Build and install the "Standard Menu + System Monitor" containment action,
# then point only the panel right-click binding at it.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PLUGIN_ID="com.michaelrooplall.plasma-panel-menu-extender"
STOCK_ID="org.kde.contextmenu"

QT_PLUGIN_ROOT="$HOME/.local/lib/x86_64-linux-gnu/qt6/plugins"
PLUGIN_DIR="$QT_PLUGIN_ROOT/plasma/containmentactions"
BUILD_DIR="$ROOT/build"
ENV_FILE="$HOME/.config/environment.d/90-plasma-local-plugins.conf"
APPLETSRC="$HOME/.config/plasma-org.kde.plasma.desktop-appletsrc"
SERVICE="plasma-plasmashell.service"

echo "==> Building"
cmake -Wno-dev -S "$ROOT" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$BUILD_DIR" -j"$(nproc)"

BUILT="$BUILD_DIR/plugin/$PLUGIN_ID.so"
[ -f "$BUILT" ] || { echo "Build output missing: $BUILT" >&2; exit 1; }

echo "==> Installing plugin to $PLUGIN_DIR"
mkdir -p "$PLUGIN_DIR"
install -m 755 "$BUILT" "$PLUGIN_DIR/$PLUGIN_ID.so"

echo "==> Writing $ENV_FILE"
mkdir -p "$(dirname "$ENV_FILE")"
cat >"$ENV_FILE" <<EOF
QT_PLUGIN_PATH=$QT_PLUGIN_ROOT
EOF

# Make the plugin path known to the systemd user manager for this session too.
# environment.d is read at login/daemon-reload; set-environment covers the
# case where the generator has not re-run in the current login session.
systemctl --user daemon-reload || true
if ! systemctl --user show-environment | grep -qx "QT_PLUGIN_PATH=$QT_PLUGIN_ROOT"; then
    systemctl --user set-environment "QT_PLUGIN_PATH=$QT_PLUGIN_ROOT"
fi
echo "    manager QT_PLUGIN_PATH: $(systemctl --user show-environment | grep '^QT_PLUGIN_PATH=' || echo '(unset?)')"

# Stop plasmashell before editing its config so it cannot overwrite our edit
# with its in-memory copy while shutting down.
was_active=0
if systemctl --user is-active --quiet "$SERVICE"; then
    was_active=1
    echo "==> Stopping $SERVICE"
    systemctl --user stop "$SERVICE"
fi

restore_stock() {
    python3 "$ROOT/panel-binding.py" "$APPLETSRC" "$STOCK_ID" >/dev/null || true
    systemctl --user reset-failed "$SERVICE" >/dev/null 2>&1 || true
    systemctl --user start "$SERVICE" || true
}

if [ -f "$APPLETSRC" ] && [ ! -f "$APPLETSRC.bak-panel-menu-extender" ]; then
    echo "==> Backing up appletsrc -> $APPLETSRC.bak-panel-menu-extender"
    cp -a "$APPLETSRC" "$APPLETSRC.bak-panel-menu-extender"
fi

echo "==> Wiring panel right-click binding"
python3 "$ROOT/panel-binding.py" "$APPLETSRC" "$PLUGIN_ID"

echo "==> Starting $SERVICE"
systemctl --user reset-failed "$SERVICE" >/dev/null 2>&1 || true
if ! systemctl --user start "$SERVICE"; then
    echo "ERROR: plasmashell failed to start; reverting binding to $STOCK_ID" >&2
    restore_stock
    exit 1
fi

sleep 2
if ! systemctl --user is-active --quiet "$SERVICE"; then
    echo "ERROR: plasmashell is not active; reverting binding to $STOCK_ID" >&2
    restore_stock
    exit 1
fi

echo
echo "Installed. Right-click the empty area of the panel to see the app shortcuts."
echo "Optional config: $HOME/.config/plasma-panel-menu-extender.json (see README.md)."
echo "Check logs with: journalctl --user -u $SERVICE -n 30 --no-pager"
echo "Uninstall with: $ROOT/uninstall.sh"
