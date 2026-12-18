#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>

class Chime {
    static constexpr int sampleRate = 48000;
    static constexpr int sampleCount = sampleRate * 8 / 10;
    SDL_AudioStream *stream = nullptr;

    bool open() {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
            return false;
        SDL_AudioSpec spec{SDL_AUDIO_F32, 1, sampleRate};
        stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (!stream)
            return false;
        SDL_ResumeAudioStreamDevice(stream);
        return true;
    }

  public:
    Chime() = default;
    Chime(const Chime &) = delete;
    Chime &operator=(const Chime &) = delete;
    ~Chime() {
        if (stream)
            SDL_DestroyAudioStream(stream);
    }

    void play(int volume) {
        if (!volume || (!stream && !open()))
            return;
        std::vector<float> samples(sampleCount);
        for (int i = 0; i < sampleCount; ++i) {
            for (int note = 0; note < 2; ++note) {
                double seconds = double(i) / sampleRate - .15 * note;
                if (seconds <= 0)
                    continue;
                double frequency = note ? 659.255 : 523.251;
                samples[i] += volume * .0038 * std::sin(6.2831853 * frequency * seconds) *
                              (1 - std::exp(-65 * seconds)) * std::exp(-9 * seconds) *
                              std::min(1., (sampleCount - i) / 1400.);
            }
        }
        SDL_PutAudioStreamData(stream, samples.data(), samples.size() * sizeof(float));
        SDL_FlushAudioStream(stream);
    }
};
