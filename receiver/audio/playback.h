#pragma once
#include <cstdint>

bool initPlayback();
void submitPCM(const int16_t* pcm, int frames);
void shutdownPlayback();
