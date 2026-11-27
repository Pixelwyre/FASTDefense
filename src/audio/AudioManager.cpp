#include "audio/AudioManager.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace game::audio {
namespace {

constexpr int kSampleRate = 44100;
constexpr float kTwoPi = 6.28318530718f;

float clampSample(float x) {
    return std::clamp(x, -1.0f, 1.0f);
}

short floatToPcm16(float x) {
    const float clamped = clampSample(x);
    return static_cast<short>(clamped * 31000.0f);
}

float envelopeAD(float t, float attack, float duration) {
    if (t < 0.0f || t > duration) {
        return 0.0f;
    }
    const float atk = (attack > 0.0001f && t < attack) ? (t / attack) : 1.0f;
    const float rel = std::max(0.0f, 1.0f - (t - attack) / std::max(0.001f, duration - attack));
    return atk * rel;
}

float envelopeExp(float t, float attack, float duration, float decayRate) {
    if (t < 0.0f || t > duration) {
        return 0.0f;
    }
    const float atk = (attack > 0.0001f && t < attack) ? (t / attack) : 1.0f;
    const float tailFade = (duration - t) < 0.012f ? std::max(0.0f, (duration - t) / 0.012f) : 1.0f;
    return atk * std::exp(-decayRate * t) * tailFade;
}

float triangleWave(float phase) {
    const float frac = phase - std::floor(phase);
    return 1.0f - 4.0f * std::fabs(frac - 0.5f);
}

float sawWave(float phase) {
    const float frac = phase - std::floor(phase);
    return 2.0f * frac - 1.0f;
}

float softSquareWave(float phase) {
    return std::tanh(2.5f * std::sin(kTwoPi * phase));
}

float nextNoise(unsigned int& state) {
    state = state * 1664525u + 1013904223u;
    const unsigned int bits = (state >> 16) & 0xFFFFu;
    return (static_cast<float>(bits) / 32767.5f) - 1.0f;
}

float midiToHz(int midiNote) {
    return 440.0f * std::pow(2.0f, (static_cast<float>(midiNote) - 69.0f) / 12.0f);
}

unsigned char* buildWavFromPcm16(const short* pcm, int numSamples, int sampleRate, int& outBytes) {
    const int dataBytes = numSamples * static_cast<int>(sizeof(short));
    outBytes = 44 + dataBytes;
    auto* wav = new unsigned char[outBytes];

    auto writeU32 = [&](int offset, unsigned int v) {
        wav[offset + 0] = static_cast<unsigned char>(v & 0xFFu);
        wav[offset + 1] = static_cast<unsigned char>((v >> 8) & 0xFFu);
        wav[offset + 2] = static_cast<unsigned char>((v >> 16) & 0xFFu);
        wav[offset + 3] = static_cast<unsigned char>((v >> 24) & 0xFFu);
    };
    auto writeU16 = [&](int offset, unsigned short v) {
        wav[offset + 0] = static_cast<unsigned char>(v & 0xFFu);
        wav[offset + 1] = static_cast<unsigned char>((v >> 8) & 0xFFu);
    };

    std::memcpy(wav + 0, "RIFF", 4);
    writeU32(4, static_cast<unsigned int>(36 + dataBytes));
    std::memcpy(wav + 8, "WAVEfmt ", 8);
    writeU32(16, 16u);
    writeU16(20, 1u); // PCM
    writeU16(22, 1u); // Mono
    writeU32(24, static_cast<unsigned int>(sampleRate));
    writeU32(28, static_cast<unsigned int>(sampleRate * 2));
    writeU16(32, 2u);
    writeU16(34, 16u);
    std::memcpy(wav + 36, "data", 4);
    writeU32(40, static_cast<unsigned int>(dataBytes));
    std::memcpy(wav + 44, pcm, static_cast<std::size_t>(dataBytes));

    return wav;
}

} // namespace

AudioManager::~AudioManager() {
    unload();
}

void AudioManager::init() {
    if (ready_) {
        return;
    }

    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        return;
    }

    ready_ = true;
    SetMasterVolume(0.85f);
    synthesizeAllSfx();
    synthesizeMusicTracks();
}

