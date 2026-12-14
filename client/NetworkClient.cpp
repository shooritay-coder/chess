#include "NetworkClient.hpp"

#include <cctype>
#include <cstdlib>
#include <optional>

using namespace std;

bool NetworkClient::isValidIp(const string& text) {
    if (text == "localhost") {
        return true;
    }
    int numbers = 0;
    size_t position = 0;
    while (true) {
        size_t end = position;
        while (end < text.size() && isdigit(static_cast<unsigned char>(text[end]))) {
            end++;
        }
        if (end == position || end - position > 3) {
            return false;
        }
        if (atoi(text.substr(position, end - position).c_str()) > 255) {
            return false;
        }
        numbers++;
        if (end == text.size()) {
            break;
        }
        if (text[end] != '.') {
            return false;
        }
        position = end + 1;
    }
    return numbers == 4;
}

bool NetworkClient::isValidPort(const string& text, unsigned short& port) {
    if (text.empty() || text.size() > 5) {
        return false;
    }
    for (size_t i = 0; i < text.size(); i++) {
        if (!isdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    long number = strtol(text.c_str(), nullptr, 10);
    if (number < 1 || number > 65535) {
        return false;
    }
    port = static_cast<unsigned short>(number);
    return true;
}

ConnectResult NetworkClient::connect(const string& ip, const string& portText,
                                     const string& playerName, string& error) {
    disconnect();

    if (!isValidIp(ip)) {
        error = "'" + ip + "' is not a valid IP address (example: 192.168.1.20)";
        return ConnectResult::BadAddress;
    }
    unsigned short port = 0;
    if (!isValidPort(portText, port)) {
        error = "'" + portText + "' is not a valid port (use a number from 1 to 65535)";
        return ConnectResult::BadPort;
    }
    optional<sf::IpAddress> address = sf::IpAddress::resolve(ip);
    if (!address.has_value()) {
        error = "Cannot use the address '" + ip + "'";
        return ConnectResult::BadAddress;
    }

    socket_.setBlocking(true);
    if (socket_.connect(*address, port, sf::seconds(3.f)) != sf::Socket::Status::Done) {
        error = "Could not connect to " + ip + ":" + portText +
                ". Is the server running? Are the address and the port correct?";
        return ConnectResult::Failed;
    }

    sf::SocketSelector selector;
    selector.add(socket_);
    sf::Packet packet;
    string text;
    Message welcome;
    bool gotWelcome = selector.wait(sf::seconds(3.f)) &&
                      socket_.receive(packet) == sf::Socket::Status::Done &&
                      (packet >> text) && parseMessage(text, welcome) &&
                      welcome.type == "WELCOME";
    if (!gotWelcome) {
        socket_.disconnect();
        error = "Connected, but the other side is not a chess server";
        return ConnectResult::Failed;
    }

    socket_.setBlocking(false);
    connected_ = true;
    send(makeMessage("HELLO", playerName));
    return ConnectResult::Ok;
}

bool NetworkClient::send(const Message& message) {
    if (!connected_) {
        return false;
    }
    sf::Packet packet;
    packet << messageToText(message);

    for (int attempt = 0; attempt < 200; attempt++) {
        sf::Socket::Status status = socket_.send(packet);
        if (status == sf::Socket::Status::Done) {
            return true;
        }
        if (status == sf::Socket::Status::Partial || status == sf::Socket::Status::NotReady) {
            sf::sleep(sf::milliseconds(1));
        } else {
            break;
        }
    }
    socket_.disconnect();
    connected_ = false;
    return false;
}

PollResult NetworkClient::poll(Message& message) {
    if (!connected_) {
        return PollResult::Disconnected;
    }
    while (true) {
        sf::Packet packet;
        sf::Socket::Status status = socket_.receive(packet);
        if (status == sf::Socket::Status::NotReady || status == sf::Socket::Status::Partial) {
            return PollResult::NothingYet;
        }
        if (status != sf::Socket::Status::Done) {
            socket_.disconnect();
            connected_ = false;
            return PollResult::Disconnected;
        }
        string text;
        if ((packet >> text) && parseMessage(text, message)) {
            return PollResult::GotMessage;
        }
    }
}

void NetworkClient::disconnect() {
    if (connected_) {
        send(makeMessage("GOODBYE"));
    }
    socket_.disconnect();
    connected_ = false;
}
