#pragma once
#include <SDL.h>
#include <atomic>

class EngineAudio {
public:
    EngineAudio();
    ~EngineAudio();
    bool start();
    void stop();
    void setRPM(float rpm);
    void setLoad(float load);
private:
    static void callback(void* userdata, Uint8* stream, int len);
    void render(float* out, int samples);
    SDL_AudioDeviceID device = 0;
    std::atomic<float> rpm{900.0f};
    std::atomic<float> load{0.0f};
    double phase = 0.0;
    float lowPass = 0.0f;
};
