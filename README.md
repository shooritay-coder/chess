# C++ Chess — Client / Server

Chess in C++17 with two separate programs (Client + Server), SFML 3 for the
GUI and networking, and Stockfish as the Bot's engine.

> **Note:** the GUI used by the client was provided by the course and is not
> included here. The server and the rules test build without it. The client
> needs the `ProvidedGUI/` folder, so the client instructions below apply only
> if you have it.

## Folder layout

```
ChessProject/
├── build.bat / build.sh   build both programs
├── PROTOCOL.md            the network protocol (designed for this project)
├── common/                chess rules + protocol, shared by client and server
├── server/                server program
├── client/                client program (console screens + game sessions)
├── stockfish/             put stockfish.exe here (see below)
└── tests/                 sandbox tests (not needed to build/run)
```

## 1. Requirements

* MSYS2 **UCRT64** with g++ (C++17) and SFML 3 (`pacman -S mingw-w64-ucrt-x86_64-sfml`).
* A Stockfish executable (only the Client needs it, only for "Player vs Bot").

## 2. Compile

Open a **Windows terminal** and run from the project root (the folder that
contains `ProvidedGUI`):

```
build.bat
```

(or `./build.sh` from an MSYS2 UCRT64 shell). This produces `server.exe` and
`client.exe` in the project root. They can also be built separately:

```
g++ -std=c++17 server/main.cpp server/Server.cpp server/ClientSession.cpp server/Matchmaker.cpp server/Logger.cpp common/Types.cpp common/Piece.cpp common/Board.cpp common/ChessGame.cpp common/Protocol.cpp -o server.exe -lsfml-network -lsfml-system

g++ -std=c++17 client/main.cpp client/ConsoleUI.cpp client/NetworkClient.cpp client/GameSession.cpp client/LocalGameSession.cpp client/BotGameSession.cpp client/OnlineGameSession.cpp client/Process.cpp client/StockfishEngine.cpp ProvidedGUI/ChessFrontend.cpp common/Types.cpp common/Piece.cpp common/Board.cpp common/ChessGame.cpp common/Protocol.cpp -IProvidedGUI -o client.exe -lsfml-graphics -lsfml-window -lsfml-system -lsfml-network
```

**Always start `client.exe` from the project root**, because the GUI looks for
its piece images in `ProvidedGUI\assets`.

### Using CLion

The project contains a `CMakeLists.txt`, so CLion can open it directly:

1. **File > Open** and choose the project folder (the one with `CMakeLists.txt`).
2. **File > Settings > Build, Execution, Deployment > Toolchains**: add a
   **MinGW** toolchain and set its folder to `C:\msys64\ucrt64`
   (make it the default toolchain).
3. If CMake cannot find SFML, open **Settings > Build, Execution, Deployment >
   CMake** and add to *CMake options*: `-DCMAKE_PREFIX_PATH=C:/msys64/ucrt64`
4. CLion loads CMake and creates three run targets:
   * `server` - the server
   * `client` - the client (the piece images are copied next to it after each build)
   * `rules_test` - checks the chess rules (prints PASS / FAIL, needs no SFML)
5. Run `server` first. Then run `client`. To start a **second client**, open
   **Run > Edit Configurations**, select `client` and tick **Allow multiple
   instances**, then run it again. (Or start `client.exe` from a terminal.)
6. The client asks its questions in the console. If the questions do not
   appear in CLion's Run window, tick **Emulate terminal in output console**
   in the run configuration.
7. For "Player vs Bot" put `stockfish.exe` into the `stockfish` folder before
   building (it is copied next to `client.exe`), or set `CHESS_STOCKFISH`.

## 3. Run the server

```
server.exe            (default port 53000)
server.exe 54000      (custom port, 1024-65535)
```

On start-up the server prints, in the console, the IP address and port that
clients must use, e.g.:

```
[12:00:01] [INFO ] Listening on port 53000
[12:00:01] [INFO ] Clients on THIS computer connect to:  127.0.0.1 : 53000
[12:00:01] [INFO ] Clients on the same network connect to: 192.168.1.20 : 53000
```

It then logs every meaningful event: connect / disconnect, entering and
leaving the matchmaking queue, matches, game creation, accepted / rejected
moves, draw offers, resignations and game endings.

## 4. Run a client and connect

```
client.exe
```

1. **Connection screen** (console): enter the server IP, port and your name
   (Enter keeps the default in brackets). An invalid IP/port, a server that is
   not running, or a failed connection prints a clear error and lets you
   *try again / change IP / change port / exit*.
2. **Main menu** (only after a successful connection):
   `1) Local Game  2) Player vs Bot  3) Online Game  4) Exit`.

