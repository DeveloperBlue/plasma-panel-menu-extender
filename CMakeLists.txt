cmake_minimum_required(VERSION 3.20)

project(plasma-panel-menu-extender VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Plasma REQUIRED)
find_package(KF6CoreAddons REQUIRED)
find_package(KF6Config REQUIRED)
find_package(KF6I18n REQUIRED)
find_package(KF6Service REQUIRED)
find_package(KF6KIO REQUIRED)

add_library(panelmenuextender MODULE
    panelmenuextender.cpp
    panelmenuextender.h
    menuconfig.cpp
    menuconfig.h
    actionresolver.cpp
    actionresolver.h
)

target_link_libraries(panelmenuextender PRIVATE
    Plasma::Plasma
    KF6::CoreAddons
    KF6::ConfigCore
    KF6::I18n
    KF6::Service
    KF6::KIOGui
    Qt6::Gui
)

set_target_properties(panelmenuextender PROPERTIES
    PREFIX ""
    OUTPUT_NAME "com.michaelrooplall.plasma-panel-menu-extender"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugin"
)

install(TARGETS panelmenuextender
    LIBRARY DESTINATION lib/x86_64-linux-gnu/qt6/plugins/plasma/containmentactions
)
