// Checks the move generator against well-known "perft" node counts.
#include "../common/Board.hpp"
#include <iostream>

using namespace std;

unsigned long long perft(const Board& board, int depth) {
    if (depth == 0) {
        return 1;
    }
    unsigned long long total = 0;
    vector<Move> moves = board.getLegalMoves();
    for (size_t i = 0; i < moves.size(); i++) {
        Board next(board);
        next.applyMove(moves[i]);
        total += perft(next, depth - 1);
    }
    return total;
}

int main() {
    struct Test { const char* name; const char* fen; int depth; unsigned long long expected; };
    Test tests[] = {
        {"start position depth 4", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281},
        {"kiwipete depth 3", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862},
        {"en passant position depth 5", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624},
        {"promotion position depth 4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4, 422333},
        {"position 5 depth 3", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3, 62379},
    };
    int failed = 0;
    for (int i = 0; i < 5; i++) {
        unsigned long long got = perft(Board::fromFen(tests[i].fen), tests[i].depth);
        bool ok = (got == tests[i].expected);
        cout << (ok ? "PASS " : "FAIL ") << tests[i].name << ": got " << got
                  << ", expected " << tests[i].expected << "\n";
        if (!ok) failed++;
    }
    return failed;
}
