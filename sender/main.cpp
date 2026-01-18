#include <winsock2.h>
#include <windows.h>
#include <cstdint>
#include <vector>
#include <iostream>

#include "client.h"
#include "audio/capture.h"
#include "audio/encoder.h"
#include "audio/config.h"
#include "logger.h"
#include "discovery.h"

// =====================================================
// Runtime audio params (defined ONCE)
// =====================================================

// PCM accumulator (48 kHz, stereo, int16)
static std::vector<int16_t> pcmAccum;

// =====================================================
// Logging
// =====================================================

static void configureLogLevel(int argc, char** argv)
{
    if (argc < 2) return;

    std::string lvl = argv[1];

    if (lvl == "trace")        setLogLevel(LogLevel::LOG_TRACE);
    else if (lvl == "debug")  setLogLevel(LogLevel::LOG_DEBUG);
    else if (lvl == "info")   setLogLevel(LogLevel::LOG_INFO);
    else if (lvl == "warn")   setLogLevel(LogLevel::LOG_WARN);
    else if (lvl == "error")  setLogLevel(LogLevel::LOG_ERROR);
    else if (lvl == "off")    setLogLevel(LogLevel::LOG_OFF);
}

// =====================================================
// Network helpers
// =====================================================

static bool sendAll(SOCKET sock, const void* data, int size)
{
    const char* ptr = static_cast<const char*>(data);
    int total = 0;

    while (total < size) {
        int sent = send(sock, ptr + total, size - total, 0);
        if (sent <= 0) {
            LOG(LogLevel::LOG_ERROR,
                "send failed, ret=" << sent
                << " WSA=" << WSAGetLastError());
            return false;
        }
        total += sent;
    }
    return true;
}

static bool sendPacket(SOCKET sock, const uint8_t* payload, int payloadSize)
{
    if (payloadSize <= 0 || payloadSize > 65535) {
        LOG(LogLevel::LOG_ERROR,
            "Invalid payload size=" << payloadSize);
        return false;
    }

    uint16_t size = static_cast<uint16_t>(payloadSize);

    if (!sendAll(sock, &size, sizeof(size)))
        return false;

    if (!sendAll(sock, payload, size))
        return false;

    return true;
}

// =====================================================
// Main
// =====================================================

int main(int argc, char** argv)
{
    configureLogLevel(argc, argv);
    LOG(LogLevel::LOG_INFO, "Sender starting");

    BtClient client;

    if (!client.init()) {
        LOG(LogLevel::LOG_FATAL, "BtClient::init failed");
        return 1;
    }

    auto devices = discoverBluetoothDevices();
    if (devices.empty()) {
        LOG(LogLevel::LOG_FATAL, "No Bluetooth devices available");
        return 1;
    }

    LOG(LogLevel::LOG_INFO, "Select receiver device index:");
    int choice = -1;
    std::cin >> choice;

    if (choice < 0 || choice >= (int)devices.size()) {
        LOG(LogLevel::LOG_FATAL, "Invalid device selection");
        return 1;
    }

    client.setRemoteAddress(devices[choice].address);

    if (!client.connectToServer()) {
        LOG(LogLevel::LOG_FATAL, "Bluetooth connection failed");
        client.close();
        return 1;
    }

    LOG(LogLevel::LOG_INFO, "Bluetooth connected");

    // -------------------------------------------------
    // Init audio
    // -------------------------------------------------

    if (!initLoopbackCapture()) {
        LOG(LogLevel::LOG_FATAL, "Loopback capture init failed");
        client.close();
        return 1;
    }

    if (!initOpusEncoder()) {
        LOG(LogLevel::LOG_FATAL, "Opus encoder init failed");
        shutdownLoopbackCapture();
        client.close();
        return 1;
    }

    LOG(LogLevel::LOG_INFO, "Entering capture / encode / send loop");

    // Runtime buffers (NO stack VLAs)
    constexpr int TEMP_FRAMES = 1024;
    std::vector<int16_t> tempPcm(TEMP_FRAMES * OPUS_CHANNELS);
    std::vector<uint8_t> opusBuf(4000);

    pcmAccum.clear();
    pcmAccum.reserve(OPUS_SAMPLES_NEEDED * 4);

    // -------------------------------------------------
    // Main loop
    // -------------------------------------------------

    while (true) {

        int frames = captureSystemAudio(tempPcm.data(), TEMP_FRAMES);

        if (frames < 0) {
            LOG(LogLevel::LOG_ERROR, "Audio capture error");
            break;
        }

        if (frames == 0) {
            Sleep(5);
            continue;
        }

        // Append captured samples
        pcmAccum.insert(
            pcmAccum.end(),
            tempPcm.data(),
            tempPcm.data() + frames * OPUS_CHANNELS
        );

        // Encode fixed Opus frames only
        while ((int)pcmAccum.size() >= OPUS_SAMPLES_NEEDED) {

            int encoded = encodeOpus(
                pcmAccum.data(),
                OPUS_FRAME_SIZE,
                opusBuf.data(),
                (int)opusBuf.size()
            );

            if (encoded < 0) {
                LOG(LogLevel::LOG_ERROR,
                    "Opus encode failed err=" << encoded);
                goto cleanup;
            }

            if (!sendPacket(client.socket(), opusBuf.data(), encoded)) {
                LOG(LogLevel::LOG_ERROR, "Failed to send Opus packet");
                goto cleanup;
            }

            // Remove consumed samples
            pcmAccum.erase(
                pcmAccum.begin(),
                pcmAccum.begin() + OPUS_SAMPLES_NEEDED
            );
        }
    }

cleanup:
    LOG(LogLevel::LOG_INFO, "Sender loop exited, cleaning up");

    shutdownOpusEncoder();
    shutdownLoopbackCapture();
    client.close();

    LOG(LogLevel::LOG_INFO, "Sender shutdown complete");
    return 0;
}
