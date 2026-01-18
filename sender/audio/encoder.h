#pragma once
#include <cstdint>

bool initOpusEncoder();
void shutdownOpusEncoder();

/*
  Encodes PCM to Opus.
  Returns encoded byte count or <=0 on error.
*/
int encodeOpus(
    const int16_t* pcm,
    int frames,
    uint8_t* outBuf,
    int maxBytes
);
