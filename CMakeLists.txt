cmake_minimum_required(VERSION 3.21)

project(CoboltEdgeFrontend VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Concurrent Widgets)

add_executable(cobolt-edge
    src/DesignTokens.h
    src/MainWindow.cpp
    src/MainWindow.h
    src/Theme.cpp
    src/Theme.h
    src/main.cpp
)

target_link_libraries(cobolt-edge PRIVATE Qt6::Concurrent Qt6::Widgets)
target_compile_features(cobolt-edge PRIVATE cxx_std_17)
