cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED VCPKG_TARGET_TRIPLET)
    set(VCPKG_TARGET_TRIPLET "x64-mingw-dynamic" CACHE STRING "Vcpkg target triplet" FORCE)
endif()

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    file(TO_CMAKE_PATH "$ENV{USERPROFILE}/vcpkg" VCPKG_ROOT)
    if(EXISTS "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
        set(CMAKE_TOOLCHAIN_FILE "${VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file" FORCE)
    endif()
endif()

project(FASTDefense LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG ON)

find_package(raylib CONFIG REQUIRED)

add_executable(FASTDefense
    src/main.cpp
    src/audio/AudioManager.h
    src/audio/AudioManager.cpp
    src/ui/GameWindow.h
    src/ui/GameWindow.cpp
    src/ui/MainMenu.h
    src/ui/MainMenu.cpp
    src/ui/Viewport.h
    src/ui/GameAssets.h
    src/ui/GameAssets.cpp
    src/ui/Hud.h
    src/ui/Hud.cpp
    src/logic/GameState.h
    src/logic/GameState.cpp
    src/logic/GameStageState.h
    src/logic/entities/Entity.h
    src/logic/entities/Enemy.h
    src/logic/entities/Enemy.cpp
    src/logic/entities/Projectile.h
    src/logic/entities/Projectile.cpp
    src/logic/entities/Tower.h
    src/logic/entities/Tower.cpp
    src/logic/systems/GridMap.h
    src/logic/systems/GridMap.cpp
    src/logic/systems/PowerGrid.h
    src/logic/systems/PowerGrid.cpp
    src/logic/systems/WaveManager.h
    src/logic/systems/WaveManager.cpp
    src/logic/systems/UndoManager.h
    src/logic/systems/UndoManager.cpp
    src/logic/dsa/structures/DynamicSafeArray.h
    src/logic/dsa/structures/DynamicSafeArray.tpp
    src/logic/dsa/structures/DoublyLinkedList.h
    src/logic/dsa/structures/DoublyLinkedList.tpp
    src/logic/dsa/structures/Queue.h
    src/logic/dsa/structures/Stack.h
    src/logic/dsa/structures/BinaryHeap.h
    src/logic/dsa/structures/PriorityQueue.h
    src/logic/dsa/structures/Graph.h
    src/logic/dsa/algorithms/Algos.h
)

target_include_directories(FASTDefense PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(FASTDefense PRIVATE raylib)

add_custom_command(TARGET FASTDefense POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:FASTDefense>/assets"
    COMMENT "Copying assets to output directory"
)
