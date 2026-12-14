#include "Logger.hpp"

#include <ctime>
#include <iostream>

using namespace std;

static void printLine(const string& level, const string& text) {
    time_t now = time(nullptr);
    char timeText[20];
    strftime(timeText, sizeof(timeText), "%H:%M:%S", localtime(&now));
    cout << "[" << timeText << "] [" << level << "] " << text << endl;
}

void logInfo(const string& text) { printLine("INFO ", text); }
void logWarn(const string& text) { printLine("WARN ", text); }
void logError(const string& text) { printLine("ERROR", text); }
