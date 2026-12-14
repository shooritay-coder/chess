#include "Logger.hpp"
#include "Server.hpp"

#include <cstdlib>
#include <string>

using namespace std;

static bool readPort(const string& text, unsigned short& port) {
    if (text.empty() || text.size() > 5) {
        return false;
    }
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    long number = strtol(text.c_str(), nullptr, 10);
    if (number < 1024 || number > 65535) {
        return false;
    }
    port = static_cast<unsigned short>(number);
    return true;
}

int main(int argc, char* argv[]) {
    unsigned short port = 53000;
    if (argc > 1 && !readPort(argv[1], port)) {
        logError("Wrong port '" + string(argv[1]) + "'. Use a number from 1024 to 65535.");
        return 1;
    }

    Server server(port);
    if (!server.start()) {
        return 1;
    }
    server.run();
    return 0;
}
