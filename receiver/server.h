#pragma once
#include <cstdint>

class BtServer {
public:
    bool start(int& port);
    void* acceptClient();
    void close();

private:
    void* sock = nullptr;
};
