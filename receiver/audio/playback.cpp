#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "audio/playback.h"
#include <atomic>
#include <cstring>

static ma_device gDevice;

// simple ring buffer (enough for Opus)
static constexpr int SAMPLE_RATE = 48000;
static constexpr int CHANNELS = 2;
static constexpr int BUFFER_FRAMES = SAMPLE_RATE; // ~1 second

static int16_t buffer[BUFFER_FRAMES * CHANNELS];
static std::atomic<int> writePos{ 0 };
static std::atomic<int> readPos{ 0 };
static std::atomic<bool> running{ false };

static void audioCallback(ma_device*,
    void* output,
    const void*,
    ma_uint32 frameCount)
{
    int16_t* out = (int16_t*)output;

    for (ma_uint32 i = 0; i < frameCount * CHANNELS; ++i) {
        if (readPos == writePos) {
            out[i] = 0; // underrun ? silence
        }
        else {
            out[i] = buffer[readPos % (BUFFER_FRAMES * CHANNELS)];
            readPos++;
        }
    }
}

bool initPlayback()
{
    ma_device_config cfg =
        ma_device_config_init(ma_device_type_playback);

    cfg.playback.format = ma_format_s16;
    cfg.playback.channels = CHANNELS;
    cfg.sampleRate = SAMPLE_RATE;
    cfg.dataCallback = audioCallback;

    if (ma_device_init(nullptr, &cfg, &gDevice) != MA_SUCCESS)
        return false;

    if (ma_device_start(&gDevice) != MA_SUCCESS)
        return false;

    running = true;
    return true;
}

void submitPCM(const int16_t* pcm, int frames)
{
    if (!running) return;

    int samples = frames * CHANNELS;
    for (int i = 0; i < samples; ++i) {
        buffer[writePos % (BUFFER_FRAMES * CHANNELS)] = pcm[i];
        writePos++;
    }
}

void shutdownPlayback()
{
    if (!running) return;
    running = false;
    ma_device_uninit(&gDevice);
}