void AudioManager::unload() {
    if (!ready_) {
        return;
    }

    if (menuMusicLoaded_) {
        StopMusicStream(menuMusic_);
        UnloadMusicStream(menuMusic_);
        menuMusicLoaded_ = false;
    }
    delete[] menuMusicWav_;
    menuMusicWav_ = nullptr;
    menuMusicWavBytes_ = 0;

    if (gameplayMusicLoaded_) {
        StopMusicStream(gameplayMusic_);
        UnloadMusicStream(gameplayMusic_);
        gameplayMusicLoaded_ = false;
    }
    delete[] gameplayMusicWav_;
    gameplayMusicWav_ = nullptr;
    gameplayMusicWavBytes_ = 0;

    // Unload every SoundAlias before unloading the owning base Sound!
    for (int i = 0; i < kSfxCount; ++i) {
        if (!sfxLoaded_[i]) {
            continue;
        }
        for (int v = 0; v < kVoicesPerSfx; ++v) {
            UnloadSoundAlias(voicePool_[i][v]);
            voicePool_[i][v] = {};
        }
        UnloadSound(baseSounds_[i]);
        baseSounds_[i] = {};
        sfxLoaded_[i] = false;
    }

    CloseAudioDevice();
    ready_ = false;
    currentTrack_ = MusicTrack::None;
}

void AudioManager::loadSfxPcm(SfxId id, const short* samples, int numSamples, float cooldownSec, float defaultVolume) {
    const int idx = static_cast<int>(id);
    if (idx < 0 || idx >= kSfxCount || numSamples <= 0) {
        return;
    }

    // LoadSoundFromWave copies PCM data into OpenAL/miniaudio buffers safely
    auto* copyData = new short[numSamples];
    std::memcpy(copyData, samples, static_cast<std::size_t>(numSamples) * sizeof(short));

    Wave wave{};
    wave.frameCount = static_cast<unsigned int>(numSamples);
    wave.sampleRate = static_cast<unsigned int>(kSampleRate);
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = copyData;

    baseSounds_[idx] = LoadSoundFromWave(wave);
    delete[] copyData;

    for (int v = 0; v < kVoicesPerSfx; ++v) {
        voicePool_[idx][v] = LoadSoundAlias(baseSounds_[idx]);
    }
    nextVoice_[idx] = 0;
    cooldownTimer_[idx] = 0.0f;
    minCooldown_[idx] = cooldownSec;
    baseVolume_[idx] = defaultVolume;
    sfxLoaded_[idx] = true;
}

