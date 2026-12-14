#include "Server.hpp"

#include "Logger.hpp"

#include <cctype>
#include <cstdlib>
#include <ctime>
#include <optional>

using namespace std;

static string cleanName(const string& name, const string& defaultName) {
    string result;
    for (size_t i = 0; i < name.size() && result.size() < 16; i++) {
        char c = name[i];
        if (isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-') {
            result += c;
        }
    }
    if (result.empty()) {
        return defaultName;
    }
    return result;
}

Server::Server(unsigned short port)
    : port_(port), nextClientId_(1), nextGameId_(1) {
    srand(static_cast<unsigned>(time(nullptr)));
}

bool Server::start() {
    if (listener_.listen(port_) != sf::Socket::Status::Done) {
        logError("Cannot listen on port " + to_string(port_) + " (is it already in use?)");
        return false;
    }
    listener_.setBlocking(false);
    selector_.add(listener_);

    logInfo("Chess server started");
    logInfo("Listening on port " + to_string(port_));
    logInfo("Clients on THIS computer connect to:  127.0.0.1 : " + to_string(port_));
    optional<sf::IpAddress> localAddress = sf::IpAddress::getLocalAddress();
    if (localAddress.has_value()) {
        logInfo("Clients on the same network connect to: " + localAddress->toString() +
                " : " + to_string(port_));
    } else {
        logWarn("Could not find the address of this computer in the network");
    }
    return true;
}

void Server::run() {
    while (true) {
        if (!selector_.wait(sf::milliseconds(200))) {
            continue;
        }

        if (selector_.isReady(listener_)) {
            acceptNewClients();
        }

        vector<int> ids;
        for (map<int, unique_ptr<ClientSession>>::iterator it = clients_.begin();
             it != clients_.end(); ++it) {
            ids.push_back(it->first);
        }
        for (size_t i = 0; i < ids.size(); i++) {
            map<int, unique_ptr<ClientSession>>::iterator it = clients_.find(ids[i]);
            if (it != clients_.end() && selector_.isReady(it->second->getSocket())) {
                readMessages(*it->second);
            }
        }

        removeMarkedClients();
    }
}


void Server::acceptNewClients() {
    while (true) {
        unique_ptr<sf::TcpSocket> socket = make_unique<sf::TcpSocket>();
        if (listener_.accept(*socket) != sf::Socket::Status::Done) {
            return;
        }

        string address = "?";
        optional<sf::IpAddress> remote = socket->getRemoteAddress();
        if (remote.has_value()) {
            address = remote->toString();
        }

        int id = nextClientId_;
        nextClientId_++;
        clients_[id] = make_unique<ClientSession>(id, std::move(socket));
        selector_.add(clients_[id]->getSocket());
        logInfo("Client " + clients_[id]->getLabel() + " connected from " + address);

        sendTo(id, makeMessage("WELCOME", clients_[id]->getName()));
    }
}

void Server::readMessages(ClientSession& client) {
    int id = client.getId();
    while (true) {
        Message message;
        ReceiveResult result = client.receive(message);

        if (result == ReceiveResult::NothingYet) {
            return;
        }
        if (result == ReceiveResult::Disconnected) {
            markForRemoval(id, "connection closed");
            return;
        }
        if (result == ReceiveResult::BadMessage) {
            logWarn("Bad message from " + client.getLabel() + " ignored");
            sendError(client, "Bad message");
            continue;
        }

        handleMessage(client, message);
        if (isMarkedForRemoval(id)) {
            return;
        }
    }
}

bool Server::sendTo(int clientId, const Message& message) {
    map<int, unique_ptr<ClientSession>>::iterator it = clients_.find(clientId);
    if (it == clients_.end()) {
        return false;
    }
    if (!it->second->send(message)) {
        markForRemoval(clientId, "could not send data");
        return false;
    }
    return true;
}

void Server::markForRemoval(int clientId, const string& reason) {
    if (!isMarkedForRemoval(clientId)) {
        clientsToRemove_.push_back(clientId);
        removeReasons_.push_back(reason);
    }
}

bool Server::isMarkedForRemoval(int clientId) const {
    for (size_t i = 0; i < clientsToRemove_.size(); i++) {
        if (clientsToRemove_[i] == clientId) {
            return true;
        }
    }
    return false;
}

void Server::removeMarkedClients() {
    while (!clientsToRemove_.empty()) {
        int id = clientsToRemove_.back();
        string reason = removeReasons_.back();
        clientsToRemove_.pop_back();
        removeReasons_.pop_back();
        removeClient(id, reason);
    }
}

void Server::removeClient(int clientId, const string& reason) {
    map<int, unique_ptr<ClientSession>>::iterator it = clients_.find(clientId);
    if (it == clients_.end()) {
        return;
    }
    ClientSession& client = *it->second;
    logInfo("Client " + client.getLabel() + " disconnected (" + reason + ")");

    if (matchmaker_.removeClient(clientId)) {
        logInfo("Client " + client.getLabel() + " removed from the matchmaking list");
    }

    OnlineGame* game = findGameOf(client);
    if (game != nullptr) {
        int opponent = game->getOpponentOf(clientId);
        string winner = "BLACK";
        if (game->getColorOf(opponent) == Color::White) {
            winner = "WHITE";
        }
        logInfo("Game " + to_string(game->getId()) + " stopped because " +
                client.getLabel() + " left");
        endGame(*game, winner, "OPPONENT_DISCONNECTED");
    }

    selector_.remove(client.getSocket());
    clients_.erase(it);
}


