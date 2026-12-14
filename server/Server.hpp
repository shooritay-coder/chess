#pragma once
#include "ClientSession.hpp"
#include "Matchmaker.hpp"
#include "OnlineGame.hpp"

#include <SFML/Network.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

using namespace std;

class Server {
public:
    explicit Server(unsigned short port);

    bool start();
    void run();

private:
    unsigned short port_;
    sf::TcpListener listener_;
    sf::SocketSelector selector_;
    map<int, unique_ptr<ClientSession>> clients_;
    map<int, unique_ptr<OnlineGame>> games_;
    Matchmaker matchmaker_;
    vector<int> clientsToRemove_;
    vector<string> removeReasons_;
    int nextClientId_;
    int nextGameId_;

    void acceptNewClients();
    void readMessages(ClientSession& client);
    bool sendTo(int clientId, const Message& message);
    void markForRemoval(int clientId, const string& reason);
    bool isMarkedForRemoval(int clientId) const;
    void removeMarkedClients();
    void removeClient(int clientId, const string& reason);

    void handleMessage(ClientSession& client, const Message& message);
    void handleHello(ClientSession& client, const Message& message);
    void handleFindGame(ClientSession& client);
    void handleCancelFind(ClientSession& client);
    void handleMove(ClientSession& client, const Message& message);
    void handleResign(ClientSession& client);
    void handleOfferDraw(ClientSession& client);
    void handleDrawAnswer(ClientSession& client, const Message& message);

    OnlineGame* findGameOf(const ClientSession& client);
    void startGame(int firstClient, int secondClient);
    void sendState(OnlineGame& game);
    void endGameIfOver(OnlineGame& game);
    void endGame(OnlineGame& game, const string& winner, const string& reason);
    void sendError(ClientSession& client, const string& text);
    void sendMoveRejected(ClientSession& client, const string& reason);
};
