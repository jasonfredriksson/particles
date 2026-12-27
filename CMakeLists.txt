cmake_minimum_required(VERSION 3.21)
project(NeonParticleEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(NEON_BUILD_TESTS "Build unit tests" ON)

# SFML 2.x is required. SFML 3 is not API-compatible with this project.
find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

set(NEON_ENGINE_SOURCES
    src/Random.cpp
    src/Emitter.cpp
    src/ParticleSystem.cpp
    src/HUD.cpp
)

add_library(neon_engine STATIC ${NEON_ENGINE_SOURCES})
target_include_directories(neon_engine PUBLIC include)
target_link_libraries(neon_engine PUBLIC
    sfml-graphics
    sfml-window
    sfml-system
)

if(MSVC)
    target_compile_options(neon_engine PRIVATE /W4 /permissive-)
else()
    target_compile_options(neon_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE neon_engine)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /permissive-)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy SFML (and other) runtime DLLs next to the executable on Windows.
if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:${PROJECT_NAME}>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
endif()

if(NEON_BUILD_TESTS)
    enable_testing()

    add_executable(neon_tests
        tests/test_main.cpp
        tests/test_math.cpp
        tests/test_particle.cpp
        tests/test_emitter.cpp
        tests/test_system.cpp
    )
    target_include_directories(neon_tests PRIVATE tests)
    target_link_libraries(neon_tests PRIVATE neon_engine)
    if(MSVC)
        target_compile_options(neon_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(neon_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME unit COMMAND neon_tests)
    add_test(NAME help COMMAND ${PROJECT_NAME} --help)

    find_program(XVFB_RUN_EXECUTABLE xvfb-run)
    set(SMOKE_SCREENSHOT "${CMAKE_BINARY_DIR}/smoke.png")
    if(UNIX AND NOT APPLE AND XVFB_RUN_EXECUTABLE)
        add_test(NAME smoke
            COMMAND ${XVFB_RUN_EXECUTABLE} -a
                    $<TARGET_FILE:${PROJECT_NAME}>
                    --frames 36 --seed 42 --width 800 --height 450
                    --screenshot ${SMOKE_SCREENSHOT})
    else()
        add_test(NAME smoke
            COMMAND ${PROJECT_NAME}
                    --frames 36 --seed 42 --width 800 --height 450
                    --screenshot ${SMOKE_SCREENSHOT})
    endif()
    set_tests_properties(smoke PROPERTIES TIMEOUT 60)
endif()
