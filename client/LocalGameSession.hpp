#pragma once
#include "../common/ChessGame.hpp"
#include "GameSession.hpp"

#include <string>

using namespace std;

class LocalGameSession : public GameSession {
public:
    LocalGameSession(ChessFrontend& gui, const string& whiteName,
                     const string& blackName);

protected:
    void handleEvent(const ChessFrontend::UiEvent& event) override;
    void update() override {}

    virtual bool humanCanMove() const { return !game_.isGameOver(); }
    virtual Color getHumanColor() const { return game_.getTurn(); }
    virtual bool drawOffersAllowed() const { return true; }

    void showGame(const string& status = "");
    bool playMove(int from, int to, char promotion);

    ChessGame game_;
    string whiteName_;
    string blackName_;

private:
    int promotionFrom_;
    int promotionTo_;

    void handleMoveRequest(const ChessFrontend::UiEvent& event);
    string colorName(Color color) const;
};
