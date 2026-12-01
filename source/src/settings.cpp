#include "settings.h"

#include <QSettings>

#include "engine_catalog.h"

namespace {

QSettings store()
{
    return QSettings(QStringLiteral("Frostbyte"), QStringLiteral("Frostbyte"));
}

} // namespace

void AppSettings::load()
{
    QSettings s = store();
    theme = s.value(QStringLiteral("theme"), theme).toString();
    engineCount = qBound(kEngineMin, s.value(QStringLiteral("engineCount"), engineCount).toInt(), kEngineMax);
    snowEnabled = s.value(QStringLiteral("snowEnabled"), snowEnabled).toBool();
    snowDensity = qBound(0, s.value(QStringLiteral("snowDensity"), snowDensity).toInt(), 2);
    animateBackground = s.value(QStringLiteral("animateBackground"), animateBackground).toBool();
    useD3D11 = s.value(QStringLiteral("useD3D11"), useD3D11).toBool();
    refreshSec = qBound(1, s.value(QStringLiteral("refreshSec"), refreshSec).toInt(), 30);
    showSystemProcesses = s.value(QStringLiteral("showSystemProcesses"), showSystemProcesses).toBool();
    confirmHardKill = s.value(QStringLiteral("confirmHardKill"), confirmHardKill).toBool();
    watchdogEnabled = s.value(QStringLiteral("watchdogEnabled"), watchdogEnabled).toBool();
    watchdogAutostart = s.value(QStringLiteral("watchdogAutostart"), watchdogAutostart).toBool();
}

void AppSettings::save() const
{
    QSettings s = store();
    s.setValue(QStringLiteral("theme"), theme);
    s.setValue(QStringLiteral("engineCount"), engineCount);
    s.setValue(QStringLiteral("snowEnabled"), snowEnabled);
    s.setValue(QStringLiteral("snowDensity"), snowDensity);
    s.setValue(QStringLiteral("animateBackground"), animateBackground);
    s.setValue(QStringLiteral("useD3D11"), useD3D11);
    s.setValue(QStringLiteral("refreshSec"), refreshSec);
    s.setValue(QStringLiteral("showSystemProcesses"), showSystemProcesses);
    s.setValue(QStringLiteral("confirmHardKill"), confirmHardKill);
    s.setValue(QStringLiteral("watchdogEnabled"), watchdogEnabled);
    s.setValue(QStringLiteral("watchdogAutostart"), watchdogAutostart);
}