void AudioManager::synthesizeAllSfx() {
    constexpr int kMaxLen = kSampleRate * 2;
    auto* buf = new short[kMaxLen];
    unsigned int noiseSeed = 0x51A7F31Bu;

    auto gen = [&](SfxId id, float durationSec, float cooldown, float vol, auto&& sampleFn) {
        const int n = std::min(kMaxLen, std::max(1, static_cast<int>(durationSec * kSampleRate)));
        float lp = 0.0f;
        for (int i = 0; i < n; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
            const float raw = sampleFn(t, durationSec, lp);
            buf[i] = floatToPcm16(raw);
        }
        loadSfxPcm(id, buf, n, cooldown, vol);
    };

    // 1. MenuHover: delicate tactile UI tick
    gen(SfxId::MenuHover, 0.036f, 0.05f, 0.30f, [&](float t, float d, float&) {
        const float f = 780.0f + 180.0f * (t / d);
        return 0.45f * std::sin(kTwoPi * f * t) * envelopeExp(t, 0.002f, d, 55.0f);
    });

    // 2. MenuClick: clean crisp two-step wood/ui click
    gen(SfxId::MenuClick, 0.09f, 0.05f, 0.45f, [&](float t, float d, float&) {
        const float f = (t < 0.03f) ? 540.0f : 810.0f;
        return 0.55f * triangleWave(f * t) * envelopeExp(t, 0.002f, d, 26.0f);
    });

    // 3. UiSelect: turret hotbar switch click
    gen(SfxId::UiSelect, 0.075f, 0.04f, 0.42f, [&](float t, float d, float&) {
        const float f = 620.0f + 360.0f * (t / d);
        return (0.40f * std::sin(kTwoPi * f * t) + 0.18f * triangleWave(f * 2.0f * t)) * envelopeExp(t, 0.002f, d, 32.0f);
    });

    // 4. UiError: muffled low double-buzz
    gen(SfxId::UiError, 0.22f, 0.15f, 0.42f, [&](float t, float d, float&) {
        const float pulse = (t < 0.09f || t > 0.12f) ? 1.0f : 0.15f;
        return pulse * (0.35f * sawWave(148.0f * t) + 0.35f * std::sin(kTwoPi * 110.0f * t)) * envelopeAD(t, 0.005f, d);
    });

    // 5. TowerPlace: heavy stone pad thud + servo latch
    gen(SfxId::TowerPlace, 0.26f, 0.06f, 0.58f, [&](float t, float d, float& lp) {
        const float thudFreq = 135.0f * std::exp(-12.0f * t) + 48.0f;
        const float thud = 0.65f * std::sin(kTwoPi * thudFreq * t) * envelopeExp(t, 0.003f, 0.16f, 18.0f);
        const float latch = (t > 0.05f) ? 0.38f * std::sin(kTwoPi * 720.0f * (t - 0.05f)) * envelopeExp(t - 0.05f, 0.002f, d - 0.05f, 20.0f) : 0.0f;
        lp = lp * 0.7f + nextNoise(noiseSeed) * 0.3f;
        const float grit = 0.22f * lp * envelopeExp(t, 0.001f, 0.08f, 35.0f);
        return thud + latch + grit;
    });

    // 6. TowerPlaceSpecial: stone anchor + triumphant gold shimmer triad
    gen(SfxId::TowerPlaceSpecial, 0.42f, 0.08f, 0.62f, [&](float t, float d, float&) {
        const float thud = 0.55f * std::sin(kTwoPi * (145.0f * std::exp(-10.0f * t) + 52.0f) * t) * envelopeExp(t, 0.003f, 0.18f, 16.0f);
        float chime = 0.0f;
        if (t > 0.03f) chime += 0.28f * std::sin(kTwoPi * 523.25f * t) * envelopeExp(t - 0.03f, 0.004f, d - 0.03f, 7.5f);
        if (t > 0.08f) chime += 0.28f * std::sin(kTwoPi * 659.25f * t) * envelopeExp(t - 0.08f, 0.004f, d - 0.08f, 7.5f);
        if (t > 0.13f) chime += 0.32f * std::sin(kTwoPi * 1046.5f * t) * envelopeExp(t - 0.13f, 0.004f, d - 0.13f, 6.5f);
        return thud + chime;
    });

    // 7. TowerUndo: downward mechanical disengage + refund tone
    gen(SfxId::TowerUndo, 0.22f, 0.08f, 0.48f, [&](float t, float d, float&) {
        const float f = 680.0f - 360.0f * (t / d);
        return 0.50f * triangleWave(f * t) * envelopeExp(t, 0.004f, d, 11.0f);
    });

    // 8. GoldCoin: crisp double-note coin chime (B5 -> E6)
    gen(SfxId::GoldCoin, 0.24f, 0.07f, 0.36f, [&](float t, float d, float&) {
        const float f = (t < 0.065f) ? 987.77f : 1318.51f;
        const float env = (t < 0.065f)
                              ? envelopeExp(t, 0.002f, 0.065f, 12.0f)
                              : envelopeExp(t - 0.065f, 0.002f, d - 0.065f, 13.0f);
        return (0.48f * std::sin(kTwoPi * f * t) + 0.14f * std::sin(kTwoPi * f * 2.0f * t)) * env;
    });

    // 9. FireNormal: punchy rapid bolt shot
    gen(SfxId::FireNormal, 0.085f, 0.055f, 0.28f, [&](float t, float d, float& lp) {
        const float f = 490.0f * std::exp(-24.0f * t) + 120.0f;
        lp = lp * 0.65f + nextNoise(noiseSeed) * 0.35f;
        return (0.42f * triangleWave(f * t) + 0.28f * lp) * envelopeExp(t, 0.002f, d, 28.0f);
    });

    // 10. FireIce: crystalline frost chime + chilly breeze
    gen(SfxId::FireIce, 0.18f, 0.08f, 0.32f, [&](float t, float d, float& lp) {
        const float f1 = 1320.0f + 420.0f * std::sin(18.0f * t);
        const float f2 = 1980.0f;
        lp = lp * 0.5f + nextNoise(noiseSeed) * 0.5f;
        const float crystal = 0.30f * std::sin(kTwoPi * f1 * t) + 0.20f * std::sin(kTwoPi * f2 * t);
        const float wind = 0.22f * lp;
        return (crystal + wind) * envelopeExp(t, 0.006f, d, 14.0f);
    });

    // 11. FireTesla: FM electric arc zap
    gen(SfxId::FireTesla, 0.16f, 0.09f, 0.35f, [&](float t, float d, float&) {
        const float mod = 3.2f * std::sin(kTwoPi * 95.0f * t);
        const float carrier = std::sin(kTwoPi * 760.0f * t + mod);
        const float buzz = 0.25f * softSquareWave(210.0f * t);
        return (0.42f * carrier + buzz) * envelopeExp(t, 0.002f, d, 16.0f);
    });

    // 12. FireArtillery: heavy mortar thump
    gen(SfxId::FireArtillery, 0.29f, 0.14f, 0.55f, [&](float t, float d, float& lp) {
        const float f = 145.0f * std::exp(-11.0f * t) + 42.0f;
        lp = lp * 0.88f + nextNoise(noiseSeed) * 0.12f;
        return (0.68f * std::sin(kTwoPi * f * t) + 0.38f * lp) * envelopeExp(t, 0.004f, d, 10.5f);
    });

    // 13. EnemyHit: soft muted impact tick
    gen(SfxId::EnemyHit, 0.055f, 0.05f, 0.22f, [&](float t, float d, float& lp) {
        lp = lp * 0.72f + nextNoise(noiseSeed) * 0.28f;
        const float f = 280.0f * std::exp(-20.0f * t) + 95.0f;
        return (0.35f * std::sin(kTwoPi * f * t) + 0.35f * lp) * envelopeExp(t, 0.001f, d, 40.0f);
    });

    // 14. ArtilleryBlast: deep filtered boom
    gen(SfxId::ArtilleryBlast, 0.45f, 0.12f, 0.58f, [&](float t, float d, float& lp) {
        lp = lp * 0.90f + nextNoise(noiseSeed) * 0.10f;
        const float subF = 88.0f * std::exp(-7.0f * t) + 30.0f;
        const float sub = 0.58f * std::sin(kTwoPi * subF * t);
        const float rumble = 0.75f * lp;
        return clampSample(sub + rumble) * envelopeExp(t, 0.004f, d, 6.2f);
    });

    // 15. DeathNormal: retro computer power-down pop
    gen(SfxId::DeathNormal, 0.19f, 0.06f, 0.32f, [&](float t, float d, float&) {
        const float f = 440.0f * std::exp(-9.0f * t) + 90.0f;
        return 0.45f * softSquareWave(f * t) * envelopeExp(t, 0.002f, d, 14.0f);
    });

    // 16. DeathStrider: fast fan-bot rotor spin-down
    gen(SfxId::DeathStrider, 0.16f, 0.06f, 0.32f, [&](float t, float d, float&) {
        const float f = 820.0f * std::exp(-12.0f * t) + 180.0f;
        return 0.45f * triangleWave(f * t) * (0.7f + 0.3f * std::sin(kTwoPi * 40.0f * t)) * envelopeExp(t, 0.002f, d, 15.0f);
    });

    // 17. DeathJuggernaut: heavy armored tank collapse
    gen(SfxId::DeathJuggernaut, 0.42f, 0.10f, 0.55f, [&](float t, float d, float& lp) {
        lp = lp * 0.85f + nextNoise(noiseSeed) * 0.15f;
        const float f = 180.0f * std::exp(-6.5f * t) + 38.0f;
        return (0.55f * softSquareWave(f * t) + 0.52f * lp) * envelopeExp(t, 0.003f, d, 6.8f);
    });

    // 18. GateBreach: urgent dual-tone warning siren
    gen(SfxId::GateBreach, 0.36f, 0.16f, 0.56f, [&](float t, float d, float&) {
        const float f = (t < 0.17f) ? 330.0f : 235.0f;
        return (0.48f * sawWave(f * t) + 0.32f * std::sin(kTwoPi * (f * 0.5f) * t)) * envelopeAD(t, 0.008f, d);
    });

    // 19. WaveStart: uplifting heroic synth brass swell (D4-A4-D5)
    gen(SfxId::WaveStart, 0.52f, 0.35f, 0.46f, [&](float t, float d, float&) {
        const float s1 = 0.32f * triangleWave(293.66f * t);
        const float s2 = 0.28f * std::sin(kTwoPi * 440.0f * t);
        const float s3 = (t > 0.10f) ? 0.30f * std::sin(kTwoPi * 587.33f * t) : 0.0f;
        return (s1 + s2 + s3) * envelopeExp(t, 0.025f, d, 4.2f);
    });

    // 20. StageTransition: 4-note progression fanfare (A3 -> C4 -> E4 -> A4)
    gen(SfxId::StageTransition, 0.82f, 0.50f, 0.52f, [&](float t, float d, float&) {
        int step = static_cast<int>(t / 0.16f);
        step = std::clamp(step, 0, 3);
        static constexpr float notes[4] = {220.0f, 261.63f, 329.63f, 440.0f};
        const float localT = t - static_cast<float>(step) * 0.16f;
        const float stepLen = (step == 3) ? (d - 0.48f) : 0.16f;
        const float env = envelopeExp(localT, 0.008f, stepLen, step == 3 ? 4.5f : 8.0f);
        return (0.42f * triangleWave(notes[step] * t) + 0.24f * std::sin(kTwoPi * notes[step] * 2.0f * t)) * env;
    });

    // 21. GameOver: somber descending minor cadence (E4 -> D4 -> C4 -> A3)
    gen(SfxId::GameOver, 0.96f, 0.50f, 0.52f, [&](float t, float d, float&) {
        int step = static_cast<int>(t / 0.22f);
        step = std::clamp(step, 0, 3);
        static constexpr float notes[4] = {329.63f, 293.66f, 261.63f, 220.0f};
        const float localT = t - static_cast<float>(step) * 0.22f;
        const float stepLen = (step == 3) ? (d - 0.66f) : 0.22f;
        const float env = envelopeExp(localT, 0.012f, stepLen, step == 3 ? 3.2f : 6.0f);
        return (0.45f * std::sin(kTwoPi * notes[step] * t) + 0.18f * triangleWave(notes[step] * 0.5f * t)) * env;
    });

    delete[] buf;
}

