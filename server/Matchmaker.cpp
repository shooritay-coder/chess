#include "Matchmaker.hpp"

using namespace std;

void Matchmaker::addClient(int clientId) {
    for (size_t i = 0; i < waiting_.size(); i++) {
        if (waiting_[i] == clientId) {
            return;
        }
    }
    waiting_.push_back(clientId);
}

bool Matchmaker::removeClient(int clientId) {
    for (size_t i = 0; i < waiting_.size(); i++) {
        if (waiting_[i] == clientId) {
            waiting_.erase(waiting_.begin() + i);
            return true;
        }
    }
    return false;
}

bool Matchmaker::findPair(int& first, int& second) {
    if (waiting_.size() < 2) {
        return false;
    }
    first = waiting_[0];
    second = waiting_[1];
    waiting_.erase(waiting_.begin(), waiting_.begin() + 2);
    return true;
}
