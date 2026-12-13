cmake_minimum_required(VERSION 3.28)
project(BilliardGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Gunakan package SFML 3.1.0 yang cocok dengan compiler dan arsitektur.
# Audio dipakai untuk musik latar dan sfx (assets/audio).
find_package(SFML 3.1.0 EXACT CONFIG REQUIRED COMPONENTS Graphics Window System Audio)

file(GLOB SOURCES "*.cpp")
add_executable(BilliardGame ${SOURCES})
target_link_libraries(BilliardGame PRIVATE SFML::Graphics SFML::Window SFML::System SFML::Audio)
target_compile_definitions(BilliardGame PRIVATE
    BILLIARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
add_custom_command(TARGET BilliardGame POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:BilliardGame>/assets"
    VERBATIM)

# Salin DLL SFML untuk build Windows yang memakai shared library.
if(WIN32)
    get_target_property(SFML_GRAPHICS_TYPE SFML::Graphics TYPE)
    if(SFML_GRAPHICS_TYPE STREQUAL "SHARED_LIBRARY")
        add_custom_command(TARGET BilliardGame POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:SFML::Graphics>"
                "$<TARGET_FILE:SFML::Window>"
                "$<TARGET_FILE:SFML::System>"
                "$<TARGET_FILE:SFML::Audio>"
                "$<TARGET_FILE_DIR:BilliardGame>"
            VERBATIM)
    endif()
endif()

# Pengujian logika aturan dan fisika; jalankan dengan: ctest --test-dir build --output-on-failure
include(CTest)
if(BUILD_TESTING)
    add_executable(BilliardRuleTests
        tests/RuleTests.cpp Ball.cpp Player.cpp RuleManager.cpp PhysicsEngine.cpp Table.cpp)
    target_include_directories(BilliardRuleTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(BilliardRuleTests PRIVATE SFML::Graphics SFML::Window SFML::System)
    add_test(NAME BilliardRuleTests COMMAND BilliardRuleTests)
endif()
