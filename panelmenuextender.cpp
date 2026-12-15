#include "panelmenuextender.h"

#include <QAction>
#include <QDebug>
#include <QFileInfo>
#include <QIcon>

#include <KConfigGroup>
#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KJob>
#include <KPluginFactory>
#include <Plasma/Containment>
#include <Plasma/PluginLoader>

#include <utility>

PanelMenuExtender::PanelMenuExtender(QObject *parent, const KPluginMetaData &metaData, const QVariantList &args)
    : Plasma::ContainmentActions(parent, args)
{
    Q_UNUSED(metaData);

    m_separator = new QAction(this);
    m_separator->setSeparator(true);
}

PanelMenuExtender::~PanelMenuExtender() = default;

void PanelMenuExtender::ensureInner()
{
    if (m_inner) {
        return;
    }

    Plasma::Containment *c = containment();
    if (!c) {
        qWarning() << "com.michaelrooplall.plasma-panel-menu-extender: no containment; cannot load stock context menu";
        return;
    }

    m_inner = Plasma::PluginLoader::self()->loadContainmentActions(c, QStringLiteral("org.kde.contextmenu"));
    if (!m_inner) {
        qWarning() << "com.michaelrooplall.plasma-panel-menu-extender: failed to load org.kde.contextmenu";
        return;
    }

    // The loader creates the plugin with no parent/containment. Make the
    // wrapper own it and point it at our containment before use.
    m_inner->setParent(this);
    m_inner->setContainment(c);
}

void PanelMenuExtender::restore(const KConfigGroup &config)
{
    ensureInner();
    reloadConfig(true);

    if (m_inner) {
        // The wrapper has no settings of its own, so forwarding the trigger's
        // config group lets the stock menu keep its standard defaults/choices.
        m_inner->restore(config);
        m_innerRestored = true;
    }
}

void PanelMenuExtender::reloadConfig(bool force)
{
    const QString path = MenuConfigLoader::defaultConfigPath();
    const QFileInfo info(path);
    const bool exists = info.exists();
    const qint64 mtime = exists ? info.lastModified().toMSecsSinceEpoch() : -1;
    const qint64 size = exists ? info.size() : -1;

    if (!force) {
        if (m_configLoaded && !m_reloadOnOpen) {
            return;
        }
        if (m_configLoaded && exists == m_configExists && mtime == m_configMtime && size == m_configSize) {
            return;
        }
    }

    m_configLoaded = true;
    m_configExists = exists;
    m_configMtime = mtime;
    m_configSize = size;

    QStringList errors;
    const MenuConfig config = MenuConfigLoader::load(path, &errors);
    for (const QString &error : errors) {
        qWarning().noquote() << "com.michaelrooplall.plasma-panel-menu-extender:" << error;
    }
    m_reloadOnOpen = config.reloadOnOpen;
    rebuildActions(config);
}

void PanelMenuExtender::rebuildActions(const MenuConfig &config)
{
    for (QAction *action : std::as_const(m_customActions)) {
        action->deleteLater();
    }
    m_customActions.clear();

    QStringList warnings;
    const QList<ResolvedMenuAction> resolved = ActionResolver::resolve(config, &warnings);
    for (const QString &warning : warnings) {
        qWarning().noquote() << "com.michaelrooplall.plasma-panel-menu-extender:" << warning;
    }

    for (const ResolvedMenuAction &entry : resolved) {
        auto *action = new QAction(entry.icon, entry.label, this);
        connect(action, &QAction::triggered, this, [this, entry]() {
            launchAction(entry);
        });
        m_customActions.append(action);
    }
}

QList<QAction *> PanelMenuExtender::contextualActions()
{
    reloadConfig(false);
    ensureInner();

    QList<QAction *> actions = m_customActions;

    QList<QAction *> stockActions;
    if (m_inner && m_innerRestored) {
        stockActions = m_inner->contextualActions();
    } else if (containment()) {
        // Stock menu did not load (or restore was never called): keep the
        // panel useful by adding the containment's own actions.
        stockActions = containment()->contextualActions();
    }

    if (!actions.isEmpty() && !stockActions.isEmpty()) {
        actions << m_separator;
        actions << stockActions;
    } else if (actions.isEmpty()) {
        actions = stockActions;
    }

    return actions;
}

void PanelMenuExtender::launchAction(const ResolvedMenuAction &action)
{
    if (action.launchMode == ResolvedMenuAction::LaunchMode::Desktop && action.service) {
        auto *job = new KIO::ApplicationLauncherJob(action.service, this);
        connect(job, &KJob::finished, job, [](KJob *finishedJob) {
            if (finishedJob->error()) {
                qWarning().noquote() << "com.michaelrooplall.plasma-panel-menu-extender: failed to launch" << finishedJob->errorString();
            }
            finishedJob->deleteLater();
        });
        job->start();
        return;
    }

    if (!action.program.isEmpty()) {
        auto *job = new KIO::CommandLauncherJob(action.program, action.args, this);
        connect(job, &KJob::finished, job, [](KJob *finishedJob) {
            if (finishedJob->error()) {
                qWarning().noquote() << "com.michaelrooplall.plasma-panel-menu-extender: failed to launch" << finishedJob->errorString();
            }
            finishedJob->deleteLater();
        });
        job->start();
        return;
    }

    qWarning() << "com.michaelrooplall.plasma-panel-menu-extender: action has no valid launch target";
}

K_PLUGIN_CLASS_WITH_JSON(PanelMenuExtender, "plasma-containmentactions-panelmenuextender.json")

#include "panelmenuextender.moc"
