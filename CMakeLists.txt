cmake_minimum_required(VERSION 3.16)
project(RiftFighters_Zuko06 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(RIFT_BUILD_GAME "Build the Qt Widgets game" ON)
option(RIFT_BUILD_TESTS "Build standalone animation tests" OFF)

if(RIFT_BUILD_GAME)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    add_executable(RiftFighters_Zuko06 WIN32
        main.cpp
        gamewindow.h gamewindow.cpp hud.h hud.cpp meterdisplay.h
        character.h character.cpp
        ability.h stage.h combatdata.h combatround.h combatround.cpp zuko.h zuko.cpp
        gojoanimation.h gojoanimation.cpp rem.h rem.cpp
        sprites.qrc
    )
    set_target_properties(RiftFighters_Zuko06 PROPERTIES AUTORCC ON)
    target_link_libraries(RiftFighters_Zuko06 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
    include(GNUInstallDirs)
    install(TARGETS RiftFighters_Zuko06 RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

if(RIFT_BUILD_TESTS)
    enable_testing()
    add_executable(AnimationTest tests/animation_test.cpp character.cpp gojoanimation.cpp zuko.cpp)
    add_test(NAME AnimationTest COMMAND AnimationTest)
    add_executable(ZukoTest tests/zuko_test.cpp character.cpp zuko.cpp)
    add_test(NAME ZukoTest COMMAND ZukoTest)
    add_executable(CombatTest tests/combat_test.cpp combatround.cpp character.cpp gojoanimation.cpp zuko.cpp rem.cpp)
    add_test(NAME CombatTest COMMAND CombatTest)
endif()
