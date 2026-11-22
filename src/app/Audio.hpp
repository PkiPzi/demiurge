#pragma once
// Procedural sound: nothing is sampled, every effect is synthesised from noise and a few oscillators, so there are no asset files.
// One mono stream at 44.1 kHz; a mixer thread pulls samples from the live voices plus a quiet wind-and-waves bed.
#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <vector>

namespace dm {

class Audio {
public:
    enum Sound { THUNDER, BOOM, CHIME, HORN, WHOOSH, HIT, FANFARE, CRACKLE, RUMBLE, SOUND_COUNT };

    ~Audio() { shutdown(); }
    void shutdown() { // before SDL_Quit, or the stream's memory is already gone
        if (stream_) SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }

    bool init() {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
        SDL_AudioSpec spec{};
        spec.format = SDL_AUDIO_F32, spec.channels = 1, spec.freq = RATE;
        stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, &Audio::callback, this);
        if (!stream_) return false;
        SDL_ResumeAudioStreamDevice(stream_);
        return true;
    }
    bool ok() const { return stream_ != nullptr; }

    void play(Sound s, float vol = 1.f) {
        if (!stream_ || muted || vol < 0.03f) return;
        const Uint64 now = SDL_GetTicks();
        static const Uint64 gap[SOUND_COUNT] = {250, 200, 120, 600, 200, 110, 800, 300, 800};
        if (now - last_[s] < gap[s]) return;
        last_[s] = now;
        std::lock_guard<std::mutex> lock(mu_);
        if (voices_.size() >= 20) return;
        static const float dur[SOUND_COUNT] = {2.8f, 1.4f, 1.1f, 1.7f, 1.0f, 0.14f, 1.5f, 0.6f, 2.6f};
        Voice v;
        v.s = s, v.dur = dur[s], v.vol = vol, v.rng = 0x9E3779B9u ^ uint32_t(now * 2654435761u);
        voices_.push_back(v);
    }
    void setAmbience(float level) { ambience_ = std::clamp(level, 0.f, 1.f); }

    float volume = 0.5f;
    bool muted = false;

private:
    static constexpr int RATE = 44100;
    struct Voice {
        Sound s = HIT;
        float t = 0, dur = 1, vol = 1, ph = 0, lp = 0, lp2 = 0;
        uint32_t rng = 1;
    };
    SDL_AudioStream* stream_ = nullptr;
    std::mutex mu_;
    std::vector<Voice> voices_;
    Uint64 last_[SOUND_COUNT] = {};
    float ambience_ = 0.3f, bedT_ = 0, bedLp_ = 0, bedLp2_ = 0;
    uint32_t bedRng_ = 12345;

