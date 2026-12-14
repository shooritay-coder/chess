#include "ChessGame.hpp"

using namespace std;

string resultTitle(const string& winner) {
    if (winner == "WHITE") return "White wins!";
    if (winner == "BLACK") return "Black wins!";
    return "Draw";
}

string resultDetail(const string& winner, const string& reason) {
    if (reason == "CHECKMATE") return "Checkmate";
    if (reason == "STALEMATE") return "Stalemate";
    if (reason == "DRAW_AGREED") return "Draw agreed";
    if (reason == "INSUFFICIENT_MATERIAL") return "Insufficient material";
    if (reason == "FIFTY_MOVE_RULE") return "Fifty-move rule";
    if (reason == "OPPONENT_DISCONNECTED") return "Opponent disconnected";
    if (reason == "RESIGNATION") {
        if (winner == "WHITE") return "Black resigned";
        return "White resigned";
    }
    return "Game ended";
}

ChessGame::ChessGame() : gameOver_(false) {}

bool ChessGame::needsPromotion(int from, int to) const {
    vector<Move> moves = board_.getLegalMoves();
    for (size_t i = 0; i < moves.size(); i++) {
        if (moves[i].from == from && moves[i].to == to && moves[i].promotion != 0) {
            return true;
        }
    }
    return false;
}

MoveResult ChessGame::tryMove(int from, int to, char promotion) {
    if (gameOver_) {
        return MoveResult::GameOver;
    }
    if (from < 0 || from > 63 || to < 0 || to > 63) {
        return MoveResult::Illegal;
    }

    if (needsPromotion(from, to)) {
        if (promotion == 0) {
            return MoveResult::PromotionRequired;
        }
    } else {
        promotion = 0;
    }

    Move move(from, to, promotion);
    vector<Move> moves = board_.getLegalMoves();
    bool found = false;
    for (size_t i = 0; i < moves.size(); i++) {
        if (moves[i] == move) {
            found = true;
        }
    }
    if (!found) {
        return MoveResult::Illegal;
    }

    board_.applyMove(move);
    history_.push_back(moveToUci(move));
    checkForGameEnd();
    return MoveResult::Applied;
}

void ChessGame::resign(Color loser) {
    if (gameOver_) {
        return;
    }
    gameOver_ = true;
    result_.winner = (loser == Color::White) ? "BLACK" : "WHITE";
    result_.reason = "RESIGNATION";
}

void ChessGame::agreeDraw() {
    if (gameOver_) {
        return;
    }
    gameOver_ = true;
    result_.winner = "DRAW";
    result_.reason = "DRAW_AGREED";
}

void ChessGame::checkForGameEnd() {
    if (board_.getLegalMoves().empty()) {
        gameOver_ = true;
        if (isInCheck()) {
            result_.winner = (getTurn() == Color::White) ? "BLACK" : "WHITE";
            result_.reason = "CHECKMATE";
        } else {
            result_.winner = "DRAW";
            result_.reason = "STALEMATE";
        }
    } else if (hasInsufficientMaterial()) {
        gameOver_ = true;
        result_.winner = "DRAW";
        result_.reason = "INSUFFICIENT_MATERIAL";
    } else if (board_.getHalfmoveClock() >= 100) {
        gameOver_ = true;
        result_.winner = "DRAW";
        result_.reason = "FIFTY_MOVE_RULE";
    }
}

bool ChessGame::hasInsufficientMaterial() const {
    int minorPieces = 0;
    for (int square = 0; square < 64; square++) {
        const Piece* piece = board_.getPiece(square);
        if (piece == nullptr || piece->getType() == 'k') {
            continue;
        }
        if (piece->getType() == 'n' || piece->getType() == 'b') {
            minorPieces++;
        } else {
            return false;
        }
    }
    return minorPieces <= 1;
}
