// Frostbyte Hard Kill Engine.
//
// Один экземпляр DLL = один именованный движок. Приложение копирует эту DLL под
// понятными именами (engine_01_freeze.dll, engine_03_ntkill.dll, ...) и грузит
// каждую копию в своём потоке — движки работают независимо и параллельно.
// Что именно делает конкретный движок, задаёт приложение через флаги kill.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <vector>
#include <cstring>

#include "hardkill_api.h"

namespace {

using NtTerminateProcessFn = LONG(NTAPI*)(HANDLE, LONG);
using NtSuspendProcessFn = LONG(NTAPI*)(HANDLE);

struct NtApi {
    NtTerminateProcessFn terminate = nullptr;
    NtSuspendProcessFn   suspend   = nullptr;

    NtApi() {
        HMODULE nt = GetModuleHandleW(L"ntdll.dll");
        if (!nt) nt = LoadLibraryW(L"ntdll.dll");
        if (!nt) return;
        terminate = reinterpret_cast<NtTerminateProcessFn>(GetProcAddress(nt, "NtTerminateProcess"));
        suspend   = reinterpret_cast<NtSuspendProcessFn>(GetProcAddress(nt, "NtSuspendProcess"));
    }
};

NtApi& nt() {
    static NtApi api;
    return api;
}

bool enableDebugPrivilege() {
    static bool done = false;
    static bool granted = false;
    if (done) return granted;
    done = true;

    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token))
        return false;

    LUID luid{};
    if (LookupPrivilegeValueW(nullptr, SE_DEBUG_NAME, &luid)) {
        TOKEN_PRIVILEGES tp{};
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        if (AdjustTokenPrivileges(token, FALSE, &tp, 0, nullptr, nullptr))
            granted = (GetLastError() == ERROR_SUCCESS);
    }
    CloseHandle(token);
    return granted;
}

bool suspendAllThreads(DWORD pid) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;

    THREADENTRY32 te{};
    te.dwSize = sizeof(te);
    bool any = false;
    if (Thread32First(snap, &te)) {
        do {
            if (te.th32OwnerProcessID != pid) continue;
            HANDLE th = OpenThread(THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
            if (th) {
                SuspendThread(th);
                CloseHandle(th);
                any = true;
            }
        } while (Thread32Next(snap, &te));
    }
    CloseHandle(snap);
    return any;
}

// Дочерние процессы, самые глубокие первыми: сначала гасим внуков.
void collectChildren(DWORD parent, std::vector<DWORD>& out, int depth) {
    if (depth > 8) return;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    std::vector<DWORD> direct;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (pe.th32ParentProcessID == parent && pe.th32ProcessID != parent)
                direct.push_back(pe.th32ProcessID);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);

    for (DWORD child : direct) {
        collectChildren(child, out, depth + 1);
        out.push_back(child);
    }
}

// Job-объект с KILL_ON_JOB_CLOSE: убивает всё задание, даже ветки, которые
// не отвечают на TerminateProcess по отдельным потокам.
bool jobKill(HANDLE process) {
    HANDLE job = CreateJobObjectW(nullptr, nullptr);
    if (!job) return false;

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));

    const bool assigned = AssignProcessToJobObject(job, process) != FALSE;
    CloseHandle(job); // закрытие job с флагом KILL_ON_JOB_CLOSE убивает всё внутри
    return assigned;
}

int killOnce(DWORD pid, DWORD exitCode, int flags) {
    if (pid == 0 || pid == 4) return FB_PROTECTED;

    if (flags & FB_F_DEBUG_PRIV)
        enableDebugPrivilege();

    const DWORD access = PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION |
                         PROCESS_SUSPEND_RESUME | SYNCHRONIZE;

    HANDLE h = OpenProcess(access, FALSE, pid);
    if (!h) {
        enableDebugPrivilege();
        h = OpenProcess(access, FALSE, pid);
    }
    if (!h) {
        const DWORD err = GetLastError();
        return (err == ERROR_INVALID_PARAMETER || err == ERROR_NOT_FOUND) ? FB_GONE : FB_DENIED;
    }

    if (flags & FB_F_SUSPEND_FIRST) {
        if (nt().suspend) nt().suspend(h);
        else suspendAllThreads(pid);
    }

    bool done = false;

    if (!(flags & FB_F_JOB_ONLY)) {
        done = TerminateProcess(h, exitCode) != FALSE;
        if (!done && (flags & FB_F_NT_TERMINATE) && nt().terminate)
            done = (nt().terminate(h, static_cast<LONG>(exitCode)) == 0);
    }

    if (!done) done = jobKill(h);

    WaitForSingleObject(h, 300);

    DWORD code = STILL_ACTIVE;
    if (GetExitCodeProcess(h, &code) && code != STILL_ACTIVE) done = true;

    CloseHandle(h);
    return done ? FB_OK : FB_FAILED;
}

int killTarget(DWORD pid, DWORD exitCode, int flags) {
    const int attempts = (flags & FB_F_RETRY) ? 3 : 1;
    int last = FB_FAILED;

    for (int i = 0; i < attempts; ++i) {
        last = killOnce(pid, exitCode, flags);
        if (last == FB_OK || last == FB_GONE || last == FB_PROTECTED)
            return last;
        if (i + 1 < attempts)
            Sleep(120);
    }
    return last;
}

} // namespace

FB_EXPORT int __cdecl frostbyte_abi() {
    return FROSTBYTE_ENGINE_ABI;
}

FB_EXPORT const wchar_t* __cdecl frostbyte_engine_name() {
    return L"Frostbyte Hard Kill Engine";
}

FB_EXPORT const wchar_t* __cdecl frostbyte_engine_capabilities() {
    return L"suspend;nt;children;job;retry;debug-privilege";
}

FB_EXPORT int __cdecl frostbyte_engine_kill(unsigned long pid, unsigned long exitCode, int flags) {
    if (pid == 0) return FB_BADARG;

    if (flags & FB_F_KILL_CHILDREN) {
        std::vector<DWORD> children;
        collectChildren(pid, children, 0);
        for (DWORD child : children)
            killTarget(child, exitCode, flags & ~FB_F_KILL_CHILDREN);
    }

    return killTarget(pid, exitCode, flags);
}

BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID) {
    return TRUE;
}
