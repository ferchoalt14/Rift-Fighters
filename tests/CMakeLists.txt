cmake_minimum_required(VERSION 3.16)
project(RiftFighters LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
add_executable(RiftFighters WIN32
    main.cpp
    gamewindow.h gamewindow.cpp
    gojoanimation.h gojoanimation.cpp
    sprites.qrc
)
target_link_libraries(RiftFighters PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
include(CTest)
if(BUILD_TESTING)
    add_executable(AnimationTest tests/animation_test.cpp gojoanimation.cpp)
    target_include_directories(AnimationTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME AnimationTest COMMAND AnimationTest)
endif()
include(GNUInstallDirs)
install(TARGETS RiftFighters RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
