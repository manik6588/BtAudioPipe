#pragma once
#include <cstdint>

bool initCapture();
void shutdownCapture();

bool initLoopbackCapture();
void shutdownLoopbackCapture();

/*
  Captures PCM audio.
  Returns number of frames captured or <=0 on failure.
*/
int capturePCM(int16_t* outPcm, int frames);


/*
  Captures system audio.
  Returns frames captured per channel, or <=0 if no data yet.
*/
int captureSystemAudio(int16_t* outPcm, int frames);
