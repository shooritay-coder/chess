#include "Types.hpp"

#include <cctype>

using namespace std;

Color otherColor(Color color) {
    if (color == Color::White) {
        return Color::Black;
    }
    return Color::White;
}

string squareToString(int square) {
    string text;
    text += static_cast<char>('a' + getCol(square));
    text += static_cast<char>('8' - getRow(square));
    return text;
}

int stringToSquare(const string& text) {
    if (text.size() != 2) {
        return -1;
    }
    char file = static_cast<char>(tolower(static_cast<unsigned char>(text[0])));
    char rank = text[1];
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') {
        return -1;
    }
    return makeSquare('8' - rank, file - 'a');
}

string moveToUci(const Move& move) {
    string text = squareToString(move.from) + squareToString(move.to);
    if (move.promotion != 0) {
        text += static_cast<char>(tolower(static_cast<unsigned char>(move.promotion)));
    }
    return text;
}
