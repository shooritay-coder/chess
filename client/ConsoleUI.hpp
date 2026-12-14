#pragma once
#include <string>

using namespace std;

const int CONNECT_RETRY = 1;
const int CONNECT_CHANGE_IP = 2;
const int CONNECT_CHANGE_PORT = 3;
const int CONNECT_EXIT = 4;

const int MENU_LOCAL = 1;
const int MENU_BOT = 2;
const int MENU_ONLINE = 3;
const int MENU_EXIT = 4;

bool askText(const string& question, const string& defaultValue, string& answer);

int askAfterConnectionFailure(const string& errorText);
int askMainMenu(const string& serverText);
int askDifficulty();
int askColor();

void showMessage(const string& text);
void showError(const string& text);