void AudioManager::synthesizeMusicTracks() {
    // 16.0 seconds exact seamless loop (120 BPM = 0.5s/beat = 0.125s/16th, 8 bars of 4/4)
    constexpr float kLoopDuration = 16.0f;
    constexpr int kNumSamples = static_cast<int>(kLoopDuration * kSampleRate);
    auto* pcm = new short[kNumSamples];

    // --- Track 1: Main Menu (warm atmospheric pad + campus wind drone + soft arpeggio Am-F-C-G) ---
    {
        static constexpr int chordRoots[4] = {45, 41, 48, 43}; // A2, F2, C3, G2
        static constexpr int arpOffsets[8] = {12, 16, 19, 24, 19, 16, 19, 24};
        unsigned int breezeSeed = 0x13579BDFu;
        float breezeLp = 0.0f;

        for (int i = 0; i < kNumSamples; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
            const int bar = static_cast<int>(t / 4.0f) % 4;
            const int step = static_cast<int>(t / 0.25f); // 8th notes
            const float stepT = t - static_cast<float>(step) * 0.25f;

            const float rootHz = midiToHz(chordRoots[bar]);
            const float fifthHz = midiToHz(chordRoots[bar] + 7);
            const float thirdHz = midiToHz(chordRoots[bar] + (bar == 0 ? 15 : 16));

            // Warm slow breathing pad + subtle ambient campus wind
            const float padBreath = 0.85f + 0.15f * std::sin(kTwoPi * t / 4.0f);
            const float pad = (0.14f * std::sin(kTwoPi * rootHz * t) +
                               0.08f * std::sin(kTwoPi * fifthHz * t) +
                               0.06f * std::sin(kTwoPi * thirdHz * t)) * padBreath;

            breezeLp = breezeLp * 0.992f + nextNoise(breezeSeed) * 0.008f;
            const float ambient = 0.20f * breezeLp;

            // Gentle plucked arpeggio
            const int arpNote = chordRoots[bar] + arpOffsets[step % 8];
            const float arpHz = midiToHz(arpNote);
            const float arp = 0.11f * triangleWave(arpHz * t) * envelopeExp(stepT, 0.008f, 0.24f, 9.5f);

            // Fade 3ms at loop seams to guarantee zero wrap-around click
            const float edge = (t < 0.004f) ? (t / 0.004f) : ((kLoopDuration - t < 0.004f) ? ((kLoopDuration - t) / 0.004f) : 1.0f);
            pcm[i] = floatToPcm16((pad + ambient + arp) * edge);
        }

        menuMusicWav_ = buildWavFromPcm16(pcm, kNumSamples, kSampleRate, menuMusicWavBytes_);
        menuMusic_ = LoadMusicStreamFromMemory(".wav", menuMusicWav_, menuMusicWavBytes_);
        menuMusic_.looping = true;
        menuMusicLoaded_ = (menuMusic_.ctxData != nullptr);
        if (menuMusicLoaded_) {
            SetMusicVolume(menuMusic_, 0.32f);
        }
    }

    // --- Track 2: Gameplay (tactical D-minor bass pulse + ambient wind + percussive hats/kicks + motif) ---
    {
        static constexpr int bassProgression[8] = {38, 38, 41, 41, 43, 43, 45, 40}; // D2, D2, F2, F2, G2, G2, A2, E2 (2s bars)
        static constexpr int melodyOffsets[16] = {24, -1, 27, 29, 31, -1, 29, 27, 24, -1, 22, 24, 27, -1, 26, -1};
        unsigned int percSeed = 0x2468ACE0u;
        float ambLp = 0.0f;

        for (int i = 0; i < kNumSamples; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
            const int bar = static_cast<int>(t / 2.0f) % 8;
            const int beat = static_cast<int>(t / 0.5f);       // Quarter notes
            const int eighth = static_cast<int>(t / 0.25f);    // Eighth notes
            const float beatT = t - static_cast<float>(beat) * 0.5f;
            const float eighthT = t - static_cast<float>(eighth) * 0.25f;

            // Driving bass octave pulse on eighth notes
            const int bassMidi = bassProgression[bar] + ((eighth % 2 == 1) ? 12 : 0);
            const float bassHz = midiToHz(bassMidi);
            const float bass = 0.16f * (0.7f * triangleWave(bassHz * t) + 0.3f * sawWave(bassHz * t)) *
                               envelopeExp(eighthT, 0.006f, 0.24f, 8.5f);

            // Soft campus outdoor ambient wind + sub pad
            ambLp = ambLp * 0.990f + nextNoise(percSeed) * 0.010f;
            const float padHz = midiToHz(bassProgression[bar] + 12);
            const float pad = 0.08f * std::sin(kTwoPi * padHz * t) + 0.18f * ambLp;

            // Kick on beats 0 & 2; closed hat on off-beats
            float drums = 0.0f;
            if (beat % 2 == 0) {
                const float kF = 110.0f * std::exp(-22.0f * beatT) + 45.0f;
                drums += 0.20f * std::sin(kTwoPi * kF * beatT) * envelopeExp(beatT, 0.002f, 0.18f, 18.0f);
            }
            if (eighth % 2 == 1) {
                drums += 0.045f * nextNoise(percSeed) * envelopeExp(eighthT, 0.001f, 0.06f, 52.0f);
            }

            // Subtle tactical lead motif on 2nd half of each 8-beat phrase
            float lead = 0.0f;
            const int mOff = melodyOffsets[eighth % 16];
            if (mOff >= 0 && (bar % 2 == 1)) {
                const float lHz = midiToHz(bassProgression[bar] + mOff);
                lead = 0.095f * std::sin(kTwoPi * lHz * t) * envelopeExp(eighthT, 0.010f, 0.24f, 7.0f);
            }

            const float edge = (t < 0.004f) ? (t / 0.004f) : ((kLoopDuration - t < 0.004f) ? ((kLoopDuration - t) / 0.004f) : 1.0f);
            pcm[i] = floatToPcm16((bass + pad + drums + lead) * edge);
        }

        gameplayMusicWav_ = buildWavFromPcm16(pcm, kNumSamples, kSampleRate, gameplayMusicWavBytes_);
        gameplayMusic_ = LoadMusicStreamFromMemory(".wav", gameplayMusicWav_, gameplayMusicWavBytes_);
        gameplayMusic_.looping = true;
        gameplayMusicLoaded_ = (gameplayMusic_.ctxData != nullptr);
        if (gameplayMusicLoaded_) {
            SetMusicVolume(gameplayMusic_, 0.30f);
        }
    }

    delete[] pcm;
}

