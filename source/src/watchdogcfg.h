#pragma once

#include <QString>
#include <QStringList>

// Общий контракт между приложением и сторожем watchdogfrostbyte.exe.
namespace watchdog {

inline constexpr const char* kExeName = "watchdogfrostbyte.exe";
inline constexpr const char* kTaskName = "FrostbyteWatchdog";
inline constexpr const char* kMutexName = "Global\\FrostbyteWatchdogInstance";
inline constexpr int kDefaultIntervalMs = 800;

struct Rules {
    bool enabled = false;
    int intervalMs = kDefaultIntervalMs;
    QStringList targets;   // имена процессов в нижнем регистре
};

// Процессы, которые сторож не трогает никогда: иначе можно уронить Windows.
inline QStringList protectedNames()
{
    return {
        QStringLiteral("system"),         QStringLiteral("registry"),
        QStringLiteral("smss.exe"),       QStringLiteral("csrss.exe"),
        QStringLiteral("wininit.exe"),    QStringLiteral("winlogon.exe"),
        QStringLiteral("services.exe"),   QStringLiteral("lsass.exe"),
        QStringLiteral("svchost.exe"),    QStringLiteral("dwm.exe"),
        QStringLiteral("fontdrvhost.exe"), QStringLiteral("frostbyte.exe"),
        QStringLiteral("watchdogfrostbyte.exe")
    };
}

inline bool isProtected(const QString& name)
{
    return protectedNames().contains(name.toLower());
}

} // namespace watchdog
