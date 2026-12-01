cmake_minimum_required(VERSION 3.21)

project(Frostbyte VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Core)
qt_standard_project_setup()

# Фон через DirectX 11. Выключить: -DFROSTBYTE_D3D11=OFF
option(FROSTBYTE_D3D11 "Рисовать фон через DirectX 11" ON)

# Только для отладки интерфейса: копия без требования прав администратора.
option(FROSTBYTE_DEV_BYPASS "Сборка без манифеста администратора (для отладки)" OFF)

# ---------------------------------------------------------------- движок (DLL)
add_library(frostbyte_engine SHARED
    engine/hardkill_engine.cpp
    engine/hardkill_api.h
)
target_include_directories(frostbyte_engine PRIVATE engine)
target_compile_definitions(frostbyte_engine PRIVATE HARDKILL_ENGINE_EXPORTS UNICODE _UNICODE)
target_link_libraries(frostbyte_engine PRIVATE user32 psapi)
set_target_properties(frostbyte_engine PROPERTIES
    OUTPUT_NAME "frostbyte_engine"
    PREFIX ""
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

# ---------------------------------------------------------------- приложение
set(APP_SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/settings.cpp
    src/settings.h
    src/settingsdialog.cpp
    src/settingsdialog.h
    src/theme.cpp
    src/theme.h
    src/backdrop.cpp
    src/backdrop.h
    src/lamps.cpp
    src/lamps.h
    src/titlebar.cpp
    src/titlebar.h
    src/processes.cpp
    src/processes.h
    src/elevation.cpp
    src/elevation.h
    src/softkill.cpp
    src/softkill.h
    src/engines.cpp
    src/engines.h
    src/watchdog.cpp
    src/watchdog.h
    src/watchdogcfg.h
    src/config.h
    src/engine_catalog.h
    engine/hardkill_api.h
)

if(FROSTBYTE_D3D11)
    list(APPEND APP_SOURCES src/aurora_d3d11.cpp src/aurora_d3d11.h)
endif()

qt_add_executable(Frostbyte WIN32 ${APP_SOURCES})

target_include_directories(Frostbyte PRIVATE src engine)
target_link_libraries(Frostbyte PRIVATE Qt6::Widgets Qt6::Concurrent user32 psapi)

if(FROSTBYTE_D3D11)
    target_compile_definitions(Frostbyte PRIVATE FROSTBYTE_D3D11)
    target_link_libraries(Frostbyte PRIVATE d3d11 dxgi d3dcompiler)
endif()

if(MSVC)
    target_compile_options(Frostbyte PRIVATE /utf-8 /W3)
    target_compile_options(frostbyte_engine PRIVATE /utf-8 /W3)

    # Только от администратора: Windows показывает на exe жёлто-синий щит UAC
    # и требует подтверждения при каждом запуске.
    if(NOT FROSTBYTE_DEV_BYPASS)
        target_link_options(Frostbyte PRIVATE
            "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'")
    endif()
endif()

if(FROSTBYTE_DEV_BYPASS)
    target_compile_definitions(Frostbyte PRIVATE FROSTBYTE_DEV_BYPASS)
endif()

add_dependencies(Frostbyte frostbyte_engine)

# ---------------------------------------------------------------- сторож
# Постоянный фон: следит за списком целей и гасит их движком.
add_executable(watchdogfrostbyte WIN32
    watchdog/main.cpp
    src/watchdog.cpp
    src/watchdog.h
    src/watchdogcfg.h
    engine/hardkill_api.h
)
target_include_directories(watchdogfrostbyte PRIVATE src engine)
target_link_libraries(watchdogfrostbyte PRIVATE Qt6::Core user32 psapi)

if(MSVC)
    target_compile_options(watchdogfrostbyte PRIVATE /utf-8 /W3)
    if(NOT FROSTBYTE_DEV_BYPASS)
        target_link_options(watchdogfrostbyte PRIVATE
            "/MANIFESTUAC:level='requireAdministrator' uiAccess='false'")
    endif()
endif()

add_dependencies(Frostbyte watchdogfrostbyte)
