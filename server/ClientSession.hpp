#pragma once
#include "../common/Protocol.hpp"

#include <SFML/Network.hpp>

#include <memory>
#include <string>

using namespace std;

enum class ClientState { InMenu, Searching, InGame };

enum class ReceiveResult { GotMessage, NothingYet, BadMessage, Disconnected };

class ClientSession {
public:
    ClientSession(int id, unique_ptr<sf::TcpSocket> socket);

    int getId() const { return id_; }
    const string& getName() const { return name_; }
    void setName(const string& name) { name_ = name; }

    ClientState getState() const { return state_; }
    void setState(ClientState state) { state_ = state; }
    int getGameId() const { return gameId_; }
    void setGameId(int gameId) { gameId_ = gameId; }

    sf::TcpSocket& getSocket() { return *socket_; }

    bool send(const Message& message);

    ReceiveResult receive(Message& message);

    string getLabel() const;

private:
    int id_;
    unique_ptr<sf::TcpSocket> socket_;
    string name_;
    ClientState state_;
    int gameId_;
};
