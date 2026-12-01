#pragma once

#include <QString>
#include <QtGlobal>

struct SoftOutcome {
    bool ok = false;
    QString note;
};

// "Обычное" завершение: сначала вежливо (WM_CLOSE окнам процесса + выжидание),
// и только если процесс не отреагировал — один штатный TerminateProcess.
SoftOutcome softKill(quint32 pid, int graceMs = 1800);
