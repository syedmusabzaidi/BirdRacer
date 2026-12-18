// Bird Racer by Syed Musab | MIT License
#include "Audio.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <random>
#include <string>

namespace {
constexpr unsigned rate = 44100;
constexpr float tau = 2 * std::numbers::pi_v<float>;
constexpr float windLength = 4.0f;


float sine(float cycles) {
    return std::sin(tau * cycles);
}

float saw(float cycles) {
    return 2 * (cycles - std::floor(cycles)) - 1;
}

float envelope(float t, float length, float attack, float release) {
    return std::clamp(t / attack, 0.0f, 1.0f) *
           std::clamp((length-t) / release, 0.0f, 1.0f);
}

struct Filter {
    float value = 0;

    float low(float sample, float factor) {
        value += factor * (sample - value);
        return value;
    }
};

struct Synth {
    std::uint32_t seed;
    Filter highCut, bass, tone;

    float noise() {
        seed = seed * 1664525u + 1013904223u;
        return static_cast<float>(seed >> 8) / 8388608.0f - 1;
    }

    float air(float cutoff) {
        float n = highCut.low(noise(), cutoff);
        return n - bass.low(n, .014f);
    }

    float sample(Cue cue, float t, float length) {
        float u = t / length;
        float env = envelope(t, length, .004f, .045f);
        switch (cue) {
        case Cue::Engine: {
            float gust = .7f + .2f*sine(.5f*t);
            return (.21f*sine(82*t) + .08f*sine(164*t) + gust*air(.17f))*env;
        }
        case Cue::Boost:
            return env*(.25f*sine(120*t+500*t*t) + .6f*air(.38f))*(1-u);
        case Cue::Drift:
            return env*(.6f*air(.27f) + .1f*sine(760*t-340*t*t))*(1-u);
        case Cue::Collision:
            return env*std::exp(-11*t)*(.58f*sine(116*t-95*t*t) + .7f*noise());
        case Cue::Countdown:
            return env*.38f*sine(660*t);
        case Cue::Center:
        case Cue::Clip: {
            bool center = cue == Cue::Center;
            float f = center ? 1046.5f : 659.25f;
            float bell = sine(f*t) + .32f*sine(2.01f*f*t)*std::exp(-9*t);
            if (center && t > .055f)
                bell += .42f*sine(1568*(t-.055f));
            return (center ? .43f : .23f)*bell*env*std::exp(-6*t);
        }
        case Cue::Launch: {
            float phase = 105*t + 420*t*t;
            float sweep = .20f*sine(phase) + .17f*tone.low(saw(phase), .16f);
            return (sweep + .68f*air(.1f+.36f*u))*envelope(t,length,.055f,.32f);
        }
        case Cue::Roll: {
            float arc = sine(.5f*u);
            float phase = 510*t - 410*t*t;
            return arc*(.18f*sine(phase) + .75f*air(.09f+.25f*arc));
        }
        case Cue::Shield: {
            float phase = 390*t + 340*t*t;
            return env*std::exp(-4*t)*(.29f*sine(phase) + .15f*sine(phase*1.5f));
        }
        case Cue::Finish: {
            constexpr float notes[]{523.25f,659.25f,784,1046.5f,1318.51f,1568};
            float sum = 0;
            for (int j=0; j<6; ++j) {
                float age = t - .135f*j;
                if (age < 0) break;
                float phase = notes[j]*age;
                sum += envelope(age,.79f,.009f,.32f)*std::exp(-3.4f*age)*
                       (.23f*sine(phase) + .055f*sine(phase*2));
            }
            return sum*env;
        }
        case Cue::Click:
            return env*std::exp(-36*t)*(.36f*sine(820*t) + .13f*air(.52f));
        case Cue::Hover:
            return env*std::exp(-42*t)*.15f*sine(1190*t);
        case Cue::Count:
            return 0;
        }
        return 0;
    }
};

struct Pcm {
    Wave wave{};

    explicit Pcm(unsigned frames)
        : wave{frames,rate,16,1,MemAlloc(frames * sizeof(std::int16_t))} {}

    ~Pcm() {
        if (wave.data) UnloadWave(wave);
    }

