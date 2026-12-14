#pragma once
#include <vector>

using namespace std;

class Matchmaker {
public:
    void addClient(int clientId);
    bool removeClient(int clientId);
    int getWaitingCount() const { return static_cast<int>(waiting_.size()); }

    bool findPair(int& first, int& second);

private:
    vector<int> waiting_;
};
