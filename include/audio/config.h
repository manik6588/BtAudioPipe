#pragma once

// Runtime values (set during WASAPI init)
extern int CAPTURE_RATE;
extern int CHANNELS;

// Opus configuration (fixed)
constexpr int OPUS_RATE = 48000;
constexpr int OPUS_CHANNELS = 2;
constexpr int OPUS_FRAME_SIZE = 480;   // 10 ms @ 48kHz
constexpr int OPUS_SAMPLES_NEEDED =
OPUS_FRAME_SIZE * OPUS_CHANNELS;
