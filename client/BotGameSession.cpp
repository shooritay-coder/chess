#include "BotGameSession.hpp"

#include <cctype>

using namespace std;

static string makeName(bool isHuman, int level) {
    if (isHuman) {
        return "You";
    }
    return "Bot (" + StockfishEngine::getLevelName(level) + ")";
}

BotGameSession::BotGameSession(ChessFrontend& gui, unique_ptr<StockfishEngine> engine,
                               int level, Color humanColor)
    : LocalGameSession(gui, makeName(humanColor == Color::White, level),
                       makeName(humanColor == Color::Black, level)),
      engine_(std::move(engine)), humanColor_(humanColor), botIsThinking_(false), botFailed_(false) {
    gui_.setOfferDrawVisible(false);
    showGame();
}

bool BotGameSession::humanCanMove() const {
    return !game_.isGameOver() && game_.getTurn() == humanColor_ && !botIsThinking_;
}

void BotGameSession::update() {
    if (game_.isGameOver() || game_.getTurn() == humanColor_ || botFailed_) {
        return;
    }

    if (!botIsThinking_) {
        botIsThinking_ = true;
        gui_.setBoardInputEnabled(false);
        gui_.setStatusText("Bot is thinking...");
        engine_->startSearch(game_.getMoveHistory());
        return;
    }

    string move;
    int status = engine_->checkSearch(move);
    if (status == 0) {
        return;
    }
    botIsThinking_ = false;

    bool played = false;
    if (status == 1 && move.size() >= 4) {
        int from = stringToSquare(move.substr(0, 2));
        int to = stringToSquare(move.substr(2, 2));
        char promotion = 0;
        if (move.size() >= 5) {
            promotion = static_cast<char>(toupper(static_cast<unsigned char>(move[4])));
        }
        played = playMove(from, to, promotion);
    }
    if (!played) {
        botFailed_ = true;
        showGame("The Bot could not choose a move (engine problem)");
    }
}
