#pragma once
#include "Process.hpp"

#include <memory>
#include <string>
#include <vector>

using namespace std;

const int LEVEL_EASY = 1;
const int LEVEL_MEDIUM = 2;
const int LEVEL_HARD = 3;

class StockfishEngine {
public:
    StockfishEngine();

    static string findExecutable();
    static string getLevelName(int level);

    bool start(const string& exePath, int level, string& error);

    void startSearch(const vector<string>& moveHistory);

    int checkSearch(string& bestMove);

private:
    unique_ptr<Process> process_;
    int level_;

    bool waitForLine(const string& start, int timeoutMs);
};
