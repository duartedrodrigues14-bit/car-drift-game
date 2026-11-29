#include "EngineAudio.h"
#include <cmath>
#include <algorithm>

static constexpr double PI_AUDIO = 3.14159265358979323846;

EngineAudio::EngineAudio() {}
EngineAudio::~EngineAudio() { stop(); }

bool EngineAudio::start() {
    SDL_AudioSpec want{};
    want.freq = 44100;
    want.format = AUDIO_F32SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = &EngineAudio::callback;
    want.userdata = this;
    SDL_AudioSpec have{};
    device = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!device) return false;
    SDL_PauseAudioDevice(device, 0);
    return true;
}

void EngineAudio::stop() {
    if (device) {
        SDL_PauseAudioDevice(device, 1);
        SDL_CloseAudioDevice(device);
        device = 0;
    }
}

void EngineAudio::setRPM(float value) {
    rpm.store(std::max(700.0f, std::min(8000.0f, value)));
}
void EngineAudio::setLoad(float value) {
    load.store(std::max(0.0f, std::min(1.0f, value)));
}

void EngineAudio::callback(void* userdata, Uint8* stream, int len) {
    EngineAudio* self = static_cast<EngineAudio*>(userdata);
    const int count = len / static_cast<int>(sizeof(float));
    self->render(reinterpret_cast<float*>(stream), count);
}

void EngineAudio::render(float* out, int samples) {
    const float r = rpm.load();
    const float throttle = load.load();
    const double fundamental = (double(r) / 60.0) * 2.0 / 2.0; // four-stroke inline-four firing rhythm
    const double step = 2.0 * PI_AUDIO * fundamental / 44100.0;
    const float mix = 0.20f + throttle * 0.18f;
    for (int i = 0; i < samples; ++i) {
        phase += step;
        if (phase > 2.0 * PI_AUDIO) phase -= 2.0 * PI_AUDIO;
        const float pulse = float(std::sin(phase) + 0.45 * std::sin(phase * 2.0)
                                  + 0.20 * std::sin(phase * 3.0)
                                  + 0.08 * std::sin(phase * 5.0));
        const float rough = float(std::sin(phase * 0.503 + phase * 0.0017) * 0.035);
        const float raw = pulse * mix + rough + (throttle * 0.025f * float(std::sin(phase * 8.0)));
        lowPass += (raw - lowPass) * (0.10f + throttle * 0.12f);
        out[i] = std::max(-0.85f, std::min(0.85f, lowPass));
    }
}
