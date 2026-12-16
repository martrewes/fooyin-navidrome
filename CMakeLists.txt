cmake_minimum_required(VERSION 3.19)
project(fooyin-navidrome VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Network)
find_package(Fooyin REQUIRED)

create_fooyin_plugin(
    navidrome
    DEPENDS
        Fooyin::Core
        Fooyin::Gui
        Fooyin::Utils
        Qt6::Network
    SOURCES
        navidromecoverprovider.h
        navidromecoverprovider.cpp
        navidromeplugin.h
        navidromeplugin.cpp
        navidromescrobbler.h
        navidromescrobbler.cpp
        navidromesettings.h
        navidromesettings.cpp
        navidromewidget.h
        navidromewidget.cpp
)

create_fooyin_plugin_bundle(
    navidrome
    NAME navidrome
)
