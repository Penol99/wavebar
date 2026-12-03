// SPDX-License-Identifier: MIT
#include <QQmlEngine>
#include <QQmlExtensionPlugin>

#include "cavasource.h"
#include "spectrumitem.h"

class WavebarPlugin : public QQmlExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)

public:
    void registerTypes(const char *uri) override
    {
        qmlRegisterType<CavaSource>(uri, 1, 0, "CavaSource");
        qmlRegisterType<SpectrumItem>(uri, 1, 0, "SpectrumItem");
    }
};

#include "plugin.moc"
