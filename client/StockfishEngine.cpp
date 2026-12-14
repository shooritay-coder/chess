#include "StockfishEngine.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <thread>

using namespace std;

StockfishEngine::StockfishEngine() : level_(LEVEL_HARD) {}

string StockfishEngine::getLevelName(int level) {
    if (level == LEVEL_EASY) return "Easy";
    if (level == LEVEL_MEDIUM) return "Medium";
    return "Hard";
}

string StockfishEngine::findExecutable() {
    const char* fromEnvironment = getenv("CHESS_STOCKFISH");
    if (fromEnvironment != nullptr && filesystem::exists(fromEnvironment)) {
        return fromEnvironment;
    }
    const char* places[] = {"stockfish.exe", "stockfish/stockfish.exe",
                            "../stockfish/stockfish.exe", "stockfish", "stockfish/stockfish"};
    for (int i = 0; i < 5; i++) {
        error_code error;
        if (filesystem::is_regular_file(places[i], error)) {
            return filesystem::absolute(places[i]).string();
        }
    }
    return "";
}

bool StockfishEngine::waitForLine(const string& start, int timeoutMs) {
    int waited = 0;
    string line;
    while (waited < timeoutMs) {
        while (process_->readLineIfAvailable(line)) {
            if (line.compare(0, start.size(), start) == 0) {
                return true;
            }
        }
        if (process_->isClosed()) {
            return false;
        }
        this_thread::sleep_for(chrono::milliseconds(10));
        waited += 10;
    }
    return false;
}

bool StockfishEngine::start(const string& exePath, int level, string& error) {
    level_ = level;
    process_ = make_unique<Process>();
    if (!process_->start(exePath)) {
        error = "Could not start " + exePath;
        return false;
    }

    process_->writeLine("uci");
    if (!waitForLine("uciok", 10000)) {
        error = exePath + " is not a UCI chess engine";
        return false;
    }

    int skill = 20;
    if (level == LEVEL_EASY) skill = 0;
    if (level == LEVEL_MEDIUM) skill = 9;
    process_->writeLine("setoption name Skill Level value " + to_string(skill));

    process_->writeLine("isready");
    if (!waitForLine("readyok", 10000)) {
        error = "The chess engine does not answer";
        return false;
    }
    return true;
}

void StockfishEngine::startSearch(const vector<string>& moveHistory) {
    string position = "position startpos";
    if (!moveHistory.empty()) {
        position += " moves";
        for (size_t i = 0; i < moveHistory.size(); i++) {
            position += " " + moveHistory[i];
        }
    }
    process_->writeLine(position);

    if (level_ == LEVEL_EASY) {
        process_->writeLine("go depth 1");
    } else if (level_ == LEVEL_MEDIUM) {
        process_->writeLine("go movetime 150");
    } else {
        process_->writeLine("go movetime 1000");
    }
}

int StockfishEngine::checkSearch(string& bestMove) {
    string line;
    while (process_->readLineIfAvailable(line)) {
        if (line.compare(0, 8, "bestmove") == 0) {
            istringstream input(line);
            string word;
            input >> word >> bestMove;
            if (bestMove.empty() || bestMove == "(none)" || bestMove == "0000") {
                return -1;
            }
            return 1;
        }
    }
    if (process_->isClosed()) {
        return -1;
    }
    return 0;
}
