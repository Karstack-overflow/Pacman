cmake_minimum_required(VERSION 3.21)
project(Pacman VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(PACMAN_STATISCH "Alles in eine einzige EXE einbauen (MinGW mit statischem Qt)" OFF)
if(PACMAN_STATISCH)
    set(CMAKE_FIND_LIBRARY_SUFFIXES .a)     # sonst werden die Importbibliotheken der DLLs gefunden
    set(CMAKE_DISABLE_FIND_PACKAGE_harfbuzz ON)     # dessen CMake-Konfiguration kennt nur die DLL
    add_link_options(-static -s)
    # Was die statischen Bibliotheken von Qt ihrerseits brauchen
    string(APPEND CMAKE_CXX_STANDARD_LIBRARIES
        " -lharfbuzz -lgraphite2 -lglib-2.0 -lintl -liconv -lpcre2-8 -lbrotlidec -lbrotlicommon -lbz2 -lz"
        " -lcrypt32 -lbcrypt -lws2_32 -lrpcrt4 -lusp10 -ldwrite -lole32 -lshlwapi")
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Widgets)
qt_standard_project_setup()

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Spielregeln, ohne Oberfläche
qt_add_library(pacman_regeln STATIC
    Pacman/Figur.cpp Pacman/Figur.h
    Pacman/Geist.cpp Pacman/Geist.h
    Pacman/Highscore.cpp Pacman/Highscore.h
    Pacman/Pacman.cpp Pacman/Pacman.h
    Pacman/Richtung.h
    Pacman/Spiel.cpp Pacman/Spiel.h
    Pacman/Spielfeld.cpp Pacman/Spielfeld.h
)
target_include_directories(pacman_regeln PUBLIC Pacman)
target_link_libraries(pacman_regeln PUBLIC Qt6::Core)
file(GLOB level_dateien RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS Pacman/level/*.txt)
qt_add_resources(pacman_regeln level PREFIX /level BASE Pacman/level FILES ${level_dateien})

# Fenster, Zeichnen und Ton
qt_add_library(pacman_oberflaeche STATIC
    Pacman/Button.cpp Pacman/Button.h
    Pacman/Darstellung.cpp Pacman/Darstellung.h
    Pacman/Game.cpp Pacman/Game.h
    Pacman/Ton.cpp Pacman/Ton.h
)
target_link_libraries(pacman_oberflaeche PUBLIC pacman_regeln Qt6::Gui Qt6::Widgets)
if(WIN32)
    target_link_libraries(pacman_oberflaeche PRIVATE winmm)
endif()

qt_add_executable(Pacman WIN32 Pacman/main.cpp)
target_link_libraries(Pacman PRIVATE pacman_oberflaeche)
qt_import_plugins(Pacman EXCLUDE_BY_TYPE imageformats iconengines)    # nur beim statischen Qt von Belang
if(WIN32)
    enable_language(RC)
    target_sources(Pacman PRIVATE Pacman/Pacman.rc)
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
