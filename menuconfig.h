#pragma once

#include <QList>
#include <QString>
#include <QStringList>

/**
 * One entry from the standalone JSON action config.
 */
struct MenuActionEntry
{
    QString label;   // optional; empty means derive from desktop/app
    QString icon;    // optional; theme icon name or absolute file path
    QString desktop; // optional; desktop file ID without ".desktop"
    QString exec;    // optional; executable to run (not a shell command)
    QStringList args; // optional; arguments for exec
    QString fallbackExec; // internal: only used by the built-in default entry
};

struct MenuConfig
{
    bool reloadOnOpen = true;
    QList<MenuActionEntry> actions;
};

namespace MenuConfigLoader
{
/// Path to the user's config ($XDG_CONFIG_HOME/plasma-panel-menu-extender.json),
/// or PLASMA_PANEL_MENU_EXTENDER_CONFIG when set.
QString defaultConfigPath();

/// The action used when no config file exists (or the config cannot be parsed).
MenuActionEntry builtInAction();

/// Load and validate the config. Missing file => built-in default, no errors.
/// Parse/validation issues are appended to errors; when the document itself is
/// unusable, the built-in default is returned with reloadOnOpen = true.
MenuConfig load(const QString &path, QStringList *errors = nullptr);
}
