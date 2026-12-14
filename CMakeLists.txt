cmake_minimum_required(VERSION 3.16)
project(ChessProject CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SFML 3 (in MSYS2 UCRT64:  pacman -S mingw-w64-ucrt-x86_64-sfml)
find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Network)

# ---------------- files used by both programs ----------------
set(COMMON_SOURCES
        common/Types.cpp
        common/Piece.cpp
        common/Board.cpp
        common/ChessGame.cpp
        common/Protocol.cpp)

# ---------------- server ----------------
add_executable(server
        server/main.cpp
        server/Server.cpp
        server/ClientSession.cpp
        server/Matchmaker.cpp
        server/Logger.cpp
        ${COMMON_SOURCES})
target_link_libraries(server PRIVATE SFML::Network SFML::System)

# ---------------- client ----------------
# Needs the course-provided GUI, which is not part of this repository.
if(EXISTS ${CMAKE_SOURCE_DIR}/ProvidedGUI/ChessFrontend.cpp)
add_executable(client
        client/main.cpp
        client/ConsoleUI.cpp
        client/NetworkClient.cpp
        client/GameSession.cpp
        client/LocalGameSession.cpp
        client/BotGameSession.cpp
        client/OnlineGameSession.cpp
        client/Process.cpp
        client/StockfishEngine.cpp
        ProvidedGUI/ChessFrontend.cpp
        ${COMMON_SOURCES})
target_include_directories(client PRIVATE ProvidedGUI)
target_link_libraries(client PRIVATE
        SFML::Graphics SFML::Window SFML::System SFML::Network)

# The GUI looks for the piece images in "assets" next to the program (or in
# ProvidedGUI/assets). Copy them next to client.exe after every build.
add_custom_command(TARGET client POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_SOURCE_DIR}/ProvidedGUI/assets
                $<TARGET_FILE_DIR:client>/assets)

# If stockfish.exe is in the "stockfish" folder, copy it next to client.exe too.
if(EXISTS ${CMAKE_SOURCE_DIR}/stockfish/stockfish.exe)
    add_custom_command(TARGET client POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    ${CMAKE_SOURCE_DIR}/stockfish/stockfish.exe
                    $<TARGET_FILE_DIR:client>)
endif()

endif() # client

# ---------------- rules test (no SFML needed) ----------------
# Runs the move generator on known positions. It prints PASS or FAIL.
# (In a Debug build it can take a minute.)
add_executable(rules_test tests/perft_test.cpp ${COMMON_SOURCES})

# more warnings while learning
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(server PRIVATE -Wall -Wextra)
    if(TARGET client)
        target_compile_options(client PRIVATE -Wall -Wextra)
    endif()
    target_compile_options(rules_test PRIVATE -Wall -Wextra)
endif()
