#pragma once
#include "Types.hpp"

#include <memory>
#include <vector>

using namespace std;

class Board;

class Piece {
public:
    explicit Piece(Color color) : color_(color) {}
    virtual ~Piece() {}

    Color getColor() const { return color_; }

    virtual char getType() const = 0;

    virtual void addMoves(const Board& board, int from,
                          vector<Move>& moves) const = 0;

    virtual unique_ptr<Piece> clone() const = 0;

    char getSymbol() const;

protected:
    void addStepMoves(const Board& board, int from, const int directions[][2],
                      int count, vector<Move>& moves) const;
    void addSlideMoves(const Board& board, int from, const int directions[][2],
                       int count, vector<Move>& moves) const;

    Color color_;
};

class Pawn : public Piece {
public:
    explicit Pawn(Color color) : Piece(color) {}
    char getType() const override { return 'p'; }
    void addMoves(const Board& board, int from, vector<Move>& moves) const override;
    unique_ptr<Piece> clone() const override { return make_unique<Pawn>(*this); }
};

class Knight : public Piece {
public:
    explicit Knight(Color color) : Piece(color) {}
    char getType() const override { return 'n'; }
    void addMoves(const Board& board, int from, vector<Move>& moves) const override;
    unique_ptr<Piece> clone() const override { return make_unique<Knight>(*this); }
};

class Bishop : public Piece {
public:
    explicit Bishop(Color color) : Piece(color) {}
    char getType() const override { return 'b'; }
    void addMoves(const Board& board, int from, vector<Move>& moves) const override;
    unique_ptr<Piece> clone() const override { return make_unique<Bishop>(*this); }
};

class Rook : public Piece {
public:
    explicit Rook(Color color) : Piece(color) {}
    char getType() const override { return 'r'; }
    void addMoves(const Board& board, int from, vector<Move>& moves) const override;
    unique_ptr<Piece> clone() const override { return make_unique<Rook>(*this); }
};

class Queen : public Piece {
public:
    explicit Queen(Color color) : Piece(color) {}
    char getType() const override { return 'q'; }
    void addMoves(const Board& board, int from, vector<Move>& moves) const override;
    unique_ptr<Piece> clone() const override { return make_unique<Queen>(*this); }
};

class King : public Piece {
public:
    explicit King(Color color) : Piece(color) {}
    char getType() const override { return 'k'; }
    void addMoves(const Board& board, int from, vector<Move>& moves) const override;
    unique_ptr<Piece> clone() const override { return make_unique<King>(*this); }
};

unique_ptr<Piece> createPiece(char type, Color color);
