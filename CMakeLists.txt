cmake_minimum_required(VERSION 3.22)

project(ChessGame VERSION 0.1.0 LANGUAGES CXX)

# Enforce C++17 across all targets (required by SFML 3.x)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Support Debug and Release configurations for single-config and multi-config generators
get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(IS_MULTI_CONFIG)
    set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "Supported build configurations" FORCE)
else()
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Choose the build type (Debug or Release)" FORCE)
    endif()
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release")
endif()

# Helper to apply consistent warning and MinGW static runtime options
function(chess_configure_target target_name is_executable)
    target_compile_features(${target_name} PUBLIC cxx_std_17)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if(MINGW AND is_executable)
            target_link_options(${target_name} PRIVATE
                -static
                -static-libgcc
                -static-libstdc++
            )
        endif()
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Pure C++17 Chess Engine Library (strictly independent of SFML)
# ---------------------------------------------------------------------------
add_library(chess_engine STATIC
    src/engine/ChessTypes.cpp
    src/engine/Position.cpp
    src/engine/Move.cpp
    src/engine/Board.cpp
    src/engine/MoveValidator.cpp
    src/pieces/Piece.cpp
    src/pieces/Pawn.cpp
    src/pieces/Knight.cpp
    src/pieces/Bishop.cpp
    src/pieces/Rook.cpp
    src/pieces/Queen.cpp
    src/pieces/King.cpp
    src/game/Player.cpp
    src/game/GameRules.cpp
    src/game/Game.cpp
)
target_include_directories(chess_engine PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
chess_configure_target(chess_engine FALSE)

# ---------------------------------------------------------------------------
# Pure C++17 Chess AI & Turn Controller Library (strictly independent of SFML)
# ---------------------------------------------------------------------------
find_package(Threads REQUIRED)

add_library(chess_ai STATIC
    src/ai/BoardEvaluator.cpp
    src/ai/ChessAI.cpp
    src/ai/ComputerPlayer.cpp
    src/game/GameController.cpp
)
target_link_libraries(chess_ai PUBLIC
    chess_engine
    Threads::Threads
)
chess_configure_target(chess_ai FALSE)

# ---------------------------------------------------------------------------
# JSON & SFML 3.x Dependencies (pinned releases, offline/headless storage + UI)
# ---------------------------------------------------------------------------
set(JSON_BuildTests OFF CACHE BOOL "Build nlohmann_json unit tests" FORCE)
set(JSON_Install OFF CACHE BOOL "Install nlohmann_json targets" FORCE)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(nlohmann_json)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "Build SFML Audio module" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "Build SFML Network module" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        3.0.2
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(SFML)

# ---------------------------------------------------------------------------
# Persistent JSON Storage Library (independent of SFML rendering)
# ---------------------------------------------------------------------------
add_library(chess_storage STATIC
    src/storage/FileStorage.cpp
    src/storage/GameSerializer.cpp
    src/storage/SaveGameManager.cpp
    src/storage/GameHistoryManager.cpp
)
target_link_libraries(chess_storage PUBLIC
    chess_engine
    nlohmann_json::nlohmann_json
)
chess_configure_target(chess_storage FALSE)

# ---------------------------------------------------------------------------
# Graphical Desktop Application Target
# ---------------------------------------------------------------------------
add_executable(ChessGame
    src/main.cpp
    src/resources/ResourceManager.cpp
    src/input/InputHandler.cpp
    src/input/BoardController.cpp
    src/gui/AppSession.cpp
    src/gui/Button.cpp
    src/gui/GameHistoryDetailsScreen.cpp
    src/gui/GameHistoryScreen.cpp
    src/gui/GameplayHud.cpp
    src/gui/MainMenu.cpp
    src/gui/ModalDialog.cpp
    src/gui/PlayerNameDialog.cpp
    src/gui/Renderer.cpp
    src/gui/SavedGamesScreen.cpp
    src/gui/UiHelpers.cpp
    src/gui/Application.cpp
)
target_link_libraries(ChessGame PRIVATE
    chess_engine
    chess_ai
    chess_storage
    SFML::Graphics
    SFML::Window
    SFML::System
    $<$<PLATFORM_ID:Windows>:SFML::Main>
)
set_target_properties(ChessGame PROPERTIES
    OUTPUT_NAME "Chess"
    WIN32_EXECUTABLE TRUE
)
chess_configure_target(ChessGame TRUE)

add_custom_command(TARGET ChessGame POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:ChessGame>/assets"
)

install(TARGETS ChessGame
    RUNTIME DESTINATION .
    CONFIGURATIONS Release
    COMPONENT ChessApp
)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    DESTINATION .
    COMPONENT ChessApp
)
install(FILES "${CMAKE_BINARY_DIR}/_deps/sfml-src/license.md"
    DESTINATION licenses
    RENAME SFML-LICENSE.txt
    COMPONENT ChessApp
    OPTIONAL
)
install(FILES "${CMAKE_BINARY_DIR}/_deps/freetype-src/docs/FTL.TXT"
    DESTINATION licenses
    RENAME FreeType-FTL.txt
    COMPONENT ChessApp
    OPTIONAL
)
install(FILES "${CMAKE_BINARY_DIR}/_deps/nlohmann_json-src/LICENSE.MIT"
    DESTINATION licenses
    RENAME nlohmann_json-LICENSE.txt
    COMPONENT ChessApp
    OPTIONAL
)

