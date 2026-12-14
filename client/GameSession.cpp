#include "GameSession.hpp"

using namespace std;

void GameSession::run() {
    while (gui_.isOpen()) {
        ChessFrontend::UiEvent event = gui_.pollEvent();
        if (event.type != ChessFrontend::UiEventType::None) {
            handleEvent(event);
        }
        if (!gui_.isOpen()) {
            break;
        }
        update();
        gui_.render();
    }
}

int GameSession::toSquare(const ChessFrontend::Square& square) const {
    if (square.row < 0 || square.row > 7 || square.col < 0 || square.col > 7) {
        return -1;
    }
    return square.row * 8 + square.col;
}
