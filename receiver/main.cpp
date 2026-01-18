#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <winsock2.h>
#include <windows.h>
#include <opus/opus.h>
#include <iostream>

#include "server.h"
#include "audio/playback.h"
#include "logger.h"

static bool recvAll(SOCKET s, void* data, int size)
{
    LOG_ENTER();
    char* p = static_cast<char*>(data);
    int remaining = size;

    while (remaining > 0) {
        LOG(LogLevel::LOG_TRACE, "recvAll() remaining bytes = " << remaining);
        int r = recv(s, p, remaining, 0);

        if (r <= 0) {
            LOG(LogLevel::LOG_ERROR, "recv() failed or connection closed, ret=" << r);
            LOG_EXIT();
            return false;
        }

        p += r;
        remaining -= r;
    }

    LOG(LogLevel::LOG_DEBUG, "recvAll() success, total bytes=" << size);
    LOG_EXIT();
    return true;
}

static void configureLogLevel(int argc, char** argv)
{
    if (argc < 2) return;

    std::string lvl = argv[1];

    if (lvl == "trace")   setLogLevel(LogLevel::LOG_TRACE);
    else if (lvl == "debug") setLogLevel(LogLevel::LOG_DEBUG);
    else if (lvl == "info")  setLogLevel(LogLevel::LOG_INFO);
    else if (lvl == "warn")  setLogLevel(LogLevel::LOG_WARN);
    else if (lvl == "error") setLogLevel(LogLevel::LOG_ERROR);
    else if (lvl == "off")   setLogLevel(LogLevel::LOG_OFF);
}

int main(int argc, char** argv)
{
    configureLogLevel(argc, argv);
    LOG(LogLevel::LOG_INFO, "Program starting");
    LOG(LogLevel::LOG_INFO, "Receiver starting");

    BtServer server;
    int port = 0;

    LOG(LogLevel::LOG_DEBUG, "Starting Bluetooth server");
    if (!server.start(port)) {
        LOG(LogLevel::LOG_FATAL, "BtServer::start() failed");
        return 1;
    }

    LOG(LogLevel::LOG_INFO, "Listening on RFCOMM port " << port);

    SOCKET client = (SOCKET)server.acceptClient();
    if (client == INVALID_SOCKET) {
        LOG(LogLevel::LOG_ERROR, "acceptClient() failed");
        server.close();
        return 1;
    }

    LOG(LogLevel::LOG_INFO, "Client connected");

    LOG(LogLevel::LOG_DEBUG, "Initializing audio playback");
    if (!initPlayback()) {
        LOG(LogLevel::LOG_FATAL, "initPlayback() failed");
        closesocket(client);
        server.close();
        return 1;
    }

    int opusErr = OPUS_OK;
    LOG(LogLevel::LOG_DEBUG, "Creating Opus decoder (48kHz, stereo)");
    OpusDecoder* decoder =
        opus_decoder_create(48000, 2, &opusErr);

    if (opusErr != OPUS_OK) {
        LOG(LogLevel::LOG_FATAL, "opus_decoder_create() failed err=" << opusErr);
        shutdownPlayback();
        server.close();
        return 1;
    }

    uint16_t packetSize = 0;
    uint8_t opusBuf[4000];
    int16_t pcm[960 * 2];

    LOG(LogLevel::LOG_INFO, "Entering receive/decode loop");

    while (true) {
        if (!recvAll(client, &packetSize, sizeof(packetSize))) {
            LOG(LogLevel::LOG_WARN, "Failed to receive packet size");
            break;
        }

        LOG(LogLevel::LOG_DEBUG, "Incoming Opus packet size=" << packetSize);

        if (packetSize == 0 || packetSize > sizeof(opusBuf)) {
            LOG(LogLevel::LOG_ERROR, "Invalid packet size=" << packetSize);
            break;
        }

        if (!recvAll(client, opusBuf, packetSize)) {
            LOG(LogLevel::LOG_WARN, "Failed to receive Opus payload");
            break;
        }

        int frames = opus_decode(
            decoder,
            opusBuf,
            packetSize,
            pcm,
            960,
            0
        );

        LOG(LogLevel::LOG_TRACE, "opus_decode() frames=" << frames);

        if (frames > 0) {
            submitPCM(pcm, frames);
            LOG(LogLevel::LOG_TRACE, "PCM submitted frames=" << frames);
        }
        else {
            LOG(LogLevel::LOG_WARN, "Opus decode returned " << frames);
        }
    }

    LOG(LogLevel::LOG_INFO, "Client disconnected, cleaning up");

    opus_decoder_destroy(decoder);
    shutdownPlayback();
    closesocket(client);
    server.close();

    LOG(LogLevel::LOG_INFO, "Receiver shutdown complete");
    return 0;
}
