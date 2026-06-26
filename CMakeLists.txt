cmake_minimum_required(VERSION 3.14)
project(Minesweeper VERSION 1.0.0 LANGUAGES CXX)

# Require C++17 for structured bindings.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Collect sources.
set(SOURCES
    src/main.cpp
    src/MinesweeperGame.cpp
    src/GUI.cpp
)

set(HEADERS
    src/MinesweeperGame.h
    src/GUI.h
)

# Create executable.
add_executable(minesweeper WIN32 ${SOURCES} ${HEADERS})

# Link Windows libraries.
target_link_libraries(minesweeper PRIVATE
    gdi32
    user32
    comctl32
)

# MSVC-specific settings.
if(MSVC)
    target_compile_options(minesweeper PRIVATE /W4)
    # Statically link the CRT so the exe is self-contained.
    set_property(TARGET minesweeper PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# Install rule.
install(TARGETS minesweeper RUNTIME DESTINATION .)
