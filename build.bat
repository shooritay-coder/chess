@echo off
setlocal
REM Build script for MSYS2 UCRT64 (same environment as the course).
REM Run from the project root (the folder that contains ProvidedGUI\).
set PATH=C:\msys64\ucrt64\bin;%PATH%

echo Building server.exe ...
g++ -std=c++17 -Wall -Wextra ^
    server/main.cpp server/Server.cpp server/ClientSession.cpp ^
    server/Matchmaker.cpp server/Logger.cpp ^
    common/Types.cpp common/Piece.cpp common/Board.cpp ^
    common/ChessGame.cpp common/Protocol.cpp ^
    -o server.exe ^
    -lsfml-network -lsfml-system
if errorlevel 1 goto :fail

if not exist ProvidedGUI\ChessFrontend.cpp (
    echo Skipping client.exe: ProvidedGUI is not included in this repository.
    exit /b 0
)
echo Building client.exe ...
g++ -std=c++17 -Wall -Wextra ^
    client/main.cpp client/ConsoleUI.cpp client/NetworkClient.cpp ^
    client/GameSession.cpp client/LocalGameSession.cpp ^
    client/BotGameSession.cpp client/OnlineGameSession.cpp ^
    client/Process.cpp client/StockfishEngine.cpp ^
    ProvidedGUI/ChessFrontend.cpp ^
    common/Types.cpp common/Piece.cpp common/Board.cpp ^
    common/ChessGame.cpp common/Protocol.cpp ^
    -IProvidedGUI ^
    -o client.exe ^
    -lsfml-graphics -lsfml-window -lsfml-system -lsfml-network
if errorlevel 1 goto :fail

echo.
echo BUILD SUCCEEDED: server.exe and client.exe
exit /b 0

:fail
echo.
echo BUILD FAILED
exit /b 1
