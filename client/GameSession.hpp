#pragma once
#include "../ProvidedGUI/ChessFrontend.hpp"

using namespace std;

class GameSession {
public:
    explicit GameSession(ChessFrontend& gui) : gui_(gui) {}
    virtual ~GameSession() {}

    void run();

protected:
    virtual void handleEvent(const ChessFrontend::UiEvent& event) = 0;
    virtual void update() = 0;

    int toSquare(const ChessFrontend::Square& square) const;

    ChessFrontend& gui_;
};
