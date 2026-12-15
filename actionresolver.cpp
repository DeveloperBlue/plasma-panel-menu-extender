#include "actionresolver.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>

#include <optional>

namespace
{
QString expandTilde(QString value)
{
    if (value == QLatin1String("~")) {
        return QDir::homePath();
    }
    if (value.startsWith(QLatin1String("~/"))) {
        return QDir::homePath() + value.mid(1);
    }
    return value;
}

/// First token of a desktop entry Exec line (handles simple double quoting).
QString firstToken(const QString &commandLine)
{
    const QString trimmed = commandLine.trimmed();
    if (trimmed.isEmpty()) {
        return {};
    }
    if (trimmed.startsWith(QLatin1Char('"'))) {
        const int end = trimmed.indexOf(QLatin1Char('"'), 1);
        return end > 1 ? trimmed.mid(1, end - 1) : trimmed.mid(1);
    }
    int i = 0;
    while (i < trimmed.size() && !trimmed.at(i).isSpace()) {
        ++i;
    }
    return trimmed.left(i);
}

QIcon loadIcon(const QString &name)
{
    if (name.isEmpty()) {
        return {};
    }
    QIcon icon = QIcon::fromTheme(name);
    if (!icon.isNull()) {
        return icon;
    }
    const QFileInfo fileInfo(name);
    if (fileInfo.isAbsolute() && fileInfo.isFile()) {
        return QIcon(name);
    }
    return {};
}

QIcon fallbackIcon()
{
    QIcon icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    if (icon.isNull()) {
        icon = QIcon::fromTheme(QStringLiteral("application-x-executable-symbolic"));
    }
    return icon;
}

/// Map executable basename -> desktop service, so exec-only entries can borrow
/// the installed app's name and icon.
QHash<QString, KService::Ptr> buildExecIndex()
{
    QHash<QString, KService::Ptr> index;
    const KService::List services = KService::allServices();
    for (const KService::Ptr &service : services) {
        const QString executable = firstToken(service->exec());
        if (executable.isEmpty()) {
            continue;
        }
        const QString base = QFileInfo(executable).fileName();
        if (base.isEmpty()) {
            continue;
        }
        const auto it = index.constFind(base);
        if (it == index.constEnd() || (it.value()->icon().isEmpty() && !service->icon().isEmpty())) {
            index.insert(base, service);
        }
    }
    return index;
}

std::optional<ResolvedMenuAction> resolveEntry(const MenuActionEntry &entry,
                                               QHash<QString, KService::Ptr> &execIndex,
                                               bool &execIndexBuilt,
                                               QStringList *warnings)
{
    const QString displayName = !entry.label.isEmpty() ? entry.label
        : (!entry.desktop.isEmpty() ? entry.desktop : entry.exec);

    KService::Ptr desktopService;
    if (!entry.desktop.isEmpty()) {
        QString desktopId = entry.desktop;
        if (desktopId.endsWith(QLatin1String(".desktop"))) {
            desktopId.chop(8);
        }
        desktopService = KService::serviceByDesktopName(desktopId);
    }

    const bool hasExec = !entry.exec.isEmpty();
    if (!desktopService.data() && !hasExec && entry.fallbackExec.isEmpty()) {
        warnings->append(QStringLiteral("skipping action \"%1\": desktop entry \"%2\" was not found").arg(displayName, entry.desktop));
        return std::nullopt;
    }

    ResolvedMenuAction resolved;
    QString program;

    if (hasExec) {
        resolved.launchMode = ResolvedMenuAction::LaunchMode::Command;
        program = expandTilde(entry.exec);
        for (const QString &arg : entry.args) {
            resolved.args.append(expandTilde(arg));
        }
    } else if (desktopService.data()) {
        resolved.launchMode = ResolvedMenuAction::LaunchMode::Desktop;
        resolved.service = desktopService;
    } else {
        // Built-in default whose desktop file is unavailable: run the binary.
        resolved.launchMode = ResolvedMenuAction::LaunchMode::Command;
        program = entry.fallbackExec;
    }
    resolved.program = program;

    // Find metadata for label/icon defaults. For desktop entries use KService;
    // for exec-only entries look for an installed desktop entry with the same
    // executable basename.
    KService::Ptr metadataService = desktopService;
    if (!metadataService.data() && resolved.launchMode == ResolvedMenuAction::LaunchMode::Command && !program.isEmpty()) {
        if (!execIndexBuilt) {
            execIndex = buildExecIndex();
            execIndexBuilt = true;
        }
        metadataService = execIndex.value(QFileInfo(program).fileName());
    }

    if (!entry.label.isEmpty()) {
        resolved.label = entry.label;
    } else if (metadataService.data() && !metadataService->name().trimmed().isEmpty()) {
        resolved.label = metadataService->name().trimmed();
    } else if (!entry.desktop.isEmpty()) {
        resolved.label = entry.desktop;
    } else {
        const QString base = QFileInfo(program).fileName();
        resolved.label = base.isEmpty() ? program : base;
    }

    QIcon icon;
    if (!entry.icon.isEmpty()) {
        icon = loadIcon(entry.icon);
    }
    if (icon.isNull() && metadataService.data() && !metadataService->icon().isEmpty()) {
        icon = loadIcon(metadataService->icon());
    }
    if (icon.isNull()) {
        QString base;
        if (resolved.launchMode == ResolvedMenuAction::LaunchMode::Command) {
            base = QFileInfo(program).fileName();
        } else if (metadataService.data()) {
            base = QFileInfo(firstToken(metadataService->exec())).fileName();
        }
        if (!base.isEmpty()) {
            icon = loadIcon(base);
        }
    }
    if (icon.isNull()) {
        icon = fallbackIcon();
    }
    resolved.icon = icon;

    return resolved;
}
}

namespace ActionResolver
{
QList<ResolvedMenuAction> resolve(const MenuConfig &config, QStringList *warnings)
{
    QStringList localWarnings;
    if (!warnings) {
        warnings = &localWarnings;
    }
    warnings->clear();

    QHash<QString, KService::Ptr> execIndex;
    bool execIndexBuilt = false;

    QList<ResolvedMenuAction> resolved;
    for (const MenuActionEntry &entry : config.actions) {
        if (const auto action = resolveEntry(entry, execIndex, execIndexBuilt, warnings)) {
            resolved.append(*action);
        }
    }
    return resolved;
}
}
