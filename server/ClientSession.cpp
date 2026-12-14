#include "ClientSession.hpp"

using namespace std;

ClientSession::ClientSession(int id, unique_ptr<sf::TcpSocket> socket)
    : id_(id), socket_(std::move(socket)), name_("Player" + to_string(id)),
      state_(ClientState::InMenu), gameId_(-1) {
    socket_->setBlocking(false);
}

bool ClientSession::send(const Message& message) {
    sf::Packet packet;
    packet << messageToText(message);

    for (int attempt = 0; attempt < 200; attempt++) {
        sf::Socket::Status status = socket_->send(packet);
        if (status == sf::Socket::Status::Done) {
            return true;
        }
        if (status == sf::Socket::Status::Partial || status == sf::Socket::Status::NotReady) {
            sf::sleep(sf::milliseconds(1));
        } else {
            return false;
        }
    }
    return false;
}

ReceiveResult ClientSession::receive(Message& message) {
    sf::Packet packet;
    sf::Socket::Status status = socket_->receive(packet);

    if (status == sf::Socket::Status::NotReady || status == sf::Socket::Status::Partial) {
        return ReceiveResult::NothingYet;
    }
    if (status != sf::Socket::Status::Done) {
        return ReceiveResult::Disconnected;
    }

    string text;
    if (!(packet >> text)) {
        return ReceiveResult::BadMessage;
    }
    if (!parseMessage(text, message)) {
        return ReceiveResult::BadMessage;
    }
    return ReceiveResult::GotMessage;
}

string ClientSession::getLabel() const {
    return "#" + to_string(id_) + " (" + name_ + ")";
}
