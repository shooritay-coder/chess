#!/bin/sh
# Same build for a Unix-like shell (MSYS2 UCRT64 terminal, or Linux with SFML 3).
set -e
COMMON="common/Types.cpp common/Piece.cpp common/Board.cpp common/ChessGame.cpp common/Protocol.cpp"

echo "Building server ..."
g++ -std=c++17 -Wall -Wextra \
    server/main.cpp server/Server.cpp server/ClientSession.cpp server/Matchmaker.cpp server/Logger.cpp \
    $COMMON -o server.exe -lsfml-network -lsfml-system

if [ ! -f ProvidedGUI/ChessFrontend.cpp ]; then
    echo "Skipping client: ProvidedGUI is not included in this repository."
    exit 0
fi
echo "Building client ..."
g++ -std=c++17 -Wall -Wextra \
    client/main.cpp client/ConsoleUI.cpp client/NetworkClient.cpp client/GameSession.cpp \
    client/LocalGameSession.cpp client/BotGameSession.cpp client/OnlineGameSession.cpp \
    client/Process.cpp client/StockfishEngine.cpp ProvidedGUI/ChessFrontend.cpp \
    $COMMON -IProvidedGUI -o client.exe \
    -lsfml-graphics -lsfml-window -lsfml-system -lsfml-network

echo "BUILD SUCCEEDED"