    static float noise(uint32_t& r) { // xorshift, -1..1
        r ^= r << 13, r ^= r >> 17, r ^= r << 5;
        return float(r & 0xFFFFFF) / float(0x7FFFFF) - 1.f;
    }
    static void SDLCALL callback(void* user, SDL_AudioStream* stream, int additional, int) {
        Audio* a = static_cast<Audio*>(user);
        int frames = additional / int(sizeof(float));
        float buf[1024];
        while (frames > 0) {
            const int n = std::min(frames, 1024);
            a->render(buf, n);
            SDL_PutAudioStreamData(stream, buf, n * int(sizeof(float)));
            frames -= n;
        }
    }
    static float voiceSample(Voice& v, float dt) {
        const float t = v.t;
        float out = 0.f;
        switch (v.s) {
            case THUNDER: { // a cracking attack, then a long low rumble
                const float env = t < 0.03f ? t / 0.03f : std::exp(-(t - 0.03f) * 1.5f);
                const float n = noise(v.rng);
                v.lp += (n - v.lp) * 0.03f, v.lp2 += (v.lp - v.lp2) * 0.06f;
                out = (v.lp * 5.f + v.lp2 * 6.f) * env + n * std::exp(-t * 40.f) * 0.5f;
                break;
            }
            case BOOM: {
                const float f = 28.f + 90.f * std::exp(-t * 2.4f);
                v.ph += f * dt * 6.2831853f;
                const float n = noise(v.rng);
                v.lp += (n - v.lp) * 0.05f;
                out = std::sin(v.ph) * std::exp(-t * 2.8f) * 0.9f + v.lp * 3.f * std::exp(-t * 4.f);
                break;
            }
            case CHIME: {
                const float env = std::exp(-t * 4.2f) * std::min(1.f, t * 200.f);
                out = (std::sin(t * 6.2831853f * 880.f) + 0.6f * std::sin(t * 6.2831853f * 1318.f) + 0.35f * std::sin(t * 6.2831853f * 1760.f)) * env * 0.3f;
                break;
            }
            case HORN: { // two sawtooth voices a fifth apart, low-passed, swelling in and out
                const float env = std::min(1.f, t / 0.3f) * std::min(1.f, (v.dur - t) / 0.4f);
                v.ph += dt * 146.f;
                const float saw = 2.f * (v.ph - std::floor(v.ph)) - 1.f, saw2 = 2.f * (v.ph * 1.5f - std::floor(v.ph * 1.5f)) - 1.f;
                v.lp += (saw * 0.6f + saw2 * 0.4f - v.lp) * 0.09f;
                out = v.lp * env * 0.7f;
                break;
            }
            case WHOOSH: {
                const float n = noise(v.rng);
                v.lp += (n - v.lp) * 0.2f;
                out = (n - v.lp) * std::sin(3.14159f * t / v.dur) * 0.25f;
                break;
            }
            case HIT: {
                const float n = noise(v.rng);
                v.lp += (n - v.lp) * 0.25f;
                out = v.lp * std::exp(-t * 32.f) * 1.6f;
                break;
            }
            case FANFARE: { // three rising triangle-wave notes
                static const float notes[3] = {523.25f, 659.25f, 783.99f};
                for (int i = 0; i < 3; ++i) {
                    const float lt = t - float(i) * 0.2f;
                    if (lt < 0) continue;
                    const float ph = lt * notes[i];
                    const float tri = 4.f * std::fabs(ph - std::floor(ph + 0.5f)) - 1.f;
                    out += tri * std::exp(-lt * 3.5f) * std::min(1.f, lt * 120.f) * 0.22f;
                }
                break;
            }
            case CRACKLE: {
                if ((noise(v.rng) + 1.f) * 0.5f < 0.004f) v.lp = 0.8f;
                v.lp *= 0.9f;
                out = v.lp * noise(v.rng) * 0.6f * (1.f - t / v.dur);
                break;
            }
            case RUMBLE: {
                const float n = noise(v.rng);
                v.lp += (n - v.lp) * 0.012f;
                v.ph += dt * 38.f;
                out = (v.lp * 9.f + std::sin(v.ph * 6.2831853f) * 0.4f) * std::sin(3.14159f * t / v.dur);
                break;
            }
            default: break;
        }
        v.t += dt;
        return out * v.vol;
    }
    void render(float* out, int n) {
        const float dt = 1.f / float(RATE);
        std::lock_guard<std::mutex> lock(mu_);
        for (int i = 0; i < n; ++i) {
            float mix = 0.f;
            for (Voice& v : voices_) mix += voiceSample(v, dt);
            // the bed: wind that breathes, and surf that swells every few seconds
            const float nw = noise(bedRng_);
            bedLp_ += (nw - bedLp_) * (0.012f + 0.008f * std::sin(bedT_ * 0.31f));
            bedLp2_ += (nw - bedLp2_) * 0.05f;
            const float surf = 0.5f + 0.5f * std::sin(bedT_ * 0.7f);
            mix += (bedLp_ * 0.9f + bedLp2_ * surf * 0.12f) * ambience_ * 0.5f;
            bedT_ += dt;
            const float master = muted ? 0.f : volume * 0.55f;
            out[i] = std::tanh(mix * master);
        }
        std::erase_if(voices_, [](const Voice& v) { return v.t >= v.dur; });
    }
};

} // namespace dm
