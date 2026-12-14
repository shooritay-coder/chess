#pragma once
#include "GameSession.hpp"
#include "NetworkClient.hpp"

#include <array>
#include <string>

using namespace std;

class OnlineGameSession : public GameSession {
public:
    OnlineGameSession(ChessFrontend& gui, NetworkClient& network);
    ~OnlineGameSession() override;

protected:
    void handleEvent(const ChessFrontend::UiEvent& event) override;
    void update() override;

private:
    enum class Phase { Searching, Playing, Over };

    NetworkClient& network_;
    Phase phase_;
    bool iAmWhite_;
    bool myTurn_;
    bool waitingForServer_;
    array<char, 64> board_;
    int promotionFrom_;
    int promotionTo_;

    void handleServerMessage(const Message& message);
    void handleGameStart(const Message& message);
    void handleState(const Message& message);
    void handleGameOver(const Message& message);
    void handleMoveRequest(const ChessFrontend::UiEvent& event);
    void sendMove(int from, int to, char promotion);
    void updateInput();
    void showGameOver(const string& title, const string& detail);
};
