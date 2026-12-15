#pragma once

#include "actionresolver.h"
#include "menuconfig.h"

#include <QList>
#include <QPointer>

#include <Plasma/ContainmentActions>

class QAction;

/**
 * Panel context menu wrapper.
 *
 * Delegates to Plasma's stock org.kde.contextmenu plugin and prepends
 * configurable app shortcuts from a standalone JSON config file. The stock
 * plugin stays untouched on disk and continues to own all of its standard
 * menu entries.
 */
class PanelMenuExtender : public Plasma::ContainmentActions
{
    Q_OBJECT

public:
    explicit PanelMenuExtender(QObject *parent, const KPluginMetaData &metaData, const QVariantList &args);
    ~PanelMenuExtender() override;

    void restore(const KConfigGroup &config) override;
    QList<QAction *> contextualActions() override;

private:
    void ensureInner();
    void reloadConfig(bool force);
    void rebuildActions(const MenuConfig &config);
    void launchAction(const ResolvedMenuAction &action);

    QPointer<Plasma::ContainmentActions> m_inner;
    bool m_innerRestored = false;

    QList<QAction *> m_customActions;
    QAction *m_separator = nullptr;

    bool m_configLoaded = false;
    bool m_reloadOnOpen = true;
    bool m_configExists = false;
    qint64 m_configMtime = -1;
    qint64 m_configSize = -1;
};