    Pcm(const Pcm&) = delete;
    Pcm& operator=(const Pcm&) = delete;
};

Sound generate(Cue cue, float length) {
    unsigned frames = static_cast<unsigned>(std::lround(length * rate));
    Pcm pcm(frames);
    if (!pcm.wave.data) return {};
    auto* samples = static_cast<std::int16_t*>(pcm.wave.data);
    Synth synth{74321u + static_cast<unsigned>(cue)*1031u, {}, {}, {}};
    samples[0] = samples[frames-1] = 0;
    for (unsigned i=1; i+1<frames; ++i) {
        float t = static_cast<float>(i) / rate;
        float value = synth.sample(cue,t,length);
        samples[i] = static_cast<std::int16_t>(std::clamp(value,-.96f,.96f)*32767);
    }
    return LoadSoundFromWave(pcm.wave);
}

std::string findFile(const char* name) {
    if (!*name) return {};
    std::string base = std::string(GetApplicationDirectory()) + "assets/audio/" + name;
    for (auto ext : {".wav", ".ogg", ".mp3", ".flac"}) {
        if (FileExists((base + ext).c_str())) return base + ext;
    }
    return {};
}

Sound melody(int index) {
    Pcm pcm(rate*4);
    if (!pcm.wave.data) return {};
    auto samples = static_cast<std::int16_t*>(pcm.wave.data);
    constexpr float notes[]{220,330,440,392,294,330,262,294};
    for (unsigned i = 0; i < pcm.wave.frameCount; ++i) {
        float t = float(i)/rate;
        float age = std::fmod(t,.5f);
        float hz = notes[int(t*2)] * (index ? 1.5f : 1.f);
        samples[i] = short(10800*sine(hz*age)*envelope(age,.5f,.01f,.18f));
    }
    return LoadSoundFromWave(pcm.wave);
}

bool menu(int i) {
    return i == static_cast<int>(Cue::Click) || i == static_cast<int>(Cue::Hover);
}
}

Audio::Audio() {
    if (!IsAudioDeviceReady()) {
        InitAudioDevice();
        ownsDevice = IsAudioDeviceReady();
    }
    ready = IsAudioDeviceReady();
    if (!ready) return;

    struct Effect { const char* file; float length; };
    constexpr Effect effects[]{
        {"ring",.60f},{"ring",.39f},{"",.94f},{"",.48f},{"powerup",.65f},
        {"",1.5f},{"",.095f},{"",.068f},{"boost",.66f},{"drift",.48f},
        {"collision",.32f},{"countdown",.18f},{"engine",windLength}
    };
    static_assert(std::size(effects) == int(Cue::Count));
    for (int i = 0; i < int(Cue::Count); ++i) {
        auto& pool = pools[i];
        auto path = findFile(effects[i].file);
        if (!path.empty()) pool.source = LoadSound(path.c_str());
        if (!IsSoundReady(pool.source)) {
            if (pool.source.stream.buffer) UnloadSound(pool.source);
            pool.source = generate(Cue(i),effects[i].length);
        }
        if (!IsSoundReady(pool.source)) continue;
        for (auto& voice : pool.voices) voice.sound = LoadSoundAlias(pool.source);
    }

    // Leave room for slow frames while the music is streaming.
    SetAudioStreamBufferSizeDefault(8192);
    const char* names[count]{"sloppy_joe","lost_souls","duvet","kills","how_to_pretend"};
    for (int i = 0; i < count; ++i) {
        auto path = findFile(names[i]);
        auto& stream = songs[i].stream;
        if (!path.empty()) stream = LoadMusicStream(path.c_str());
        if (IsMusicReady(stream) && IsAudioStreamReady(stream.stream) && stream.frameCount) {
            stream.looping = false;
            order[available++] = i;
        } else {
            TraceLog(LOG_WARNING,"Skipping unavailable music: %s",names[i]);
            if (stream.ctxData || stream.stream.buffer) UnloadMusicStream(stream);
            stream = {};
        }
    }
    if (!available) songs[0].fallback = melody(0);
    SetAudioStreamBufferSizeDefault(0);
    setLevels(.8f,sfx);
}

Audio::~Audio() {
    if (!ready) return;
    stopRace();
    for (auto& song : songs) {
        if (IsMusicReady(song.stream)) UnloadMusicStream(song.stream);
        if (IsSoundReady(song.fallback)) UnloadSound(song.fallback);
    }
    for (auto& pool : pools) {
        for (auto& voice : pool.voices)
            if (IsSoundReady(voice.sound)) UnloadSoundAlias(voice.sound);
        if (IsSoundReady(pool.source)) UnloadSound(pool.source);
    }
    if (ownsDevice) CloseAudioDevice();
}

