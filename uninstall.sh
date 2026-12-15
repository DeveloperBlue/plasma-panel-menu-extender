#!/usr/bin/env bash
# Revert the panel right-click binding to the stock menu, remove the plugin
# and the user environment drop-in, then restart plasmashell.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PLUGIN_ID="com.michaelrooplall.plasma-panel-menu-extender"
STOCK_ID="org.kde.contextmenu"

QT_PLUGIN_ROOT="$HOME/.local/lib/x86_64-linux-gnu/qt6/plugins"
PLUGIN="$QT_PLUGIN_ROOT/plasma/containmentactions/$PLUGIN_ID.so"
ENV_FILE="$HOME/.config/environment.d/90-plasma-local-plugins.conf"
APPLETSRC="$HOME/.config/plasma-org.kde.plasma.desktop-appletsrc"
SERVICE="plasma-plasmashell.service"

was_active=0
if systemctl --user is-active --quiet "$SERVICE"; then
    was_active=1
    echo "==> Stopping $SERVICE"
    systemctl --user stop "$SERVICE"
fi

echo "==> Restoring stock panel binding"
if [ -f "$APPLETSRC" ]; then
    python3 "$ROOT/panel-binding.py" "$APPLETSRC" "$STOCK_ID"
fi

echo "==> Removing plugin"
rm -f "$PLUGIN"

echo "==> Removing $ENV_FILE"
rm -f "$ENV_FILE"

systemctl --user daemon-reload || true
if systemctl --user show-environment | grep -qx "QT_PLUGIN_PATH=$QT_PLUGIN_ROOT"; then
    systemctl --user unset-environment QT_PLUGIN_PATH || true
fi

if [ "$was_active" = 1 ]; then
    echo "==> Starting $SERVICE"
    systemctl --user reset-failed "$SERVICE" >/dev/null 2>&1 || true
    systemctl --user start "$SERVICE"
fi

echo "Uninstalled. Panel right-click is back on stock org.kde.contextmenu."
