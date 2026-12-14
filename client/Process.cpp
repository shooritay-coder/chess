#ifdef _WIN32
#include <windows.h>
#else
#include <csignal>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "Process.hpp"

Process::Process() : running_(false), closed_(false) {
#ifdef _WIN32
    processHandle_ = nullptr;
    writeHandle_ = nullptr;
    readHandle_ = nullptr;
#else
    pid_ = -1;
    writeFd_ = -1;
    readFd_ = -1;
#endif
}

Process::~Process() {
    stop();
}

bool Process::takeLineFromBuffer(string& line) {
    size_t end = buffer_.find('\n');
    if (end == string::npos) {
        return false;
    }
    line = buffer_.substr(0, end);
    buffer_.erase(0, end + 1);
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    return true;
}

bool Process::readLineIfAvailable(string& line) {
    if (takeLineFromBuffer(line)) {
        return true;
    }
    readAvailableData();
    return takeLineFromBuffer(line);
}

#ifdef _WIN32

bool Process::start(const string& exePath) {
    SECURITY_ATTRIBUTES security;
    security.nLength = sizeof(security);
    security.lpSecurityDescriptor = nullptr;
    security.bInheritHandle = TRUE;

    HANDLE outRead = nullptr;
    HANDLE outWrite = nullptr;
    HANDLE inRead = nullptr;
    HANDLE inWrite = nullptr;
    if (!CreatePipe(&outRead, &outWrite, &security, 0)) {
        return false;
    }
    if (!CreatePipe(&inRead, &inWrite, &security, 0)) {
        CloseHandle(outRead);
        CloseHandle(outWrite);
        return false;
    }
    SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA startup;
    ZeroMemory(&startup, sizeof(startup));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = inRead;
    startup.hStdOutput = outWrite;
    startup.hStdError = outWrite;

    PROCESS_INFORMATION info;
    ZeroMemory(&info, sizeof(info));
    string command = "\"" + exePath + "\"";
    BOOL ok = CreateProcessA(nullptr, &command[0], nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW, nullptr, nullptr, &startup, &info);

    CloseHandle(inRead);
    CloseHandle(outWrite);

    if (!ok) {
        CloseHandle(outRead);
        CloseHandle(inWrite);
        return false;
    }
    CloseHandle(info.hThread);
    processHandle_ = info.hProcess;
    writeHandle_ = inWrite;
    readHandle_ = outRead;
    running_ = true;
    closed_ = false;
    return true;
}

bool Process::writeLine(const string& line) {
    if (!running_) {
        return false;
    }
    string text = line + "\n";
    DWORD written = 0;
    BOOL ok = WriteFile(writeHandle_, text.c_str(), static_cast<DWORD>(text.size()), &written, nullptr);
    return ok && written == text.size();
}

void Process::readAvailableData() {
    if (!running_ || closed_) {
        return;
    }
    DWORD available = 0;
    if (!PeekNamedPipe(readHandle_, nullptr, 0, nullptr, &available, nullptr)) {
        closed_ = true;
        return;
    }
    if (available == 0) {
        return;
    }
    char data[4096];
    DWORD toRead = available;
    if (toRead > sizeof(data)) {
        toRead = sizeof(data);
    }
    DWORD count = 0;
    if (ReadFile(readHandle_, data, toRead, &count, nullptr) && count > 0) {
        buffer_.append(data, count);
    } else {
        closed_ = true;
    }
}

void Process::stop() {
    if (!running_) {
        return;
    }
    TerminateProcess(processHandle_, 0);
    WaitForSingleObject(processHandle_, 1000);
    CloseHandle(processHandle_);
    CloseHandle(writeHandle_);
    CloseHandle(readHandle_);
    running_ = false;
}

#else

bool Process::start(const string& exePath) {
    int toChild[2];
    int fromChild[2];
    if (pipe(toChild) != 0) {
        return false;
    }
    if (pipe(fromChild) != 0) {
        close(toChild[0]);
        close(toChild[1]);
        return false;
    }
    pid_t pid = fork();
    if (pid < 0) {
        return false;
    }
    if (pid == 0) {
        dup2(toChild[0], STDIN_FILENO);
        dup2(fromChild[1], STDOUT_FILENO);
        close(toChild[0]);
        close(toChild[1]);
        close(fromChild[0]);
        close(fromChild[1]);
        execl(exePath.c_str(), exePath.c_str(), static_cast<char*>(nullptr));
        _exit(127);
    }
    close(toChild[0]);
    close(fromChild[1]);
    pid_ = pid;
    writeFd_ = toChild[1];
    readFd_ = fromChild[0];
    running_ = true;
    closed_ = false;
    return true;
}

bool Process::writeLine(const string& line) {
    if (!running_) {
        return false;
    }
    string text = line + "\n";
    return write(writeFd_, text.c_str(), text.size()) == static_cast<ssize_t>(text.size());
}

void Process::readAvailableData() {
    if (!running_ || closed_) {
        return;
    }
    struct pollfd wait;
    wait.fd = readFd_;
    wait.events = POLLIN;
    wait.revents = 0;
    if (poll(&wait, 1, 0) <= 0) {
        return;
    }
    char data[4096];
    ssize_t count = read(readFd_, data, sizeof(data));
    if (count > 0) {
        buffer_.append(data, static_cast<size_t>(count));
    } else {
        closed_ = true;
    }
}

void Process::stop() {
    if (!running_) {
        return;
    }
    kill(pid_, SIGKILL);
    int status = 0;
    waitpid(pid_, &status, 0);
    close(writeFd_);
    close(readFd_);
    running_ = false;
}

#endif