void Server::handleMessage(ClientSession& client, const Message& message) {
    if (message.type == "HELLO") {
        handleHello(client, message);
    } else if (message.type == "FIND_GAME") {
        handleFindGame(client);
    } else if (message.type == "CANCEL_FIND") {
        handleCancelFind(client);
    } else if (message.type == "MOVE") {
        handleMove(client, message);
    } else if (message.type == "RESIGN") {
        handleResign(client);
    } else if (message.type == "OFFER_DRAW") {
        handleOfferDraw(client);
    } else if (message.type == "DRAW_ANSWER") {
        handleDrawAnswer(client, message);
    } else if (message.type == "GOODBYE") {
        markForRemoval(client.getId(), "client said goodbye");
    } else {
        logWarn("Unknown message '" + message.type + "' from " + client.getLabel());
        sendError(client, "Unknown message");
    }
}

void Server::handleHello(ClientSession& client, const Message& message) {
    string oldLabel = client.getLabel();
    client.setName(cleanName(message.getArg(0), client.getName()));
    logInfo("Client " + oldLabel + " is now called " + client.getLabel());
    sendTo(client.getId(), makeMessage("WELCOME", client.getName()));
}

void Server::handleFindGame(ClientSession& client) {
    if (client.getState() != ClientState::InMenu) {
        sendError(client, "You are already searching or in a game");
        return;
    }
    client.setState(ClientState::Searching);
    matchmaker_.addClient(client.getId());
    logInfo("Client " + client.getLabel() + " is waiting for a game (" +
            to_string(matchmaker_.getWaitingCount()) + " waiting)");
    sendTo(client.getId(), makeMessage("SEARCHING"));

    int first = 0;
    int second = 0;
    while (matchmaker_.findPair(first, second)) {
        startGame(first, second);
    }
}

void Server::handleCancelFind(ClientSession& client) {
    if (client.getState() != ClientState::Searching || !matchmaker_.removeClient(client.getId())) {
        sendError(client, "You are not searching for a game");
        return;
    }
    client.setState(ClientState::InMenu);
    logInfo("Client " + client.getLabel() + " stopped searching");
    sendTo(client.getId(), makeMessage("SEARCH_CANCELLED"));
}

void Server::handleMove(ClientSession& client, const Message& message) {
    OnlineGame* game = findGameOf(client);
    if (game == nullptr) {
        sendMoveRejected(client, "NOT_IN_GAME");
        return;
    }
    if (game->getChess().isGameOver()) {
        sendMoveRejected(client, "GAME_OVER");
        return;
    }
    if (game->getChess().getTurn() != game->getColorOf(client.getId())) {
        logWarn("Game " + to_string(game->getId()) + ": " + client.getLabel() +
                " tried to move but it is not his turn");
        sendMoveRejected(client, "NOT_YOUR_TURN");
        return;
    }

    int from = stringToSquare(message.getArg(0));
    int to = stringToSquare(message.getArg(1));
    if (from == -1 || to == -1) {
        sendMoveRejected(client, "BAD_SQUARE");
        return;
    }
    char promotion = 0;
    string promotionText = message.getArg(2);
    if (!promotionText.empty()) {
        promotion = static_cast<char>(toupper(static_cast<unsigned char>(promotionText[0])));
        if (promotion != 'Q' && promotion != 'R' && promotion != 'B' && promotion != 'N') {
            sendMoveRejected(client, "BAD_PROMOTION");
            return;
        }
    }

    string moveText = message.getArg(0) + "->" + message.getArg(1);
    string gameText = "Game " + to_string(game->getId()) + ": ";
    MoveResult result = game->getChess().tryMove(from, to, promotion);

    if (result == MoveResult::Applied) {
        logInfo(gameText + client.getLabel() + " played " + moveText + " (accepted)");
        game->clearDrawOffer();
        sendState(*game);
        endGameIfOver(*game);
    } else if (result == MoveResult::PromotionRequired) {
        logInfo(gameText + moveText + " from " + client.getLabel() +
                " rejected (needs a promotion piece)");
        sendMoveRejected(client, "PROMOTION_REQUIRED");
    } else if (result == MoveResult::Illegal) {
        logInfo(gameText + moveText + " from " + client.getLabel() + " rejected (illegal move)");
        sendMoveRejected(client, "ILLEGAL_MOVE");
    } else {
        sendMoveRejected(client, "GAME_OVER");
    }
}

void Server::handleResign(ClientSession& client) {
    OnlineGame* game = findGameOf(client);
    if (game == nullptr || game->getChess().isGameOver()) {
        sendError(client, "You are not in a game");
        return;
    }
    logInfo("Game " + to_string(game->getId()) + ": " + client.getLabel() + " resigned");
    game->getChess().resign(game->getColorOf(client.getId()));
    endGameIfOver(*game);
}

