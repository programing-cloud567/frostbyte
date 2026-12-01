#pragma once

// Сколько копий DLL-движка поднимается при старте.
// Хочешь больше — просто увеличь число: приложение само нарежет столько копий
// engine_XX.dll и поднимет под каждую отдельный поток.
inline constexpr int kEngineCount = 10;

// Код выхода, с которым двигатели гасят процесс.
inline constexpr unsigned long kHardExitCode = 0xDEADF105u;

// Пауза между выстрелами движков по одной цели, мс (движки идут волной).
inline constexpr int kVolleyStaggerMs = 14;
