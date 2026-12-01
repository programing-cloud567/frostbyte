#pragma once

#include <QString>

// Настройки приложения. Живут в реестре пользователя (QSettings).
struct AppSettings {
    QString theme = QStringLiteral("newyear");
    int engineCount = 20;

    bool snowEnabled = true;
    int snowDensity = 1;        // 0 — редко, 1 — обычно, 2 — густо
    bool animateBackground = true;
    bool useD3D11 = true;

    int refreshSec = 3;
    bool showSystemProcesses = true;
    bool confirmHardKill = false;

    // Сторож watchdogfrostbyte: гасит процессы из своего списка.
    bool watchdogEnabled = false;
    bool watchdogAutostart = true;

    void load();
    void save() const;
};