Playing: click a piece, then click the destination square (the provided GUI
always shows White at the bottom). Buttons on the right: **Offer Draw** and
**Resign** (with a Confirm / No dialog). Pawn promotion opens a piece chooser.
When a game ends a summary is shown; close the window to return to the menu.

### Local Game
Two people share one client. The game is managed and validated in the client;
the server is not involved. *Resign* and *Offer Draw* apply to the player whose
turn it is; the draw offer pops up for the opponent in the same window.

### Player vs Bot (difficulty levels)
Choose **Easy / Medium / Hard**, then White or Black. The Bot's move is
requested from Stockfish; the client validates and applies it. Draw offers are
disabled against the Bot; Resign works.

| Level | Stockfish settings |
|---|---|
| Easy | `Skill Level 0`, `go depth 1` |
| Medium | `Skill Level 9`, `go movetime 150` |
| Hard | `Skill Level 20` (max), `go movetime 1000` |

### Online Game and Matchmaking
Choose **Online Game**: a game window opens with "Searching for an opponent...".
When a second client also chooses Online Game the server pairs them, creates the
game, randomly assigns colours and both windows show the board. Closing the
window while searching cancels the search; closing it during a game counts as
resigning. All rules are enforced by the server; the client only shows the state
the server sends (input is locked until the server answers each move).

### Demonstrating several parallel Online games
Start one server and **four** clients (four `client.exe` windows, on one or
several computers on the same network). Connect them all to the server, pick
*Online Game* in each: clients 1+2 form game 1, clients 3+4 form game 2. The
server log shows both games ("2 active games"); moves in one game never reach
the other.

## 5. How Stockfish is integrated

`client\Process.*` starts `stockfish.exe` as a hidden child program and connects
its input and output to pipes (Win32 `CreateProcess`). `client\StockfishEngine.*`
talks the UCI text protocol with it: `uci` -> `isready` -> `setoption name Skill Level`
-> for each Bot move `position startpos moves ...` + `go ...` -> read the `bestmove`
line. The client never waits for Stockfish: every frame it only checks whether the
`bestmove` line has arrived (`PeekNamedPipe`), so the window stays responsive and no
threads are needed. Stockfish only *chooses* moves; our own `ChessGame` checks every
proposed move again before it is played.

The executable is looked for (first hit wins) in: the `CHESS_STOCKFISH`
environment variable, `stockfish.exe`, `stockfish\stockfish.exe`,
`..\stockfish\stockfish.exe` (relative to the folder you start the client from).
If it is not found the client prints a clear message and returns to the menu.
Download: https://stockfishchess.org/download/ (Windows build; rename to
`stockfish.exe`).

## 6. Rules implemented

All piece movement/blocking/capture rules, turn order, check, illegal moves that
leave the king in check, checkmate, stalemate, castling (with all conditions),
en passant, promotion (Queen/Rook/Bishop/Knight), resignation, draw by
agreement, and additionally insufficient material and the fifty-move rule.
The result and reason are passed to the GUI on game end. Threefold repetition is
not implemented.

## 7. Design summary

* `common/Piece` - abstract class `Piece` with one child class per piece
  (`Pawn`, `Knight`, `Bishop`, `Rook`, `Queen`, `King`); each one knows its own
  moves (polymorphism). `common/Board` - the pieces, whose turn it is, castling
  rights, en passant; it removes moves that leave the own king in check.
  `common/ChessGame` - plays moves, finds checkmate/stalemate, keeps the result.
  It is used by the server (Online games) and by the client (Local and Bot games).
* `common/Protocol` - a message is a text like `MOVE e2 e4` (see `PROTOCOL.md`).
* Server: `Server` (one thread, `sf::SocketSelector`, no locks), `ClientSession`,
  `Matchmaker` (list of waiting clients), `OnlineGame`, `Logger`.
* Client: `GameSession` (base class with the window loop) and its children
  `LocalGameSession`, `BotGameSession` (child of `LocalGameSession`) and
  `OnlineGameSession`; `NetworkClient`, `StockfishEngine`, `Process`, `ConsoleUI`.
* Code style: every file has `using namespace std;` after its includes, so the
  code says `string` and `vector` instead of `std::string` and `std::vector`.
  (Only `std::move` is still written out, because some functions have a
  parameter that is called `move`.)
* Resources are released automatically (RAII): sockets, the Stockfish program, the
  window. Dynamic objects are owned by `std::unique_ptr`; there is no `new`/`delete`.

## 8. Testing performed

* `tests/perft_test.cpp`: move generation checked against the published perft
  node counts of five standard positions (castling, en passant, promotion).
* `tests/e2e_server_test.py`: real sockets against the server — matchmaking,
  two parallel games, checkmate, illegal/out-of-turn/malformed input, draw
  offer accept/decline, resign, cancel search, disconnects while searching and
  in-game, promotion.
* Server, rules and client were also run under AddressSanitizer/UBSan.
