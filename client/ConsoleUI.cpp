#include "ConsoleUI.hpp"

#include <iostream>

using namespace std;

static int askNumber(int max) {
    while (true) {
        cout << "Choice: " << flush;
        string line;
        if (!getline(cin, line)) {
            return 0;
        }
        if (line.size() == 1 && line[0] >= '1' && line[0] < '1' + max) {
            return line[0] - '0';
        }
        cout << "Please type a number from 1 to " << max << ".\n";
    }
}

bool askText(const string& question, const string& defaultValue, string& answer) {
    cout << question;
    if (!defaultValue.empty()) {
        cout << " [" << defaultValue << "]";
    }
    cout << ": " << flush;

    string line;
    if (!getline(cin, line)) {
        return false;
    }
    size_t first = line.find_first_not_of(" \t\r");
    if (first == string::npos) {
        answer = defaultValue;
        return true;
    }
    size_t last = line.find_last_not_of(" \t\r");
    answer = line.substr(first, last - first + 1);
    return true;
}

int askAfterConnectionFailure(const string& errorText) {
    showError(errorText);
    cout << "\nWhat do you want to do?\n"
              << "  1) Try again\n"
              << "  2) Change the IP address\n"
              << "  3) Change the port\n"
              << "  4) Exit\n";
    int choice = askNumber(4);
    if (choice == 0) {
        return CONNECT_EXIT;
    }
    return choice;
}

int askMainMenu(const string& serverText) {
    cout << "\n===== Chess - Main Menu =====\n"
              << "Connected to " << serverText << "\n"
              << "  1) Local Game   (two players, this computer)\n"
              << "  2) Player vs Bot\n"
              << "  3) Online Game  (matchmaking)\n"
              << "  4) Exit\n";
    int choice = askNumber(4);
    if (choice == 0) {
        return MENU_EXIT;
    }
    return choice;
}

int askDifficulty() {
    cout << "\nChoose the difficulty:\n"
              << "  1) Easy\n"
              << "  2) Medium\n"
              << "  3) Hard\n"
              << "  4) Back\n";
    int choice = askNumber(4);
    if (choice == 4) {
        return 0;
    }
    return choice;
}

int askColor() {
    cout << "\nPlay as:\n"
              << "  1) White\n"
              << "  2) Black\n"
              << "  3) Back\n";
    int choice = askNumber(3);
    if (choice == 3) {
        return 0;
    }
    return choice;
}

void showMessage(const string& text) {
    cout << text << endl;
}

void showError(const string& text) {
    cout << "\n[!] " << text << endl;
}
