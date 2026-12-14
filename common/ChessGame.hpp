#pragma once
#include "Board.hpp"
#include "Types.hpp"

#include <string>
#include <vector>

using namespace std;

struct GameResult {
    string winner;
    string reason;
};

string resultTitle(const string& winner);
string resultDetail(const string& winner, const string& reason);

enum class MoveResult { Applied, Illegal, PromotionRequired, GameOver };

class ChessGame {
public:
    ChessGame();

    const Board& getBoard() const { return board_; }
    Color getTurn() const { return board_.getTurn(); }
    bool isInCheck() const { return board_.isInCheck(board_.getTurn()); }
    bool isGameOver() const { return gameOver_; }
    const GameResult& getResult() const { return result_; }
    const vector<string>& getMoveHistory() const { return history_; }

    bool needsPromotion(int from, int to) const;

    MoveResult tryMove(int from, int to, char promotion = 0);

    void resign(Color loser);
    void agreeDraw();

private:
    Board board_;
    vector<string> history_;
    bool gameOver_;
    GameResult result_;

    void checkForGameEnd();
    bool hasInsufficientMaterial() const;
};
