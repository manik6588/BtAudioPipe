#include "win_platform.h"
#include "capture.h"
#include "logger.h"
#include "audio/config.h"

#include <mmdeviceapi.h>
#include <audioclient.h>
#include <algorithm>
#include <vector>
#include <cstring>

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

// ======================================================
// Globals
// ======================================================

static IAudioClient* gAudioClient = nullptr;
static IAudioCaptureClient* gCaptureClient = nullptr;
static UINT32                gBufferFrames = 0;

static ma_resampler          gResampler{};
static bool                  gUseResampler = false;

int CAPTURE_RATE = 0;
int CHANNELS = 0;

inline int16_t floatToInt16(float x)
{
    if (x > 1.0f)  x = 1.0f;
    if (x < -1.0f) x = -1.0f;
    return (int16_t)(x * 32767.0f);
}

inline float softLimit(float x)
{
    const float threshold = 0.95f;
    if (fabsf(x) <= threshold)
        return x;

    float sign = (x > 0.0f) ? 1.0f : -1.0f;
    float excess = fabsf(x) - threshold;
    return sign * (threshold + excess / (1.0f + excess));
}

// ======================================================
// Init / Shutdown
// ======================================================

bool initLoopbackCapture()
{
    LOG_ENTER();

    HRESULT hr = S_OK;
    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDevice* device = nullptr;
    WAVEFORMATEX* mixFormat = nullptr;
    REFERENCE_TIME bufferDuration = 0;
    WAVEFORMATEX* mixFormatLocal = nullptr;


    hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    LOG(LogLevel::LOG_DEBUG, "CoInitializeEx hr=0x" << std::hex << hr);
    if (FAILED(hr)) goto fail;

    hr = CoCreateInstance(
        __uuidof(MMDeviceEnumerator),
        nullptr,
        CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator),
        (void**)&enumerator
    );
    if (FAILED(hr)) goto fail;

    hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
    if (FAILED(hr)) goto fail;

    hr = device->Activate(
        __uuidof(IAudioClient),
        CLSCTX_ALL,
        nullptr,
        (void**)&gAudioClient
    );
    if (FAILED(hr)) goto fail;

    hr = gAudioClient->GetMixFormat(&mixFormat);
    if (FAILED(hr) || !mixFormat) goto fail;

    CAPTURE_RATE = mixFormat->nSamplesPerSec;
    CHANNELS = mixFormat->nChannels;

    LOG(LogLevel::LOG_INFO,
        "Loopback mix format: "
        << CAPTURE_RATE << " Hz, "
        << CHANNELS << " ch, "
        << mixFormat->wBitsPerSample << " bits");

    // --------------------------------------------------
    // Init WASAPI
    // --------------------------------------------------

    bufferDuration = 10 * 10000; // 10 ms

    hr = gAudioClient->Initialize(
        AUDCLNT_SHAREMODE_SHARED,
        AUDCLNT_STREAMFLAGS_LOOPBACK,
        bufferDuration,
        0,
        mixFormat,
        nullptr
    );
    if (FAILED(hr)) goto fail;

    hr = gAudioClient->GetBufferSize(&gBufferFrames);
    if (FAILED(hr)) goto fail;

    hr = gAudioClient->GetService(
        __uuidof(IAudioCaptureClient),
        (void**)&gCaptureClient
    );
    if (FAILED(hr)) goto fail;

    hr = gAudioClient->Start();
    if (FAILED(hr)) goto fail;

    // --------------------------------------------------
    // Init Resampler (if needed)
    // --------------------------------------------------

    if (CAPTURE_RATE != OPUS_RATE) {
        ma_resampler_config cfg = ma_resampler_config_init(
            ma_format_s16,
            CHANNELS,
            CAPTURE_RATE,
            OPUS_RATE,
            ma_resample_algorithm_linear
        );

        if (ma_resampler_init(&cfg, nullptr, &gResampler) != MA_SUCCESS) {
            LOG(LogLevel::LOG_FATAL, "Resampler init failed");
            goto fail;
        }

        gUseResampler = true;

        LOG(LogLevel::LOG_INFO,
            "Resampler initialized: "
            << CAPTURE_RATE << " -> " << OPUS_RATE);
    }

    CoTaskMemFree(mixFormat);
    mixFormat = nullptr;

    if (device) device->Release();
    if (enumerator) enumerator->Release();

    LOG(LogLevel::LOG_INFO, "Loopback capture started");
    LOG_EXIT();
    return true;

fail:
    LOG(LogLevel::LOG_FATAL, "Loopback capture init failed");

    if (mixFormat) CoTaskMemFree(mixFormat);
    if (gCaptureClient) gCaptureClient->Release();
    if (gAudioClient) gAudioClient->Release();
    if (device) device->Release();
    if (enumerator) enumerator->Release();

    CoUninitialize();
    LOG_EXIT();
    return false;
}

void shutdownLoopbackCapture()
{
    LOG_ENTER();

    if (gAudioClient) gAudioClient->Stop();
    if (gCaptureClient) gCaptureClient->Release();
    if (gAudioClient) gAudioClient->Release();

    if (gUseResampler) {
        ma_resampler_uninit(&gResampler, nullptr);
        gUseResampler = false;
    }

    gCaptureClient = nullptr;
    gAudioClient = nullptr;

    CoUninitialize();

    LOG(LogLevel::LOG_INFO, "Loopback capture shutdown");
    LOG_EXIT();
}

// ======================================================
// Capture + Resample
// ======================================================

int captureSystemAudio(int16_t* outPcm, int maxFrames)
{
    LOG_ENTER();

    UINT32 packetFrames = 0;
    DWORD flags = 0;
    BYTE* data = nullptr;

    HRESULT hr = gCaptureClient->GetNextPacketSize(&packetFrames);
    if (FAILED(hr) || packetFrames == 0) {
        LOG_EXIT();
        return 0;
    }

    hr = gCaptureClient->GetBuffer(
        &data,
        &packetFrames,
        &flags,
        nullptr,
        nullptr
    );
    if (FAILED(hr)) {
        LOG_EXIT();
        return -1;
    }

    // Convert float → int16
    static std::vector<int16_t> tempPcm;
    tempPcm.resize(packetFrames * CHANNELS);

    float* in = reinterpret_cast<float*>(data);
    for (UINT32 i = 0; i < packetFrames * CHANNELS; i++) {
        float v = softLimit(in[i]);
        tempPcm[i] = floatToInt16(v);
        //tempPcm[i] = (int16_t)(in[i] * 32767.0f);
    }

    gCaptureClient->ReleaseBuffer(packetFrames);

    // --------------------------------------------------
    // Resample if needed
    // --------------------------------------------------

    int outFrames = packetFrames;

    if (gUseResampler) {
        ma_uint64 inFrames = packetFrames;
        ma_uint64 outCap = maxFrames;

        ma_resampler_process_pcm_frames(
            &gResampler,
            tempPcm.data(),
            &inFrames,
            outPcm,
            &outCap
        );

        outFrames = (int)outCap;
    }
    else {
        outFrames = std::min((int)packetFrames, maxFrames);
        memcpy(outPcm, tempPcm.data(),
            outFrames * CHANNELS * sizeof(int16_t));
    }

    LOG(LogLevel::LOG_TRACE,
        "Captured frames=" << packetFrames
        << " output frames=" << outFrames);

    LOG_EXIT();
    return outFrames;
}