void AudioManager::setMusicTrack(MusicTrack track) {
    if (!ready_ || track == currentTrack_) {
        return;
    }

    if (currentTrack_ == MusicTrack::MainMenu && menuMusicLoaded_) {
        StopMusicStream(menuMusic_);
    } else if (currentTrack_ == MusicTrack::Gameplay && gameplayMusicLoaded_) {
        StopMusicStream(gameplayMusic_);
    }

    currentTrack_ = track;
    if (currentTrack_ == MusicTrack::MainMenu && menuMusicLoaded_) {
        PlayMusicStream(menuMusic_);
    } else if (currentTrack_ == MusicTrack::Gameplay && gameplayMusicLoaded_) {
        PlayMusicStream(gameplayMusic_);
    }
}

void AudioManager::toggleMute() {
    muted_ = !muted_;
    if (ready_) {
        SetMasterVolume(muted_ ? 0.0f : 0.85f);
    }
}

void AudioManager::update(float deltaTime, bool ducked) {
    if (!ready_) {
        return;
    }

    for (int i = 0; i < kSfxCount; ++i) {
        if (cooldownTimer_[i] > 0.0f) {
            cooldownTimer_[i] = std::max(0.0f, cooldownTimer_[i] - deltaTime);
        }
    }

    const float targetVol = muted_ ? 0.0f : (ducked ? 0.14f : 0.32f);
    currentMusicVol_ += (targetVol - currentMusicVol_) * std::min(1.0f, deltaTime * 6.0f);

    if (currentTrack_ == MusicTrack::MainMenu && menuMusicLoaded_) {
        SetMusicVolume(menuMusic_, currentMusicVol_);
        UpdateMusicStream(menuMusic_);
    } else if (currentTrack_ == MusicTrack::Gameplay && gameplayMusicLoaded_) {
        SetMusicVolume(gameplayMusic_, currentMusicVol_);
        UpdateMusicStream(gameplayMusic_);
    }
}

void AudioManager::playSfx(SfxId id, float volume, float pitchJitter) {
    if (!ready_ || muted_) {
        return;
    }

    const int idx = static_cast<int>(id);
    if (idx < 0 || idx >= kSfxCount || !sfxLoaded_[idx]) {
        return;
    }
    if (cooldownTimer_[idx] > 0.0f) {
        return;
    }

    cooldownTimer_[idx] = minCooldown_[idx];
    const int voiceIdx = nextVoice_[idx];
    nextVoice_[idx] = (nextVoice_[idx] + 1) % kVoicesPerSfx;

    Sound& voice = voicePool_[idx][voiceIdx];
    float pitch = 1.0f;
    if (pitchJitter > 0.0f) {
        rngState_ = rngState_ * 1664525u + 1013904223u;
        const float u = (static_cast<float>((rngState_ >> 16) & 0xFFFFu) / 32767.5f) - 1.0f;
        pitch = std::clamp(1.0f + u * pitchJitter, 0.7f, 1.4f);
    }
    SetSoundPitch(voice, pitch);
    SetSoundVolume(voice, std::clamp(baseVolume_[idx] * volume, 0.0f, 1.0f));
    PlaySound(voice);
}

} // namespace game::audio
