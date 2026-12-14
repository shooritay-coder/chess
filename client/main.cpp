#include "BotGameSession.hpp"
#include "ConsoleUI.hpp"
#include "LocalGameSession.hpp"
#include "NetworkClient.hpp"
#include "OnlineGameSession.hpp"

#include <memory>
#include <string>

using namespace std;

static bool connectToServer(NetworkClient& network, string& ip, string& port,
                            string& playerName) {
    showMessage("===== Chess Client - Connect to the server =====");
    bool askIp = true;
    bool askPort = true;

    while (true) {
        if (askIp && !askText("Server IP address", ip, ip)) {
            return false;
        }
        if (askPort && !askText("Server port", port, port)) {
            return false;
        }
        if (playerName.empty() && !askText("Your name", "Player", playerName)) {
            return false;
        }

        showMessage("Connecting to " + ip + ":" + port + " ...");
        string error;
        if (network.connect(ip, port, playerName, error) == ConnectResult::Ok) {
            return true;
        }

        askIp = false;
        askPort = false;
        int choice = askAfterConnectionFailure(error);
        if (choice == CONNECT_EXIT) {
            return false;
        } else if (choice == CONNECT_CHANGE_IP) {
            askIp = true;
        } else if (choice == CONNECT_CHANGE_PORT) {
            askPort = true;
        }
    }
}

static void playLocalGame() {
    unique_ptr<ChessFrontend> gui = make_unique<ChessFrontend>();
    LocalGameSession session(*gui, "White Player", "Black Player");
    session.run();
}

static void playBotGame() {
    int level = askDifficulty();
    if (level == 0) {
        return;
    }
    int color = askColor();
    if (color == 0) {
        return;
    }

    string exePath = StockfishEngine::findExecutable();
    if (exePath.empty()) {
        showError("Stockfish was not found. Put stockfish.exe next to client.exe "
                  "(or into a folder called 'stockfish'), or set the environment "
                  "variable CHESS_STOCKFISH to its full path.");
        return;
    }
    unique_ptr<StockfishEngine> engine = make_unique<StockfishEngine>();
    string error;
    if (!engine->start(exePath, level, error)) {
        showError(error);
        return;
    }

    Color humanColor = Color::White;
    if (color == 2) {
        humanColor = Color::Black;
    }
    unique_ptr<ChessFrontend> gui = make_unique<ChessFrontend>();
    BotGameSession session(*gui, std::move(engine), level, humanColor);
    session.run();
}

static void playOnlineGame(NetworkClient& network) {
    if (!network.isConnected()) {
        return;
    }
    unique_ptr<ChessFrontend> gui = make_unique<ChessFrontend>();
    OnlineGameSession session(*gui, network);
    session.run();
}

int main() {
    NetworkClient network;
    string ip = "127.0.0.1";
    string port = "53000";
    string playerName;

    while (connectToServer(network, ip, port, playerName)) {
        while (true) {
            Message oldMessage;
            while (network.poll(oldMessage) == PollResult::GotMessage) {
            }
            if (!network.isConnected()) {
                break;
            }

            int choice = askMainMenu(ip + ":" + port);
            if (choice == MENU_LOCAL) {
                playLocalGame();
            } else if (choice == MENU_BOT) {
                playBotGame();
            } else if (choice == MENU_ONLINE) {
                playOnlineGame(network);
            } else {
                network.disconnect();
                return 0;
            }
        }
        showError("The connection to the server was lost. Please connect again.");
    }
    network.disconnect();
    return 0;
}
