#pragma once
#include <cstdint>

// Forward declarations (opaque)
struct _SOCKADDR_BTH;

class BtClient {
public:
    BtClient();
    ~BtClient();

    bool init();
    bool connectToServer();
    void close();

    void setRemoteAddress(uint64_t addr);
    uintptr_t socket() const;

private:
    uintptr_t sock;              // SOCKET stored as integer
    _SOCKADDR_BTH* addr_;        // POINTER, not value
};
