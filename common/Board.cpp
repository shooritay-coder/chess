#include "Board.hpp"

#include <cctype>
#include <cstdlib>
#include <sstream>

using namespace std;

Board::Board() {
    clearAll();
    const char backRow[9] = "rnbqkbnr";
    for (int col = 0; col < 8; col++) {
        squares_[makeSquare(0, col)] = createPiece(backRow[col], Color::Black);
        squares_[makeSquare(1, col)] = createPiece('p', Color::Black);
        squares_[makeSquare(6, col)] = createPiece('p', Color::White);
        squares_[makeSquare(7, col)] = createPiece(backRow[col], Color::White);
    }
    whiteKingSide_ = whiteQueenSide_ = blackKingSide_ = blackQueenSide_ = true;
}

Board::Board(const Board& other) {
    copyFrom(other);
}

Board& Board::operator=(const Board& other) {
    if (this != &other) {
        copyFrom(other);
    }
    return *this;
}

void Board::copyFrom(const Board& other) {
    for (int i = 0; i < 64; i++) {
        if (other.squares_[i] != nullptr) {
            squares_[i] = other.squares_[i]->clone();
        } else {
            squares_[i].reset();
        }
    }
    turn_ = other.turn_;
    whiteKingSide_ = other.whiteKingSide_;
    whiteQueenSide_ = other.whiteQueenSide_;
    blackKingSide_ = other.blackKingSide_;
    blackQueenSide_ = other.blackQueenSide_;
    enPassantSquare_ = other.enPassantSquare_;
    halfmoveClock_ = other.halfmoveClock_;
}

void Board::clearAll() {
    for (int i = 0; i < 64; i++) {
        squares_[i].reset();
    }
    turn_ = Color::White;
    whiteKingSide_ = whiteQueenSide_ = blackKingSide_ = blackQueenSide_ = false;
    enPassantSquare_ = -1;
    halfmoveClock_ = 0;
}

Board Board::fromFen(const string& fen) {
    Board board;
    board.clearAll();

    istringstream input(fen);
    string placement, side, rights, enPassant;
    input >> placement >> side >> rights >> enPassant;
    int halfmove = 0;
    if (input >> halfmove) {
        board.halfmoveClock_ = halfmove;
    }

    int row = 0;
    int col = 0;
    for (size_t i = 0; i < placement.size(); i++) {
        char c = placement[i];
        if (c == '/') {
            row++;
            col = 0;
        } else if (isdigit(static_cast<unsigned char>(c))) {
            col += c - '0';
        } else if (isOnBoard(row, col)) {
            Color color = Color::Black;
            if (isupper(static_cast<unsigned char>(c))) {
                color = Color::White;
            }
            board.squares_[makeSquare(row, col)] = createPiece(c, color);
            col++;
        }
    }

    if (side == "b") {
        board.turn_ = Color::Black;
    }
    for (size_t i = 0; i < rights.size(); i++) {
        if (rights[i] == 'K') board.whiteKingSide_ = true;
        if (rights[i] == 'Q') board.whiteQueenSide_ = true;
        if (rights[i] == 'k') board.blackKingSide_ = true;
        if (rights[i] == 'q') board.blackQueenSide_ = true;
    }
    if (enPassant != "-") {
        board.enPassantSquare_ = stringToSquare(enPassant);
    }
    return board;
}

bool Board::canCastleKingSide(Color color) const {
    if (color == Color::White) {
        return whiteKingSide_;
    }
    return blackKingSide_;
}

bool Board::canCastleQueenSide(Color color) const {
    if (color == Color::White) {
        return whiteQueenSide_;
    }
    return blackQueenSide_;
}

int Board::findKing(Color color) const {
    for (int i = 0; i < 64; i++) {
        if (squares_[i] != nullptr && squares_[i]->getType() == 'k' &&
            squares_[i]->getColor() == color) {
            return i;
        }
    }
    return -1;
}

bool Board::hasPiece(int row, int col, char type, Color color) const {
    if (!isOnBoard(row, col)) {
        return false;
    }
    const Piece* piece = squares_[makeSquare(row, col)].get();
    return piece != nullptr && piece->getType() == type && piece->getColor() == color;
}

