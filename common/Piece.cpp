#include "Piece.hpp"

#include "Board.hpp"

#include <cctype>

using namespace std;

static const int KNIGHT_DIRECTIONS[8][2] = {
    {-2, -1}, {-2, 1}, {-1, -2}, {-1, 2}, {1, -2}, {1, 2}, {2, -1}, {2, 1}};
static const int KING_DIRECTIONS[8][2] = {
    {-1, -1}, {-1, 0}, {-1, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 0}, {1, 1}};
static const int DIAGONAL_DIRECTIONS[4][2] = {
    {-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
static const int STRAIGHT_DIRECTIONS[4][2] = {
    {-1, 0}, {1, 0}, {0, -1}, {0, 1}};

char Piece::getSymbol() const {
    char symbol = getType();
    if (color_ == Color::White) {
        symbol = static_cast<char>(toupper(static_cast<unsigned char>(symbol)));
    }
    return symbol;
}

void Piece::addStepMoves(const Board& board, int from, const int directions[][2],
                         int count, vector<Move>& moves) const {
    for (int i = 0; i < count; i++) {
        int row = getRow(from) + directions[i][0];
        int col = getCol(from) + directions[i][1];
        if (!isOnBoard(row, col)) {
            continue;
        }
        int to = makeSquare(row, col);
        const Piece* target = board.getPiece(to);
        if (target == nullptr || target->getColor() != color_) {
            moves.push_back(Move(from, to));
        }
    }
}

void Piece::addSlideMoves(const Board& board, int from, const int directions[][2],
                          int count, vector<Move>& moves) const {
    for (int i = 0; i < count; i++) {
        int row = getRow(from) + directions[i][0];
        int col = getCol(from) + directions[i][1];
        while (isOnBoard(row, col)) {
            int to = makeSquare(row, col);
            const Piece* target = board.getPiece(to);
            if (target == nullptr) {
                moves.push_back(Move(from, to));
            } else {
                if (target->getColor() != color_) {
                    moves.push_back(Move(from, to));
                }
                break;
            }
            row += directions[i][0];
            col += directions[i][1];
        }
    }
}


static void addPawnMove(int from, int to, bool isLastRow, vector<Move>& moves) {
    if (!isLastRow) {
        moves.push_back(Move(from, to));
        return;
    }
    moves.push_back(Move(from, to, 'Q'));
    moves.push_back(Move(from, to, 'R'));
    moves.push_back(Move(from, to, 'B'));
    moves.push_back(Move(from, to, 'N'));
}

void Pawn::addMoves(const Board& board, int from, vector<Move>& moves) const {
    int direction = -1;
    int startRow = 6;
    int lastRow = 0;
    if (color_ == Color::Black) {
        direction = 1;
        startRow = 1;
        lastRow = 7;
    }
    int row = getRow(from);
    int col = getCol(from);

    int oneAhead = makeSquare(row + direction, col);
    if (isOnBoard(row + direction, col) && board.getPiece(oneAhead) == nullptr) {
        addPawnMove(from, oneAhead, row + direction == lastRow, moves);
        int twoAhead = makeSquare(row + 2 * direction, col);
        if (row == startRow && board.getPiece(twoAhead) == nullptr) {
            moves.push_back(Move(from, twoAhead));
        }
    }

    for (int side = -1; side <= 1; side += 2) {
        if (!isOnBoard(row + direction, col + side)) {
            continue;
        }
        int to = makeSquare(row + direction, col + side);
        const Piece* target = board.getPiece(to);
        bool normalCapture = (target != nullptr && target->getColor() != color_);
        bool enPassant = (target == nullptr && to == board.getEnPassantSquare());
        if (normalCapture || enPassant) {
            addPawnMove(from, to, row + direction == lastRow, moves);
        }
    }
}


void Knight::addMoves(const Board& board, int from, vector<Move>& moves) const {
    addStepMoves(board, from, KNIGHT_DIRECTIONS, 8, moves);
}

void Bishop::addMoves(const Board& board, int from, vector<Move>& moves) const {
    addSlideMoves(board, from, DIAGONAL_DIRECTIONS, 4, moves);
}

void Rook::addMoves(const Board& board, int from, vector<Move>& moves) const {
    addSlideMoves(board, from, STRAIGHT_DIRECTIONS, 4, moves);
}

void Queen::addMoves(const Board& board, int from, vector<Move>& moves) const {
    addSlideMoves(board, from, DIAGONAL_DIRECTIONS, 4, moves);
    addSlideMoves(board, from, STRAIGHT_DIRECTIONS, 4, moves);
}

void King::addMoves(const Board& board, int from, vector<Move>& moves) const {
    addStepMoves(board, from, KING_DIRECTIONS, 8, moves);

    Color enemy = otherColor(color_);
    int row = 7;
    if (color_ == Color::Black) {
        row = 0;
    }
    if (from != makeSquare(row, 4)) {
        return;
    }
    if (board.isSquareAttacked(from, enemy)) {
        return;
    }

    if (board.canCastleKingSide(color_)) {
        const Piece* rook = board.getPiece(makeSquare(row, 7));
        bool rookIsThere = (rook != nullptr && rook->getType() == 'r' && rook->getColor() == color_);
        bool empty = board.getPiece(makeSquare(row, 5)) == nullptr &&
                     board.getPiece(makeSquare(row, 6)) == nullptr;
        bool safe = !board.isSquareAttacked(makeSquare(row, 5), enemy) &&
                    !board.isSquareAttacked(makeSquare(row, 6), enemy);
        if (rookIsThere && empty && safe) {
            moves.push_back(Move(from, makeSquare(row, 6)));
        }
    }

    if (board.canCastleQueenSide(color_)) {
        const Piece* rook = board.getPiece(makeSquare(row, 0));
        bool rookIsThere = (rook != nullptr && rook->getType() == 'r' && rook->getColor() == color_);
        bool empty = board.getPiece(makeSquare(row, 1)) == nullptr &&
                     board.getPiece(makeSquare(row, 2)) == nullptr &&
                     board.getPiece(makeSquare(row, 3)) == nullptr;
        bool safe = !board.isSquareAttacked(makeSquare(row, 2), enemy) &&
                    !board.isSquareAttacked(makeSquare(row, 3), enemy);
        if (rookIsThere && empty && safe) {
            moves.push_back(Move(from, makeSquare(row, 2)));
        }
    }
}

unique_ptr<Piece> createPiece(char type, Color color) {
    switch (tolower(static_cast<unsigned char>(type))) {
        case 'p': return make_unique<Pawn>(color);
        case 'n': return make_unique<Knight>(color);
        case 'b': return make_unique<Bishop>(color);
        case 'r': return make_unique<Rook>(color);
        case 'q': return make_unique<Queen>(color);
        case 'k': return make_unique<King>(color);
    }
    return nullptr;
}
