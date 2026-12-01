#pragma once

#include <QString>
#include <QStringList>

#include "watchdogcfg.h"

namespace watchdog {

// Общие пути: правила, лог и сам демон.
QString configDir();
QString configPath();
QString logPath();
QString exePath();

Rules loadRules();
bool saveRules(const Rules& rules, QString* error = nullptr);

bool isRunning();
bool start(QString* error = nullptr);
void stop(int waitMs = 2500);

bool autostartEnabled();
bool setAutostart(bool on, QString* error = nullptr);

// Добавляет имена (в нижнем регистре) к списку целей и включает сторожа.
bool addTargets(const QStringList& names, QString* error = nullptr);
bool clearTargets();

} // namespace watchdog