void Audio::setLevels(float master, float effects) {
    sfx = std::clamp(effects,0.f,1.f);
    if (!ready) return;
    SetMasterVolume(std::clamp(master,0.f,1.f));
    for (auto& pool : pools)
        for (auto& voice : pool.voices)
            if (IsSoundReady(voice.sound)) SetSoundVolume(voice.sound,sfx*voice.gain);
}

void Audio::play(Cue cue, float pitch) {
    int i = int(cue);
    if (!ready || i < 0 || i >= int(Cue::Engine)) return;
    auto& pool = pools[i];
    int size = int(pool.voices.size());
    for (int j = 0; j < size; ++j) {
        int slot = (pool.next + j) % size;
        auto& voice = pool.voices[slot];
        if (!IsSoundReady(voice.sound) || voice.paused) continue;
        if (IsSoundPlaying(voice.sound) && j+1 < size) continue;
        pool.next = (slot+1) % size;
        SetSoundPitch(voice.sound,pitch);
        PlaySound(voice.sound);
        if (!menu(i) && sfx > 0) duck = .35f;
        return;
    }
}

void Audio::engine(int index, float speed, int players) {
    auto& voices = pools[int(Cue::Engine)].voices;
    if (!ready || index < 0 || index >= int(voices.size()) || players <= index) return;
    auto& voice = voices[index];
    Sound sound = voice.sound;
    if (!IsSoundReady(sound)) return;
    if (speed <= 0) {
        if (IsSoundPlaying(sound)) StopSound(sound);
        return;
    }
    float fast = std::clamp((speed-12)/60,0.f,1.f);
    voice.gain = (.17f + .21f*fast)/std::sqrt(float(players));
    SetSoundVolume(sound,sfx*voice.gain);
    SetSoundPitch(sound,.68f + .95f*fast);
    SetSoundPan(sound,players == 2 ? (index == 0 ? .75f : .25f) : .5f);
    if (!IsSoundPlaying(sound)) PlaySound(sound);
}

void Audio::pause(bool paused) {
    if (!ready) return;
    for (int i = 0; i < int(Cue::Count); ++i) {
        if (menu(i)) continue;
        for (auto& v : pools[i].voices) {
            if (!IsSoundReady(v.sound)) continue;
            if (paused && IsSoundPlaying(v.sound)) {
                PauseSound(v.sound);
                v.paused = true;
            } else if (!paused && v.paused) {
                ResumeSound(v.sound);
                v.paused = false;
            }
        }
    }
}

void Audio::stopRace() {
    if (!ready) return;
    for (int i = 0; i < int(Cue::Count); ++i) {
        if (menu(i)) continue;
        for (auto& v : pools[i].voices) {
            if (!IsSoundReady(v.sound)) continue;
            if (v.paused) ResumeSound(v.sound);
            StopSound(v.sound);
            v.paused = false;
        }
    }
}

void Audio::nextSong() {
    if (current>=0 && !songs[current].gain) StopMusicStream(songs[current].stream);
    if (!left) {
        static std::mt19937 rng(std::random_device{}());
        std::shuffle(order,order+available,rng);
        left = available;
        if (left>1 && order[left-1]==current) std::swap(order[0],order[left-1]);
    }
    current = order[--left];
    auto& song = songs[current];
    if (IsMusicStreamPlaying(song.stream)) StopMusicStream(song.stream);
    song.gain = 0;
    SetMusicVolume(song.stream,0);
    PlayMusicStream(song.stream);
}

void Audio::music(float volume, bool racing, float dt) {
    if (!ready) return;
    duck = std::max(0.f, duck-dt);
    if (!available) {
        auto sound = songs[0].fallback;
        if (!IsSoundReady(sound)) return;
        SetSoundVolume(sound,volume*(1-duck));
        if (!IsSoundPlaying(sound)) PlaySound(sound);
        return;
    }
    if (current<0 || !IsMusicStreamPlaying(songs[current].stream) ||
        (racing!=inRace && available>1)) nextSong();
    inRace = racing;

    // Match the quieter tracks without boosting peaks.
    constexpr float trim[count]{.47f,1.f,.84f,.43f,.68f};
    for (int i=0; i<count; ++i) {
        auto& song = songs[i];
        if (i!=current && !song.gain) continue;
        song.gain = std::clamp(song.gain + (i==current ? dt : -dt),0.f,1.f);
        if (i!=current && !song.gain) {
            StopMusicStream(song.stream);
            continue;
        }
        SetMusicVolume(song.stream,volume*trim[i]*song.gain*(1-duck));
        UpdateMusicStream(song.stream);
    }
}
