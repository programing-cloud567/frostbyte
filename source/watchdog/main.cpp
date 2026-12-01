// watchdogfrostbyte — постоянный сторож Frostbyte.
//
// Живёт в фоне, раз в intervalMs перечитывает правила из
// %ProgramData%\Frostbyte\watchdog.json и гасит движком любой процесс,
// чьё имя попало в список целей. Правила правятся приложением на лету:
// файл читается каждый проход, перезапуск сторожа не нужен.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSet>
#include <QThread>
#include <QVector>

#include "hardkill_api.h"
#include "watchdog.h"
#include "watchdogcfg.h"

namespace {

HMODULE g_engine = nullptr;
FbKillFn g_kill = nullptr;

void logLine(const QString& text)
{
    const QString path = watchdog::logPath();
    QDir().mkpath(watchdog::configDir());

    QFile file(path);
    if (file.exists() && file.size() > 1024 * 1024) {
        file.remove();
    }

    const bool fresh = !file.exists() || file.size() == 0;

    if (!file.open(QIODevice::Append | QIODevice::Text))
        return;

    // BOM, чтобы лог одинаково читали и Блокнот, и PowerShell.
    if (fresh)
        file.write("\xEF\xBB\xBF");

    const QString line = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                         + QStringLiteral("  ") + text + QLatin1Char('\n');
    file.write(line.toUtf8());
}

bool loadEngine()
{
    const QString path = QDir(QCoreApplication::applicationDirPath())
                             .filePath(QStringLiteral("frostbyte_engine.dll"));

    g_engine = LoadLibraryExW(reinterpret_cast<LPCWSTR>(path.utf16()), nullptr,
                              LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!g_engine)
        return false;

    auto abi = reinterpret_cast<FbAbiFn>(GetProcAddress(g_engine, "frostbyte_abi"));
    g_kill = reinterpret_cast<FbKillFn>(GetProcAddress(g_engine, "frostbyte_engine_kill"));

    return abi && g_kill && abi() == FROSTBYTE_ENGINE_ABI;
}

int sweep(const QSet<QString>& targets)
{
    if (targets.isEmpty())
        return 0;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return 0;

    const DWORD selfPid = GetCurrentProcessId();
    int killed = 0;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            const QString name = QString::fromWCharArray(pe.szExeFile).toLower();
            if (!targets.contains(name))
                continue;

            const DWORD pid = pe.th32ProcessID;
            if (pid == selfPid || pid == 0 || pid == 4)
                continue;

            const int result = g_kill(pid, 0xDEADF105u, FB_F_SUSPEND_FIRST | FB_F_NT_TERMINATE);
            if (result == FB_OK || result == FB_GONE) {
                ++killed;
                logLine(QStringLiteral("гашу %1 (pid %2) — код %3").arg(name).arg(pid).arg(result));
            } else if (result == FB_DENIED) {
                logLine(QStringLiteral("отказ доступа к %1 (pid %2)").arg(name).arg(pid));
            }
        } while (Process32NextW(snap, &pe));
    }

    CloseHandle(snap);
    return killed;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("FrostbyteWatchdog"));

    HANDLE mutex = CreateMutexW(nullptr, TRUE,
                                reinterpret_cast<LPCWSTR>(QString::fromLatin1(watchdog::kMutexName).utf16()));
    if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS)
        return 0;

    if (!loadEngine()) {
        logLine(QStringLiteral("не загрузился frostbyte_engine.dll — сторож остановлен"));
        return 2;
    }

    logLine(QStringLiteral("сторож запущен"));

    for (;;) {
        const watchdog::Rules rules = watchdog::loadRules();
        if (!rules.enabled) {
            logLine(QStringLiteral("правила выключены — сторож выходит"));
            break;
        }

        QSet<QString> targets;
        for (const QString& name : rules.targets) {
            if (!watchdog::isProtected(name))
                targets.insert(name.toLower());
        }

        sweep(targets);
        QThread::msleep(static_cast<unsigned long>(qBound(200, rules.intervalMs, 5000)));
    }

    if (g_engine)
        FreeLibrary(g_engine);

    return 0;
}
