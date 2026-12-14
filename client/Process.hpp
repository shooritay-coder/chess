#pragma once
#include <string>

using namespace std;

class Process {
public:
    Process();
    ~Process();

    Process(const Process&) = delete;
    Process& operator=(const Process&) = delete;

    bool start(const string& exePath);
    bool writeLine(const string& line);

    bool readLineIfAvailable(string& line);

    bool isClosed() const { return closed_; }

    void stop();

private:
#ifdef _WIN32
    void* processHandle_;
    void* writeHandle_;
    void* readHandle_;
#else
    int pid_;
    int writeFd_;
    int readFd_;
#endif
    bool running_;
    bool closed_;
    string buffer_;

    void readAvailableData();
    bool takeLineFromBuffer(string& line);
};
