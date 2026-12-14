#pragma once
#include <string>

using namespace std;

enum class Color { White, Black };

Color otherColor(Color color);

inline int getRow(int square) { return square / 8; }
inline int getCol(int square) { return square % 8; }
inline int makeSquare(int row, int col) { return row * 8 + col; }
inline bool isOnBoard(int row, int col) {
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

struct Move {
    int from;
    int to;
    char promotion;

    Move() : from(-1), to(-1), promotion(0) {}
    Move(int f, int t, char p = 0) : from(f), to(t), promotion(p) {}

    bool operator==(const Move& other) const {
        return from == other.from && to == other.to &&
               promotion == other.promotion;
    }
};

string squareToString(int square);
int stringToSquare(const string& text);
string moveToUci(const Move& move);
