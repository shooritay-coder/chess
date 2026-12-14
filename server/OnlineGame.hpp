#pragma once
#include "../common/ChessGame.hpp"

using namespace std;

class OnlineGame {
public:
    OnlineGame(int id, int whiteClientId, int blackClientId)
        : id_(id), whiteId_(whiteClientId), blackId_(blackClientId), drawOfferFrom_(-1) {}

    int getId() const { return id_; }
    int getWhiteId() const { return whiteId_; }
    int getBlackId() const { return blackId_; }

    ChessGame& getChess() { return chess_; }

    Color getColorOf(int clientId) const {
        if (clientId == whiteId_) {
            return Color::White;
        }
        return Color::Black;
    }
    int getOpponentOf(int clientId) const {
        if (clientId == whiteId_) {
            return blackId_;
        }
        return whiteId_;
    }

    bool hasDrawOffer() const { return drawOfferFrom_ != -1; }
    int getDrawOfferFrom() const { return drawOfferFrom_; }
    void setDrawOffer(int clientId) { drawOfferFrom_ = clientId; }
    void clearDrawOffer() { drawOfferFrom_ = -1; }

private:
    int id_;
    int whiteId_;
    int blackId_;
    ChessGame chess_;
    int drawOfferFrom_;
};
