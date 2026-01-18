#include "encoder.h"
#include "logger.h"
#include "audio/config.h"
#include <opus/opus.h>

static OpusEncoder* encoder = nullptr;

bool initOpusEncoder()
{
    LOG_ENTER();

    int err = 0;
    encoder = opus_encoder_create(
        OPUS_RATE,
        OPUS_CHANNELS,
        OPUS_APPLICATION_AUDIO,
        &err
    );

    LOG(LogLevel::LOG_TRACE, "opus_encoder_create err=" << err);

    if (err != OPUS_OK) {
        LOG(LogLevel::LOG_FATAL, "Opus encoder creation failed");
        return false;
    }

    LOG(LogLevel::LOG_INFO,
        "Opus encoder ready ("
        << CAPTURE_RATE << " Hz, "
        << CHANNELS << " ch)");

    LOG_EXIT();
    return true;
}


void shutdownOpusEncoder()
{
    LOG_ENTER();

    if (encoder) {
        opus_encoder_destroy(encoder);
        encoder = nullptr;
        LOG(LogLevel::LOG_INFO, "Opus encoder destroyed");
    }

    LOG_EXIT();
}

int encodeOpus(const int16_t* pcm, int frames, uint8_t* outBuf, int maxBytes)
{
    LOG_ENTER();

    int bytes = opus_encode(encoder, pcm, frames, outBuf, maxBytes);
    LOG(LogLevel::LOG_TRACE, "opus_encode bytes=" << bytes);

    LOG_EXIT();
    return bytes;
}
