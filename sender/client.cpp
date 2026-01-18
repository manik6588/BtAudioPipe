#include "win_platform.h"
#include "client.h"
#include "logger.h"
#include <ks.h>

BtClient::BtClient()
    : sock(INVALID_SOCKET),
    addr_(nullptr)
{
}

BtClient::~BtClient()
{
    close();
}

bool BtClient::init()
{
    LOG_ENTER();

    WSADATA wsa{};
    int r = WSAStartup(MAKEWORD(2, 2), &wsa);
    LOG(LogLevel::LOG_TRACE, "WSAStartup ret=" << r);

    if (r != 0) {
        LOG(LogLevel::LOG_ERROR, "WSAStartup failed");
        LOG_EXIT();
        return false;
    }

    addr_ = new SOCKADDR_BTH{};
    addr_->addressFamily = AF_BTH;
    addr_->serviceClassId = GUID_NULL;
    addr_->port = 17;

    LOG(LogLevel::LOG_DEBUG, "BtClient initialized");
    LOG_EXIT();
    return true;
}

void BtClient::setRemoteAddress(uint64_t addr)
{
    LOG_ENTER();
    addr_->btAddr = addr;
    LOG(LogLevel::LOG_INFO,
        "Remote Bluetooth address set: 0x"
        << std::hex << addr << std::dec);
    LOG_EXIT();
}

bool BtClient::connectToServer()
{
    LOG_ENTER();

    sock = ::socket(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);
    if (sock == INVALID_SOCKET) {
        LOG(LogLevel::LOG_ERROR, "socket() failed");
        LOG_EXIT();
        return false;
    }

    LOG(LogLevel::LOG_INFO,
        "Connecting to btAddr=0x"
        << std::hex << addr_->btAddr
        << " port=" << std::dec << addr_->port);

    int ret = ::connect(
        sock,
        reinterpret_cast<sockaddr*>(addr_),
        sizeof(SOCKADDR_BTH)
    );

    LOG(LogLevel::LOG_TRACE, "connect ret=" << ret);

    if (ret != 0) {
        LOG(LogLevel::LOG_ERROR,
            "connect failed, WSA=" << WSAGetLastError());
        closesocket(sock);
        sock = INVALID_SOCKET;
        LOG_EXIT();
        return false;
    }

    LOG(LogLevel::LOG_INFO, "RFCOMM connected");
    LOG_EXIT();
    return true;
}

void BtClient::close()
{
    LOG_ENTER();

    if (sock != INVALID_SOCKET) {
        closesocket(sock);
        sock = INVALID_SOCKET;
    }

    if (addr_) {
        delete addr_;
        addr_ = nullptr;
    }

    WSACleanup();
    LOG_EXIT();
}

uintptr_t BtClient::socket() const
{
    return sock;
}
