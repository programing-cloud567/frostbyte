#include "watchdog.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QThread>

namespace {

QString programDataDir()
{
    QString base = QString::fromLocal8Bit(qgetenv("ProgramData"));
    if (base.isEmpty())
        base = QStringLiteral("C:/ProgramData");
    return base;
}

DWORD findProcessId(const QString& exeName)
{
    const QString wanted = exeName.toLower();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return 0;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    DWORD result = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            const QString name = QString::fromWCharArray(pe.szExeFile).toLower();
            if (name == wanted) {
                result = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return result;
}

int runTask(const QStringList& args, QString* output)
{
    QProcess process;
    process.start(QStringLiteral("schtasks"), args);
    if (!process.waitForStarted(5000))
        return -1;
    process.waitForFinished(10000);
    if (output)
        *output = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
    return process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
}

} // namespace

QString watchdog::configDir()
{
    return programDataDir() + QStringLiteral("/Frostbyte");
}

QString watchdog::configPath()
{
    return configDir() + QStringLiteral("/watchdog.json");
}

QString watchdog::logPath()
{
    return configDir() + QStringLiteral("/watchdog.log");
}

QString watchdog::exePath()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QString::fromLatin1(kExeName));
}

watchdog::Rules watchdog::loadRules()
{
    Rules rules;

    QFile file(configPath());
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return rules;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    const QJsonObject obj = doc.object();

    rules.enabled = obj.value(QStringLiteral("enabled")).toBool(false);
    rules.intervalMs = obj.value(QStringLiteral("intervalMs")).toInt(kDefaultIntervalMs);

    const QJsonArray targets = obj.value(QStringLiteral("targets")).toArray();
    for (const QJsonValue& value : targets) {
        const QString name = value.toString().trimmed().toLower();
        if (!name.isEmpty() && !rules.targets.contains(name))
            rules.targets.push_back(name);
    }

    return rules;
}

bool watchdog::saveRules(const Rules& rules, QString* error)
{
    if (!QDir().mkpath(configDir())) {
        if (error) *error = QStringLiteral("не удалось создать %1").arg(configDir());
        return false;
    }

    QJsonArray targets;
    for (const QString& name : rules.targets)
        targets.push_back(name.toLower());

    QJsonObject obj;
    obj.insert(QStringLiteral("enabled"), rules.enabled);
    obj.insert(QStringLiteral("intervalMs"), rules.intervalMs);
    obj.insert(QStringLiteral("targets"), targets);

    QFile file(configPath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (error) *error = QStringLiteral("не удалось записать %1").arg(configPath());
        return false;
    }
    file.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    return true;
}

bool watchdog::isRunning()
{
    return findProcessId(QString::fromLatin1(kExeName)) != 0;
}

bool watchdog::start(QString* error)
{
    if (!QFile::exists(exePath())) {
        if (error) *error = QStringLiteral("не найден %1").arg(exePath());
        return false;
    }
    if (isRunning())
        return true;

    QProcess process;
    process.setProgram(exePath());
    process.setWorkingDirectory(QCoreApplication::applicationDirPath());
    if (!process.startDetached()) {
        if (error) *error = QStringLiteral("не удалось запустить сторожа");
        return false;
    }
    return true;
}

void watchdog::stop(int waitMs)
{
    Rules rules = loadRules();
    if (rules.enabled) {
        rules.enabled = false;
        saveRules(rules);
    }

    const int deadline = waitMs / 100;
    for (int i = 0; i < deadline; ++i) {
        if (!isRunning())
            return;
        QThread::msleep(100);
    }

    const DWORD pid = findProcessId(QString::fromLatin1(kExeName));
    if (pid != 0) {
        HANDLE handle = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
        if (handle) {
            TerminateProcess(handle, 0);
            CloseHandle(handle);
        }
    }
}

bool watchdog::autostartEnabled()
{
    return runTask({ QStringLiteral("/Query"), QStringLiteral("/TN"),
                     QString::fromLatin1(kTaskName) }, nullptr) == 0;
}

bool watchdog::setAutostart(bool on, QString* error)
{
    QString output;
    int code = 0;

    if (on) {
        const QString target = QStringLiteral("\"%1\"")
                                   .arg(QDir::toNativeSeparators(exePath()));
        code = runTask({ QStringLiteral("/Create"),
                         QStringLiteral("/TN"), QString::fromLatin1(kTaskName),
                         QStringLiteral("/TR"), target,
                         QStringLiteral("/SC"), QStringLiteral("ONLOGON"),
                         QStringLiteral("/RL"), QStringLiteral("HIGHEST"),
                         QStringLiteral("/F") }, &output);
    } else {
        code = runTask({ QStringLiteral("/Delete"),
                         QStringLiteral("/TN"), QString::fromLatin1(kTaskName),
                         QStringLiteral("/F") }, &output);
    }

    if (code != 0) {
        if (error) *error = output.isEmpty() ? QStringLiteral("schtasks вернул %1").arg(code) : output;
        return false;
    }
    return true;
}

bool watchdog::addTargets(const QStringList& names, QString* error)
{
    Rules rules = loadRules();

    for (const QString& raw : names) {
        const QString name = raw.trimmed().toLower();
        if (name.isEmpty() || isProtected(name))
            continue;
        if (!rules.targets.contains(name))
            rules.targets.push_back(name);
    }

    rules.enabled = true;
    return saveRules(rules, error);
}

bool watchdog::clearTargets()
{
    Rules rules = loadRules();
    rules.targets.clear();
    rules.enabled = false;
    return saveRules(rules);
}
