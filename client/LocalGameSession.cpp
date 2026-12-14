#include "LocalGameSession.hpp"

using namespace std;

LocalGameSession::LocalGameSession(ChessFrontend& gui, const string& whiteName,
                                   const string& blackName)
    : GameSession(gui), whiteName_(whiteName), blackName_(blackName),
      promotionFrom_(-1), promotionTo_(-1) {
    gui_.setPlayerNames(whiteName_, blackName_);
    gui_.hideGameOver();
    gui_.setOfferDrawVisible(true);
    showGame();
}

string LocalGameSession::colorName(Color color) const {
    if (color == Color::White) {
        return "White";
    }
    return "Black";
}

void LocalGameSession::showGame(const string& status) {
    gui_.setBoard(game_.getBoard().toChars());
    gui_.setTurnText(colorName(game_.getTurn()) + " to move");

    if (!status.empty()) {
        gui_.setStatusText(status);
    } else if (game_.isInCheck() && !game_.isGameOver()) {
        gui_.setStatusText("Check");
    } else {
        gui_.setStatusText("");
    }
    gui_.setBoardInputEnabled(humanCanMove());

    if (game_.isGameOver()) {
        const GameResult& result = game_.getResult();
        gui_.setBoardInputEnabled(false);
        gui_.showGameOver(resultTitle(result.winner), resultDetail(result.winner, result.reason));
    }
}

bool LocalGameSession::playMove(int from, int to, char promotion) {
    MoveResult result = game_.tryMove(from, to, promotion);
    if (result == MoveResult::Applied) {
        showGame();
        return true;
    }
    if (result == MoveResult::PromotionRequired) {
        promotionFrom_ = from;
        promotionTo_ = to;
        gui_.showPromotionDialog(colorName(game_.getTurn()));
    } else if (result == MoveResult::Illegal) {
        showGame("Illegal move");
    }
    return false;
}

void LocalGameSession::handleEvent(const ChessFrontend::UiEvent& event) {
    using Type = ChessFrontend::UiEventType;

    if (event.type == Type::MoveRequested) {
        handleMoveRequest(event);
    } else if (event.type == Type::PromotionSelected) {
        if (promotionFrom_ != -1) {
            int from = promotionFrom_;
            int to = promotionTo_;
            promotionFrom_ = -1;
            promotionTo_ = -1;
            playMove(from, to, event.promotion);
        }
    } else if (event.type == Type::ResignRequested) {
        if (!game_.isGameOver()) {
            gui_.showResignConfirmDialog();
        }
    } else if (event.type == Type::ResignConfirmed) {
        game_.resign(getHumanColor());
        showGame();
    } else if (event.type == Type::DrawOfferRequested) {
        if (!game_.isGameOver() && drawOffersAllowed()) {
            Color offerer = getHumanColor();
            string opponentName = whiteName_;
            if (offerer == Color::White) {
                opponentName = blackName_;
            }
            gui_.showDrawOfferDialog(colorName(offerer) + " offers a draw. " +
                                     opponentName + ", do you accept?");
        }
    } else if (event.type == Type::DrawAccepted) {
        game_.agreeDraw();
        showGame();
    } else if (event.type == Type::DrawDeclined) {
        showGame("Draw offer declined");
    }
}

void LocalGameSession::handleMoveRequest(const ChessFrontend::UiEvent& event) {
    if (game_.isGameOver() || !humanCanMove()) {
        return;
    }
    int from = toSquare(event.from);
    int to = toSquare(event.to);
    if (from == -1 || to == -1) {
        return;
    }

    const Piece* piece = game_.getBoard().getPiece(from);
    if (piece == nullptr || piece->getColor() != game_.getTurn()) {
        showGame("Select one of your own pieces");
        return;
    }
    playMove(from, to, 0);
}
