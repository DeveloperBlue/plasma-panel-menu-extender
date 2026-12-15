#pragma once

#include "menuconfig.h"

#include <QIcon>
#include <QList>
#include <QString>
#include <QStringList>

#include <KService>

/**
 * A MenuActionEntry resolved against the local desktop database/icon theme.
 */
struct ResolvedMenuAction
{
    enum class LaunchMode {
        Desktop, // launch via KService/ApplicationLauncherJob
        Command, // launch executable + args via CommandLauncherJob
    };

    QIcon icon;
    QString label;
    LaunchMode launchMode = LaunchMode::Command;
    KService::Ptr service; // used when launchMode == Desktop
    QString program;       // used when launchMode == Command
    QStringList args;      // used when launchMode == Command
};

namespace ActionResolver
{
/// Resolve labels/icons and launch targets for all entries in config.
/// Invalid entries are skipped and described in warnings (if provided).
QList<ResolvedMenuAction> resolve(const MenuConfig &config, QStringList *warnings = nullptr);
}
