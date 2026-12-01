#include "processes.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>

QVector<ProcessInfo> snapshotProcesses()
{
    QVector<ProcessInfo> list;
    list.reserve(320);

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return list;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);

    if (Process32FirstW(snap, &pe)) {
        do {
            ProcessInfo p;
            p.pid = pe.th32ProcessID;
            p.parentPid = pe.th32ParentProcessID;
            p.threads = pe.cntThreads;
            p.name = QString::fromWCharArray(pe.szExeFile);
            p.critical = (p.pid <= 4);

            HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, p.pid);
            if (!h)
                h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, p.pid);

            if (h) {
                wchar_t buf[1024];
                DWORD len = static_cast<DWORD>(std::size(buf));
                if (QueryFullProcessImageNameW(h, 0, buf, &len))
                    p.path = QString::fromWCharArray(buf, static_cast<int>(len));

                PROCESS_MEMORY_COUNTERS_EX pmc{};
                if (GetProcessMemoryInfo(h, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc)))
                    p.memory = static_cast<quint64>(pmc.WorkingSetSize);

                p.accessible = true;
                CloseHandle(h);
            }

            list.push_back(p);
        } while (Process32NextW(snap, &pe));
    }

    CloseHandle(snap);
    return list;
}