void Server::handleOfferDraw(ClientSession& client) {
    OnlineGame* game = findGameOf(client);
    if (game == nullptr || game->getChess().isGameOver()) {
        sendError(client, "You are not in a game");
        return;
    }
    if (game->hasDrawOffer()) {
        logInfo("Game " + to_string(game->getId()) + ": draw offer from " +
                client.getLabel() + " ignored (an offer is already waiting)");
        sendError(client, "A draw offer is already waiting");
        return;
    }
    game->setDrawOffer(client.getId());
    logInfo("Game " + to_string(game->getId()) + ": " + client.getLabel() + " offered a draw");
    sendTo(game->getOpponentOf(client.getId()), makeMessage("DRAW_OFFERED"));
}

void Server::handleDrawAnswer(ClientSession& client, const Message& message) {
    OnlineGame* game = findGameOf(client);
    if (game == nullptr || game->getChess().isGameOver() || !game->hasDrawOffer() ||
        game->getDrawOfferFrom() == client.getId()) {
        sendError(client, "There is no draw offer for you");
        return;
    }

    int offerer = game->getDrawOfferFrom();
    string answer = message.getArg(0);
    string gameText = "Game " + to_string(game->getId()) + ": ";

    if (answer == "ACCEPT") {
        logInfo(gameText + client.getLabel() + " accepted the draw offer");
        game->clearDrawOffer();
        game->getChess().agreeDraw();
        endGameIfOver(*game);
    } else if (answer == "DECLINE") {
        logInfo(gameText + client.getLabel() + " declined the draw offer");
        game->clearDrawOffer();
        sendTo(offerer, makeMessage("DRAW_DECLINED"));
    } else {
        sendError(client, "DRAW_ANSWER must be ACCEPT or DECLINE");
    }
}


OnlineGame* Server::findGameOf(const ClientSession& client) {
    if (client.getState() != ClientState::InGame) {
        return nullptr;
    }
    map<int, unique_ptr<OnlineGame>>::iterator it = games_.find(client.getGameId());
    if (it == games_.end()) {
        return nullptr;
    }
    return it->second.get();
}

void Server::startGame(int firstClient, int secondClient) {
    int whiteId = firstClient;
    int blackId = secondClient;
    if (rand() % 2 == 0) {
        whiteId = secondClient;
        blackId = firstClient;
    }
    ClientSession& white = *clients_[whiteId];
    ClientSession& black = *clients_[blackId];

    int gameId = nextGameId_;
    nextGameId_++;
    games_[gameId] = make_unique<OnlineGame>(gameId, whiteId, blackId);

    white.setState(ClientState::InGame);
    white.setGameId(gameId);
    black.setState(ClientState::InGame);
    black.setGameId(gameId);

    logInfo("Matched " + white.getLabel() + " with " + black.getLabel());
    logInfo("Game " + to_string(gameId) + " created: white = " + white.getLabel() +
            ", black = " + black.getLabel() + " (" + to_string(games_.size()) +
            " games running)");

    sendTo(whiteId, makeMessage("GAME_START", "WHITE", white.getName(), black.getName()));
    sendTo(blackId, makeMessage("GAME_START", "BLACK", white.getName(), black.getName()));
    sendState(*games_[gameId]);
}

void Server::sendState(OnlineGame& game) {
    array<char, 64> chars = game.getChess().getBoard().toChars();
    string board(chars.begin(), chars.end());
    string turn = "B";
    if (game.getChess().getTurn() == Color::White) {
        turn = "W";
    }
    string check = "0";
    if (game.getChess().isInCheck()) {
        check = "1";
    }
    Message state = makeMessage("STATE", board, turn, check);
    sendTo(game.getWhiteId(), state);
    sendTo(game.getBlackId(), state);
}

void Server::endGameIfOver(OnlineGame& game) {
    if (game.getChess().isGameOver()) {
        GameResult result = game.getChess().getResult();
        endGame(game, result.winner, result.reason);
    }
}

void Server::endGame(OnlineGame& game, const string& winner, const string& reason) {
    int gameId = game.getId();
    int whiteId = game.getWhiteId();
    int blackId = game.getBlackId();

    logInfo("Game " + to_string(gameId) + " finished: " + resultTitle(winner) +
            " (" + resultDetail(winner, reason) + ")");

    Message over = makeMessage("GAME_OVER", winner, reason);
    int players[2] = {whiteId, blackId};
    for (int i = 0; i < 2; i++) {
        map<int, unique_ptr<ClientSession>>::iterator it = clients_.find(players[i]);
        if (it != clients_.end()) {
            it->second->setState(ClientState::InMenu);
            it->second->setGameId(-1);
            sendTo(players[i], over);
        }
    }
    games_.erase(gameId);
}

void Server::sendError(ClientSession& client, const string& text) {
    sendTo(client.getId(), makeMessage("ERROR", text));
}

void Server::sendMoveRejected(ClientSession& client, const string& reason) {
    sendTo(client.getId(), makeMessage("MOVE_REJECTED", reason));
}
