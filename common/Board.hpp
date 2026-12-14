#pragma once
#include "Piece.hpp"
#include "Types.hpp"

#include <array>
#include <memory>
#include <string>
#include <vector>

using namespace std;

class Board {
public:
    Board();
    Board(const Board& other);
    Board& operator=(const Board& other);

    static Board fromFen(const string& fen);

    const Piece* getPiece(int square) const { return squares_[square].get(); }

    Color getTurn() const { return turn_; }
    int getEnPassantSquare() const { return enPassantSquare_; }
    int getHalfmoveClock() const { return halfmoveClock_; }
    bool canCastleKingSide(Color color) const;
    bool canCastleQueenSide(Color color) const;

    int findKing(Color color) const;
    bool isSquareAttacked(int square, Color byColor) const;
    bool isInCheck(Color color) const;

    void applyMove(const Move& move);

    vector<Move> getLegalMoves() const;

    array<char, 64> toChars() const;

private:
    array<unique_ptr<Piece>, 64> squares_;
    Color turn_;
    bool whiteKingSide_, whiteQueenSide_, blackKingSide_, blackQueenSide_;
    int enPassantSquare_;
    int halfmoveClock_;

    void copyFrom(const Board& other);
    void clearAll();
    void removeRookRights(int square);
    bool hasPiece(int row, int col, char type, Color color) const;
};
