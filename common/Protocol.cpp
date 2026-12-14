#include "Protocol.hpp"

#include <sstream>

using namespace std;

Message makeMessage(const string& type, const string& arg1,
                    const string& arg2, const string& arg3) {
    Message message;
    message.type = type;
    if (!arg1.empty()) message.args.push_back(arg1);
    if (!arg2.empty()) message.args.push_back(arg2);
    if (!arg3.empty()) message.args.push_back(arg3);
    return message;
}

string messageToText(const Message& message) {
    string text = message.type;
    for (size_t i = 0; i < message.args.size(); i++) {
        text += " " + message.args[i];
    }
    return text;
}

bool parseMessage(const string& text, Message& message) {
    istringstream input(text);
    string word;
    if (!(input >> word)) {
        return false;
    }
    message.type = word;
    message.args.clear();
    while (input >> word) {
        message.args.push_back(word);
    }
    return true;
}
