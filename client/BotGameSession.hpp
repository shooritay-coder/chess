#pragma once
#include "LocalGameSession.hpp"
#include "StockfishEngine.hpp"

#include <memory>

using namespace std;

class BotGameSession : public LocalGameSession {
public:
    BotGameSession(ChessFrontend& gui, unique_ptr<StockfishEngine> engine,
                   int level, Color humanColor);

protected:
    void update() override;
    bool humanCanMove() const override;
    Color getHumanColor() const override { return humanColor_; }
    bool drawOffersAllowed() const override { return false; }

private:
    unique_ptr<StockfishEngine> engine_;
    Color humanColor_;
    bool botIsThinking_;
    bool botFailed_;
};
