#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

struct ProcessInfo {
    quint32 pid = 0;
    quint32 parentPid = 0;
    quint32 threads = 0;
    quint64 memory = 0;
    QString name;
    QString path;
    bool accessible = false;
    bool critical = false;   // pid 0 / 4 — трогать нельзя
};

QVector<ProcessInfo> snapshotProcesses();
