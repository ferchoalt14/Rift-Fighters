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
        ability.h cooldown.h stage.h combatdata.h statuseffects.h combatround.h combatround.cpp zuko.h zuko.cpp
        gojoanimation.h gojoanimation.cpp rem.h rem.cpp ellie.h ellie.cpp
    )
    # Keep the asset archive outside the executable: no giant qrc_sprites.cpp.
    set(RIFT_ASSET_ARCHIVE "${CMAKE_CURRENT_BINARY_DIR}/rift_assets.rcc")
    if(QT_VERSION_MAJOR EQUAL 6)
        qt6_add_binary_resources(RiftAssets "${CMAKE_CURRENT_SOURCE_DIR}/sprites.qrc"
            DESTINATION "${RIFT_ASSET_ARCHIVE}" OPTIONS --no-compress)
    else()
        qt5_add_binary_resources(RiftAssets "${CMAKE_CURRENT_SOURCE_DIR}/sprites.qrc"
            DESTINATION "${RIFT_ASSET_ARCHIVE}" OPTIONS --no-compress)
    endif()
    add_dependencies(RiftFighters_Zuko06 RiftAssets)
    # A generator expression prevents multi-config generators adding a subdirectory.
    set_target_properties(RiftFighters_Zuko06 PROPERTIES
        AUTORCC OFF
        RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_CURRENT_BINARY_DIR}>")
    target_link_libraries(RiftFighters_Zuko06 PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
    include(GNUInstallDirs)
    install(TARGETS RiftFighters_Zuko06 RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES "${RIFT_ASSET_ARCHIVE}" DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

if(RIFT_BUILD_TESTS)
    enable_testing()
    add_executable(AnimationTest tests/animation_test.cpp character.cpp gojoanimation.cpp zuko.cpp)
    add_test(NAME AnimationTest COMMAND AnimationTest)
    add_executable(ZukoTest tests/zuko_test.cpp character.cpp zuko.cpp)
    add_test(NAME ZukoTest COMMAND ZukoTest)
    add_executable(CombatTest tests/combat_test.cpp combatround.cpp character.cpp gojoanimation.cpp zuko.cpp rem.cpp ellie.cpp)
    add_test(NAME CombatTest COMMAND CombatTest)
    add_executable(EllieTest tests/ellie_test.cpp combatround.cpp character.cpp gojoanimation.cpp zuko.cpp rem.cpp ellie.cpp)
    add_test(NAME EllieTest COMMAND EllieTest)
    add_executable(CooldownTest tests/cooldown_test.cpp combatround.cpp character.cpp gojoanimation.cpp zuko.cpp rem.cpp ellie.cpp)
    add_test(NAME CooldownTest COMMAND CooldownTest)
endif()
