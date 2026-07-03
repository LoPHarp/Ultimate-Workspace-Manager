cmake_minimum_required(VERSION 3.20)
project(UltimateWorkspaceManager LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(CORE_SOURCES
    src/main.cpp
    src/Logger.hpp
    src/Logger.cpp
    src/MenuController.hpp
    src/MenuController.cpp
    src/ModuleAudio/ModuleAudio.hpp
    src/ModuleAudio/ModuleAudio.cpp
)

set(GUI_SOURCES
    src/MainWindow.h
    src/MainWindow.cpp
    src/MainWindow.ui
)

add_executable(UltimateWorkspaceManager WIN32 ${CORE_SOURCES} ${GUI_SOURCES})

target_link_libraries(UltimateWorkspaceManager PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)