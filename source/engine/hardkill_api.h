// Frostbyte Hard Kill Engine — контракт C-ABI между приложением и DLL-движками.
// Движок ничего не знает про Qt, его можно грузить из любого процесса.
#pragma once

#define FROSTBYTE_ENGINE_ABI 2

#ifdef HARDKILL_ENGINE_EXPORTS
#define FB_EXPORT extern "C" __declspec(dllexport)
#else
#define FB_EXPORT extern "C"
#endif

// Коды ответа движка.
enum FbResult {
    FB_OK        = 0,   // процесс мёртв
    FB_DENIED    = 1,   // нет прав (нужен админ / SeDebugPrivilege)
    FB_GONE      = 2,   // процесса уже нет
    FB_FAILED    = 3,   // попытка не удалась
    FB_PROTECTED = 4,   // системный процесс, не трогаем
    FB_BADARG    = 5
};

// Стратегии жёсткого завершения. Каждый движок получает свою комбинацию,
// чтобы удар шёл сразу по нескольким путям ядра.
enum FbFlags {
    FB_F_SUSPEND_FIRST = 0x0001,  // сначала заморозить все потоки
    FB_F_NT_TERMINATE  = 0x0002,  // добить через NtTerminateProcess
    FB_F_KILL_CHILDREN = 0x0004,  // рекурсивно вынести дочерние процессы
    FB_F_JOB_ONLY      = 0x0008,  // только job-объект с KILL_ON_JOB_CLOSE
    FB_F_RETRY         = 0x0010,  // несколько попыток с паузой
    FB_F_DEBUG_PRIV    = 0x0020   // заранее поднять SeDebugPrivilege
};

typedef int            (__cdecl *FbAbiFn)();
typedef const wchar_t* (__cdecl *FbNameFn)();
typedef int            (__cdecl *FbKillFn)(unsigned long pid, unsigned long exitCode, int flags);
typedef const wchar_t* (__cdecl *FbFlagsFn)();
