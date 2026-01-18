#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2bth.h>
#include <windows.h>

#include "server.h"

bool BtServer::start(int& port)
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);

    SOCKADDR_BTH a{};
    a.addressFamily = AF_BTH;
    a.port = 17;

    bind(s, (SOCKADDR*)&a, sizeof(a));
    listen(s, 1);

    int len = sizeof(a);
    getsockname(s, (SOCKADDR*)&a, &len);
    port = a.port;

    sock = (void*)s;
    return true;
}

void* BtServer::acceptClient()
{
    return (void*)accept((SOCKET)sock, nullptr, nullptr);
}

void BtServer::close()
{
    closesocket((SOCKET)sock);
    WSACleanup();
}
