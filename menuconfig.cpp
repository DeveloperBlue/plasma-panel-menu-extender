#include "menuconfig.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QStandardPaths>

#include <KLocalizedString>

namespace
{
MenuConfig fallbackConfig()
{
    MenuConfig config;
    config.reloadOnOpen = true;
    config.actions.append(MenuConfigLoader::builtInAction());
    return config;
}

bool readString(const QJsonObject &object, const QString &key, QString *out, const QString &context, QStringList *errors)
{
    out->clear();
    if (!object.contains(key) || object.value(key).isNull()) {
        return true;
    }
    if (!object.value(key).isString()) {
        errors->append(QStringLiteral("%1.%2 must be a string; skipping entry").arg(context, key));
        return false;
    }
    *out = object.value(key).toString().trimmed();
    return true;
}
}

namespace MenuConfigLoader
{
MenuActionEntry builtInAction()
{
    MenuActionEntry entry;
    entry.label = i18nc("@action", "Open System Monitor");
    entry.desktop = QStringLiteral("org.kde.plasma-systemmonitor");
    entry.fallbackExec = QStringLiteral("plasma-systemmonitor");
    return entry;
}

QString defaultConfigPath()
{
    const QString overridePath = qEnvironmentVariable("PLASMA_PANEL_MENU_EXTENDER_CONFIG");
    if (!overridePath.isEmpty()) {
        return overridePath;
    }
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/plasma-panel-menu-extender.json");
}

MenuConfig load(const QString &path, QStringList *errors)
{
    QStringList localErrors;
    if (!errors) {
        errors = &localErrors;
    }
    errors->clear();

    const QFileInfo info(path);
    if (!info.exists()) {
        return fallbackConfig();
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        errors->append(QStringLiteral("cannot read %1: %2; using built-in default").arg(path, file.errorString()));
        return fallbackConfig();
    }
    const QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        errors->append(QStringLiteral("invalid JSON in %1 at offset %2: %3; using built-in default")
                           .arg(path)
                           .arg(parseError.offset)
                           .arg(parseError.errorString()));
        return fallbackConfig();
    }
    if (!document.isObject()) {
        errors->append(QStringLiteral("top-level JSON value in %1 must be an object; using built-in default").arg(path));
        return fallbackConfig();
    }

    const QJsonObject root = document.object();
    MenuConfig config;
    config.reloadOnOpen = true;

    if (root.contains(QStringLiteral("reloadOnOpen")) && !root.value(QStringLiteral("reloadOnOpen")).isNull()) {
        if (root.value(QStringLiteral("reloadOnOpen")).isBool()) {
            config.reloadOnOpen = root.value(QStringLiteral("reloadOnOpen")).toBool();
        } else {
            errors->append(QStringLiteral("\"reloadOnOpen\" must be a boolean; using true"));
        }
    }

    const QJsonValue actionsValue = root.value(QStringLiteral("actions"));
    if (!actionsValue.isArray()) {
        errors->append(QStringLiteral("\"actions\" must be an array in %1; using built-in default").arg(path));
        MenuConfig fallback = fallbackConfig();
        fallback.reloadOnOpen = config.reloadOnOpen;
        return fallback;
    }

    const QJsonArray actions = actionsValue.toArray();
    for (int i = 0; i < actions.size(); ++i) {
        const QString context = QStringLiteral("actions[%1]").arg(i);
        if (!actions.at(i).isObject()) {
            errors->append(QStringLiteral("%1 must be an object; skipping entry").arg(context));
            continue;
        }

        const QJsonObject object = actions.at(i).toObject();
        MenuActionEntry entry;
        bool ok = true;

        const bool labelOk = readString(object, QStringLiteral("label"), &entry.label, context, errors);
        const bool iconOk = readString(object, QStringLiteral("icon"), &entry.icon, context, errors);
        const bool desktopOk = readString(object, QStringLiteral("desktop"), &entry.desktop, context, errors);
        const bool execOk = readString(object, QStringLiteral("exec"), &entry.exec, context, errors);
        ok = labelOk && iconOk && desktopOk && execOk;

        if (object.contains(QStringLiteral("args")) && !object.value(QStringLiteral("args")).isNull()) {
            const QJsonValue argsValue = object.value(QStringLiteral("args"));
            if (!argsValue.isArray()) {
                errors->append(QStringLiteral("%1.args must be an array of strings; skipping entry").arg(context));
                ok = false;
            } else {
                const QJsonArray args = argsValue.toArray();
                for (int j = 0; j < args.size(); ++j) {
                    if (!args.at(j).isString()) {
                        errors->append(QStringLiteral("%1.args[%2] must be a string; skipping entry").arg(context).arg(j));
                        ok = false;
                        break;
                    }
                    entry.args.append(args.at(j).toString());
                }
            }
        }

        if (!ok) {
            continue;
        }
        if (entry.desktop.isEmpty() && entry.exec.isEmpty()) {
            errors->append(QStringLiteral("%1 defines neither \"desktop\" nor \"exec\"; skipping entry").arg(context));
            continue;
        }

        config.actions.append(entry);
    }

    return config;
}
}
