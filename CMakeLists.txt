cmake_minimum_required(VERSION 3.16)
project(CPUSchedulerQt VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(CPUSchedulerQt
    main.cpp
    mainwindow.cpp
    mainwindow.h
    moderninterface.cpp
    moderninterface.h
    ganttwidget.cpp
    ganttwidget.h
    process.cpp
    process.h
    results.cpp
    results.h
    scheduler.cpp
    scheduler.h
)

target_link_libraries(CPUSchedulerQt PRIVATE Qt6::Widgets)

set_target_properties(CPUSchedulerQt PROPERTIES
    WIN32_EXECUTABLE TRUE
)