bool Board::isSquareAttacked(int square, Color byColor) const {
    int row = getRow(square);
    int col = getCol(square);

    int pawnRow = row + 1;
    if (byColor == Color::Black) {
        pawnRow = row - 1;
    }
    if (hasPiece(pawnRow, col - 1, 'p', byColor) || hasPiece(pawnRow, col + 1, 'p', byColor)) {
        return true;
    }

    const int knightSteps[8][2] = {{-2, -1}, {-2, 1}, {-1, -2}, {-1, 2}, {1, -2}, {1, 2}, {2, -1}, {2, 1}};
    const int kingSteps[8][2] = {{-1, -1}, {-1, 0}, {-1, 1}, {0, -1}, {0, 1}, {1, -1}, {1, 0}, {1, 1}};
    for (int i = 0; i < 8; i++) {
        if (hasPiece(row + knightSteps[i][0], col + knightSteps[i][1], 'n', byColor)) {
            return true;
        }
        if (hasPiece(row + kingSteps[i][0], col + kingSteps[i][1], 'k', byColor)) {
            return true;
        }
    }

    const int slideSteps[8][2] = {{-1, -1}, {-1, 1}, {1, -1}, {1, 1}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (int d = 0; d < 8; d++) {
        char sliderType = 'b';
        if (d >= 4) {
            sliderType = 'r';
        }
        int r = row + slideSteps[d][0];
        int c = col + slideSteps[d][1];
        while (isOnBoard(r, c)) {
            const Piece* piece = squares_[makeSquare(r, c)].get();
            if (piece != nullptr) {
                if (piece->getColor() == byColor &&
                    (piece->getType() == sliderType || piece->getType() == 'q')) {
                    return true;
                }
                break;
            }
            r += slideSteps[d][0];
            c += slideSteps[d][1];
        }
    }
    return false;
}

bool Board::isInCheck(Color color) const {
    int king = findKing(color);
    if (king == -1) {
        return false;
    }
    return isSquareAttacked(king, otherColor(color));
}

void Board::removeRookRights(int square) {
    if (square == makeSquare(7, 0)) whiteQueenSide_ = false;
    if (square == makeSquare(7, 7)) whiteKingSide_ = false;
    if (square == makeSquare(0, 0)) blackQueenSide_ = false;
    if (square == makeSquare(0, 7)) blackKingSide_ = false;
}

void Board::applyMove(const Move& move) {
    char type = squares_[move.from]->getType();
    Color color = squares_[move.from]->getColor();
    bool isCapture = (squares_[move.to] != nullptr);
    int oldEnPassant = enPassantSquare_;
    enPassantSquare_ = -1;

    if (type == 'p' && move.to == oldEnPassant && getCol(move.from) != getCol(move.to)) {
        squares_[makeSquare(getRow(move.from), getCol(move.to))].reset();
        isCapture = true;
    }

    if (type == 'k' && abs(getCol(move.to) - getCol(move.from)) == 2) {
        int row = getRow(move.from);
        if (getCol(move.to) == 6) {
            squares_[makeSquare(row, 5)] = std::move(squares_[makeSquare(row, 7)]);
        } else {
            squares_[makeSquare(row, 3)] = std::move(squares_[makeSquare(row, 0)]);
        }
    }

    if (type == 'k') {
        if (color == Color::White) {
            whiteKingSide_ = whiteQueenSide_ = false;
        } else {
            blackKingSide_ = blackQueenSide_ = false;
        }
    }
    removeRookRights(move.from);
    removeRookRights(move.to);

    if (type == 'p' && abs(getRow(move.to) - getRow(move.from)) == 2) {
        enPassantSquare_ = makeSquare((getRow(move.from) + getRow(move.to)) / 2, getCol(move.from));
    }

    if (type == 'p' && move.promotion != 0) {
        squares_[move.to] = createPiece(move.promotion, color);
        squares_[move.from].reset();
    } else {
        squares_[move.to] = std::move(squares_[move.from]);
        squares_[move.from].reset();
    }

    if (type == 'p' || isCapture) {
        halfmoveClock_ = 0;
    } else {
        halfmoveClock_++;
    }
    turn_ = otherColor(turn_);
}

vector<Move> Board::getLegalMoves() const {
    vector<Move> legalMoves;
    for (int square = 0; square < 64; square++) {
        const Piece* piece = squares_[square].get();
        if (piece == nullptr || piece->getColor() != turn_) {
            continue;
        }
        vector<Move> candidates;
        piece->addMoves(*this, square, candidates);
        for (size_t i = 0; i < candidates.size(); i++) {
            Board copy(*this);
            copy.applyMove(candidates[i]);
            if (!copy.isInCheck(turn_)) {
                legalMoves.push_back(candidates[i]);
            }
        }
    }
    return legalMoves;
}

array<char, 64> Board::toChars() const {
    array<char, 64> chars;
    for (int i = 0; i < 64; i++) {
        if (squares_[i] == nullptr) {
            chars[i] = '.';
        } else {
            chars[i] = squares_[i]->getSymbol();
        }
    }
    return chars;
}
