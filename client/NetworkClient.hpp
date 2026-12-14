#pragma once
#include "../common/Protocol.hpp"

#include <SFML/Network.hpp>

#include <string>

using namespace std;

enum class ConnectResult { Ok, BadAddress, BadPort, Failed };
enum class PollResult { GotMessage, NothingYet, Disconnected };

class NetworkClient {
public:
    NetworkClient() : connected_(false) {}

    ConnectResult connect(const string& ip, const string& port,
                          const string& playerName, string& error);

    bool isConnected() const { return connected_; }

    bool send(const Message& message);
    PollResult poll(Message& message);
    void disconnect();

    static bool isValidIp(const string& text);
    static bool isValidPort(const string& text, unsigned short& port);

private:
    sf::TcpSocket socket_;
    bool connected_;
};
