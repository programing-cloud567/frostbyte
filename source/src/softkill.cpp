#include "softkill.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace {

struct WindowSearch {
    DWORD pid;
    int found;
};

BOOL CALLBACK closeWindow(HWND hwnd, LPARAM param)
{
    auto* search = reinterpret_cast<WindowSearch*>(param);
    DWORD owner = 0;
    GetWindowThreadProcessId(hwnd, &owner);
    if (owner != search->pid)
        return TRUE;
    if (GetWindow(hwnd, GW_OWNER) != nullptr)
        return TRUE;
    if (!IsWindowVisible(hwnd))
        return TRUE;

    PostMessageW(hwnd, WM_CLOSE, 0, 0);
    ++search->found;
    return TRUE;
}

} // namespace

SoftOutcome softKill(quint32 pid, int graceMs)
{
    SoftOutcome out;

    if (pid == 0 || pid == 4) {
        out.note = QStringLiteral("системный процесс");
        return out;
    }

    HANDLE h = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION,
                           FALSE, static_cast<DWORD>(pid));
    if (!h) {
        out.note = QStringLiteral("нет доступа");
        return out;
    }

    WindowSearch search{static_cast<DWORD>(pid), 0};
    EnumWindows(&closeWindow, reinterpret_cast<LPARAM>(&search));

    if (search.found > 0) {
        if (WaitForSingleObject(h, static_cast<DWORD>(graceMs)) == WAIT_OBJECT_0) {
            CloseHandle(h);
            out.ok = true;
            out.note = QStringLiteral("закрылся штатно");
            return out;
        }
    } else {
        WaitForSingleObject(h, 120);
    }

    const BOOL killed = TerminateProcess(h, 0);
    WaitForSingleObject(h, 500);

    DWORD code = STILL_ACTIVE;
    const bool dead = GetExitCodeProcess(h, &code) && code != STILL_ACTIVE;
    CloseHandle(h);

    out.ok = dead;
    if (dead)
        out.note = QStringLiteral("завершён");
    else
        out.note = killed ? QStringLiteral("не подтвердил завершение")
                          : QStringLiteral("нет прав на завершение");
    return out;
}
