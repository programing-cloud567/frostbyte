#pragma once

#include "hardkill_api.h"

// Каталог движков. Каждая строка — отдельная копия DLL со своим именем,
// понятным описанием и своей стратегией завершения.
struct EngineSpec {
    const char* file;   // имя файла без .dll
    const char* title;  // короткое имя для интерфейса
    const char* role;   // что именно делает движок
    int flags;          // комбинация FB_F_*
};

inline constexpr EngineSpec kEngineCatalog[] = {
    { "engine_01_freeze",
      "Заморозка",
      "Замораживает все потоки процесса через NtSuspendProcess",
      FB_F_SUSPEND_FIRST },

    { "engine_02_terminate",
      "Штатный удар",
      "Чистый TerminateProcess, без подготовки",
      0 },

    { "engine_03_ntkill",
      "Нативный удар",
      "NtTerminateProcess в обход Win32-обёртки",
      FB_F_NT_TERMINATE },

    { "engine_04_jobkill",
      "Job-объект",
      "Задание с KILL_ON_JOB_CLOSE и закрытие дескриптора",
      FB_F_JOB_ONLY },

    { "engine_05_treepurge",
      "Вынос дерева",
      "Рекурсивно вычищает дочерние процессы, затем цель",
      FB_F_KILL_CHILDREN },

    { "engine_06_freeze_nt",
      "Заморозка + Nt",
      "Стоп потокам, затем нативное завершение",
      FB_F_SUSPEND_FIRST | FB_F_NT_TERMINATE },

    { "engine_07_nt_tree",
      "Nt по дереву",
      "Нативный удар по цели и всем потомкам",
      FB_F_NT_TERMINATE | FB_F_KILL_CHILDREN },

    { "engine_08_job_tree",
      "Job по дереву",
      "Job-объект на цель вместе с её потомками",
      FB_F_JOB_ONLY | FB_F_KILL_CHILDREN },

    { "engine_09_freeze_job",
      "Заморозка + Job",
      "Стоп потокам, затем вынос через job-объект",
      FB_F_SUSPEND_FIRST | FB_F_JOB_ONLY },

    { "engine_10_freeze_tree",
      "Заморозка + дерево",
      "Замораживает и вычищает всё дерево процессов",
      FB_F_SUSPEND_FIRST | FB_F_KILL_CHILDREN },

    { "engine_11_job_nt",
      "Job + Nt",
      "Сначала job-объект, при отказе — нативный вызов",
      FB_F_JOB_ONLY | FB_F_NT_TERMINATE },

    { "engine_12_sweep",
      "Полный обход",
      "Заморозка, нативный удар и вынос потомков разом",
      FB_F_SUSPEND_FIRST | FB_F_NT_TERMINATE | FB_F_KILL_CHILDREN },

    { "engine_13_retry",
      "Повторный удар",
      "Три попытки TerminateProcess с паузой 120 мс",
      FB_F_RETRY },

    { "engine_14_retry_freeze",
      "Повтор с заморозкой",
      "Замораживает и повторяет удар до трёх раз",
      FB_F_RETRY | FB_F_SUSPEND_FIRST },

    { "engine_15_retry_nt",
      "Повтор нативный",
      "Три попытки NtTerminateProcess",
      FB_F_RETRY | FB_F_NT_TERMINATE },

    { "engine_16_retry_job",
      "Повтор Job",
      "Три попытки через job-объект",
      FB_F_RETRY | FB_F_JOB_ONLY },

    { "engine_17_retry_tree",
      "Повтор по дереву",
      "Заморозка, потом тройной проход по дереву",
      FB_F_RETRY | FB_F_KILL_CHILDREN | FB_F_SUSPEND_FIRST },

    { "engine_18_privilege",
      "Привилегия отладчика",
      "Поднимает SeDebugPrivilege и бьёт штатно",
      FB_F_DEBUG_PRIV },

    { "engine_19_privilege_nt",
      "Привилегия + Nt",
      "SeDebugPrivilege, заморозка и нативный удар",
      FB_F_DEBUG_PRIV | FB_F_NT_TERMINATE | FB_F_SUSPEND_FIRST },

    { "engine_20_finalizer",
      "Финальный обход",
      "Всё сразу: привилегия, заморозка, Nt, job, дерево, повторы",
      FB_F_SUSPEND_FIRST | FB_F_NT_TERMINATE | FB_F_KILL_CHILDREN | FB_F_JOB_ONLY |
          FB_F_RETRY | FB_F_DEBUG_PRIV }
};

inline constexpr int kEngineCatalogSize =
    static_cast<int>(sizeof(kEngineCatalog) / sizeof(kEngineCatalog[0]));

inline constexpr int kEngineMin = 1;
inline constexpr int kEngineMax = kEngineCatalogSize;
