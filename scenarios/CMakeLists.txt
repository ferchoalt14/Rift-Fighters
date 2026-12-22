cmake_minimum_required(VERSION 3.16)
project(RiftFighters LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(RIFT_BUILD_GAME "Build the Qt Widgets game" ON)
option(RIFT_BUILD_TESTS "Build standalone animation tests" OFF)

if(RIFT_BUILD_GAME)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    add_executable(RiftFighters WIN32
        main.cpp
        gamewindow.h gamewindow.cpp
        character.h character.cpp
        ability.h stage.h
        gojoanimation.h gojoanimation.cpp
        sprites.qrc
    )
    set_target_properties(RiftFighters PROPERTIES AUTORCC ON)
    target_link_libraries(RiftFighters PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
    include(GNUInstallDirs)
    install(TARGETS RiftFighters RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

if(RIFT_BUILD_TESTS)
    enable_testing()
    add_executable(AnimationTest tests/animation_test.cpp character.cpp gojoanimation.cpp)
    add_test(NAME AnimationTest COMMAND AnimationTest)
endif()
