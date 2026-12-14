#include "OnlineGameSession.hpp"

#include "../common/ChessGame.hpp"
#include "../common/Types.hpp"

using namespace std;

OnlineGameSession::OnlineGameSession(ChessFrontend& gui, NetworkClient& network)
    : GameSession(gui), network_(network), phase_(Phase::Searching), iAmWhite_(true),
      myTurn_(false), waitingForServer_(false), promotionFrom_(-1), promotionTo_(-1) {
    board_.fill('.');
    gui_.setBoard(board_);
    gui_.setPlayerNames("White", "Black");
    gui_.setTurnText("Searching for an opponent...");
    gui_.setStatusText("Close this window to cancel");
    gui_.setOfferDrawVisible(false);
    gui_.setBoardInputEnabled(false);

    network_.send(makeMessage("FIND_GAME"));
}

OnlineGameSession::~OnlineGameSession() {
    string leaveMessage;
    if (phase_ == Phase::Searching) {
        leaveMessage = "CANCEL_FIND";
    } else if (phase_ == Phase::Playing) {
        leaveMessage = "RESIGN";
    } else {
        return;
    }
    if (!network_.send(makeMessage(leaveMessage))) {
        return;
    }

    for (int i = 0; i < 100; i++) {
        Message message;
        PollResult result = network_.poll(message);
        if (result == PollResult::Disconnected) {
            return;
        }
        if (result == PollResult::GotMessage) {
            if (message.type == "GAME_START") {
                network_.send(makeMessage("RESIGN"));
            } else if (message.type == "SEARCH_CANCELLED" || message.type == "GAME_OVER") {
                return;
            }
        } else {
            sf::sleep(sf::milliseconds(10));
        }
    }
}

void OnlineGameSession::update() {
    Message message;
    while (true) {
        PollResult result = network_.poll(message);
        if (result == PollResult::NothingYet) {
            return;
        }
        if (result == PollResult::Disconnected) {
            if (phase_ != Phase::Over) {
                showGameOver("Connection lost", "The server is not reachable");
            }
            return;
        }
        handleServerMessage(message);
    }
}

void OnlineGameSession::handleServerMessage(const Message& message) {
    if (message.type == "GAME_START") {
        if (phase_ == Phase::Searching) {
            handleGameStart(message);
        }
    } else if (message.type == "STATE") {
        if (phase_ == Phase::Playing) {
            handleState(message);
        }
    } else if (message.type == "MOVE_REJECTED") {
        waitingForServer_ = false;
        promotionFrom_ = -1;
        gui_.setStatusText("Move rejected: " + message.getArg(0));
        updateInput();
    } else if (message.type == "DRAW_OFFERED") {
        if (phase_ == Phase::Playing) {
            gui_.showDrawOfferDialog("Opponent offers a draw.");
        }
    } else if (message.type == "DRAW_DECLINED") {
        if (phase_ == Phase::Playing) {
            gui_.setStatusText("Opponent declined the draw");
        }
    } else if (message.type == "GAME_OVER") {
        if (phase_ == Phase::Playing) {
            handleGameOver(message);
        }
    } else if (message.type == "ERROR") {
        if (phase_ == Phase::Playing) {
            gui_.setStatusText("Server: " + message.getArg(0));
        }
    }
}

void OnlineGameSession::handleGameStart(const Message& message) {
    iAmWhite_ = (message.getArg(0) == "WHITE");
    gui_.setPlayerNames(message.getArg(1), message.getArg(2));
    gui_.hideGameOver();
    gui_.setOfferDrawVisible(true);
    phase_ = Phase::Playing;
    if (iAmWhite_) {
        gui_.setStatusText("You play White");
    } else {
        gui_.setStatusText("You play Black");
    }
}

void OnlineGameSession::handleState(const Message& message) {
    string board = message.getArg(0);
    if (board.size() != 64) {
        return;
    }
    for (int i = 0; i < 64; i++) {
        board_[i] = board[i];
    }
    gui_.setBoard(board_);

    bool whiteToMove = (message.getArg(1) == "W");
    myTurn_ = (whiteToMove == iAmWhite_);
    waitingForServer_ = false;
    promotionFrom_ = -1;

    if (whiteToMove) {
        gui_.setTurnText("White to move");
    } else {
        gui_.setTurnText("Black to move");
    }
    if (message.getArg(2) == "1") {
        gui_.setStatusText("Check");
    } else if (myTurn_) {
        gui_.setStatusText("Your turn");
    } else {
        gui_.setStatusText("Opponent's turn");
    }
    updateInput();
}

void OnlineGameSession::handleGameOver(const Message& message) {
    string winner = message.getArg(0);
    string reason = message.getArg(1);
    showGameOver(resultTitle(winner), resultDetail(winner, reason));
}

void OnlineGameSession::showGameOver(const string& title, const string& detail) {
    phase_ = Phase::Over;
    gui_.setBoardInputEnabled(false);
    gui_.showGameOver(title, detail);
}

void OnlineGameSession::updateInput() {
    gui_.setBoardInputEnabled(phase_ == Phase::Playing && myTurn_ && !waitingForServer_);
}

void OnlineGameSession::handleEvent(const ChessFrontend::UiEvent& event) {
    using Type = ChessFrontend::UiEventType;

    if (event.type == Type::MoveRequested) {
        handleMoveRequest(event);
    } else if (event.type == Type::PromotionSelected) {
        if (promotionFrom_ != -1) {
            int from = promotionFrom_;
            int to = promotionTo_;
            promotionFrom_ = -1;
            sendMove(from, to, event.promotion);
        }
    } else if (event.type == Type::ResignRequested) {
        if (phase_ == Phase::Playing) {
            gui_.showResignConfirmDialog();
        }
    } else if (event.type == Type::ResignConfirmed) {
        if (phase_ == Phase::Playing) {
            network_.send(makeMessage("RESIGN"));
        }
    } else if (event.type == Type::DrawOfferRequested) {
        if (phase_ == Phase::Playing) {
            network_.send(makeMessage("OFFER_DRAW"));
            gui_.setStatusText("Draw offer sent");
        }
    } else if (event.type == Type::DrawAccepted) {
        network_.send(makeMessage("DRAW_ANSWER", "ACCEPT"));
    } else if (event.type == Type::DrawDeclined) {
        network_.send(makeMessage("DRAW_ANSWER", "DECLINE"));
    }
}

void OnlineGameSession::handleMoveRequest(const ChessFrontend::UiEvent& event) {
    if (phase_ != Phase::Playing || !myTurn_ || waitingForServer_) {
        return;
    }
    int from = toSquare(event.from);
    int to = toSquare(event.to);
    if (from == -1 || to == -1) {
        return;
    }

    char piece = board_[from];
    bool whitePawnOnLastRow = (piece == 'P' && getRow(to) == 0);
    bool blackPawnOnLastRow = (piece == 'p' && getRow(to) == 7);
    if (whitePawnOnLastRow || blackPawnOnLastRow) {
        promotionFrom_ = from;
        promotionTo_ = to;
        if (iAmWhite_) {
            gui_.showPromotionDialog("White");
        } else {
            gui_.showPromotionDialog("Black");
        }
        return;
    }
    sendMove(from, to, 0);
}

void OnlineGameSession::sendMove(int from, int to, char promotion) {
    waitingForServer_ = true;
    updateInput();
    gui_.setStatusText("Waiting for the server...");

    string promotionText = "";
    if (promotion != 0) {
        promotionText = string(1, promotion);
    }
    network_.send(makeMessage("MOVE", squareToString(from), squareToString(to), promotionText));
}
