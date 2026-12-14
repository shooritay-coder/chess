#pragma once
#include <string>
#include <vector>

using namespace std;

struct Message {
    string type;
    vector<string> args;

    string getArg(size_t i) const {
        if (i < args.size()) {
            return args[i];
        }
        return "";
    }
};

Message makeMessage(const string& type, const string& arg1 = "",
                    const string& arg2 = "", const string& arg3 = "");

string messageToText(const Message& message);

bool parseMessage(const string& text, Message& message);