# ---------------------------------------------------------------------------
# Automated Engine Unit Tests (pure C++17, no graphical window)
# ---------------------------------------------------------------------------
enable_testing()

add_executable(chess_tests
    tests/test_engine.cpp
)
target_link_libraries(chess_tests PRIVATE
    chess_engine
)
chess_configure_target(chess_tests TRUE)

add_test(NAME ChessEngineTests COMMAND chess_tests)

# ---------------------------------------------------------------------------
# Persistent Storage, Serialization & History Tests (headless JSON storage)
# ---------------------------------------------------------------------------
add_executable(storage_tests
    tests/test_storage.cpp
)
target_link_libraries(storage_tests PRIVATE
    chess_storage
)
chess_configure_target(storage_tests TRUE)

add_test(NAME StorageTests COMMAND storage_tests)

# ---------------------------------------------------------------------------
# Automated AI & Multithreaded GameController Tests (headless C++17)
# ---------------------------------------------------------------------------
add_executable(ai_tests
    tests/test_ai.cpp
)
target_link_libraries(ai_tests PRIVATE
    chess_ai
    chess_storage
)
chess_configure_target(ai_tests TRUE)

add_test(NAME ChessAiTests COMMAND ai_tests)

# ---------------------------------------------------------------------------
# Graphical Board & Resource Verification Tests (offscreen RenderTexture)
# ---------------------------------------------------------------------------
add_executable(gui_board_tests
    tests/test_gui_board.cpp
    src/resources/ResourceManager.cpp
    src/input/InputHandler.cpp
    src/input/BoardController.cpp
    src/gui/AppSession.cpp
    src/gui/Button.cpp
    src/gui/GameHistoryDetailsScreen.cpp
    src/gui/GameHistoryScreen.cpp
    src/gui/GameplayHud.cpp
    src/gui/MainMenu.cpp
    src/gui/ModalDialog.cpp
    src/gui/PlayerNameDialog.cpp
    src/gui/Renderer.cpp
    src/gui/SavedGamesScreen.cpp
    src/gui/UiHelpers.cpp
    src/gui/Application.cpp
)
target_link_libraries(gui_board_tests PRIVATE
    chess_engine
    chess_ai
    chess_storage
    SFML::Graphics
    SFML::Window
    SFML::System
)
chess_configure_target(gui_board_tests TRUE)

add_test(NAME GuiBoardTests COMMAND gui_board_tests)
