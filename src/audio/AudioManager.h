#pragma once

#include "raylib.h"

namespace game::audio {

/**
 * @brief Discrete sound effect identifiers synthesized procedurally at startup.
 */
enum class SfxId {
    MenuHover = 0,
    MenuClick,
    UiSelect,
    UiError,
    TowerPlace,
    TowerPlaceSpecial,
    TowerUndo,
    GoldCoin,
    FireNormal,
    FireIce,
    FireTesla,
    FireArtillery,
    EnemyHit,
    ArtilleryBlast,
    DeathNormal,
    DeathStrider,
    DeathJuggernaut,
    GateBreach,
    WaveStart,
    StageTransition,
    GameOver,
    Count
};

/**
 * @brief Seamless looping music + ambient soundtracks.
 */
enum class MusicTrack {
    None = 0,
    MainMenu,
    Gameplay
};

/**
 * @brief Zero-STL procedural audio engine synthesizing all SFX, ambience, and looping music in memory.
 */
class AudioManager {
public:
    AudioManager() = default;
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    /**
     * @brief Initializes the raylib audio device, synthesizes SFX/music, and builds polyphonic aliases.
     */
    void init();

    /**
     * @brief Unloads all sound aliases, base sounds, music streams, raw WAV buffers, and closes audio device.
     */
    void unload();

    /**
     * @brief Advances active music streams, volume ducking, and anti-spam SFX cooldown timers.
     * @param deltaTime Frame delta time in seconds.
     * @param ducked True when paused or during calm intermission setup to soften music volume.
     */
    void update(float deltaTime, bool ducked);

    /**
     * @brief Plays an SFX with cooldown gating, polyphonic voice rotation, and subtle pitch variation.
     */
    void playSfx(SfxId id, float volume = 1.0f, float pitchJitter = 0.0f);

    /**
     * @brief Switches the active looping background music + ambient track.
     */
    void setMusicTrack(MusicTrack track);

    /**
     * @brief Toggles global audio mute on/off.
     */
    void toggleMute();

    bool isMuted() const { return muted_; }
    bool isReady() const { return ready_; }

private:
    static constexpr int kSfxCount = static_cast<int>(SfxId::Count);
    static constexpr int kVoicesPerSfx = 4;

    void synthesizeAllSfx();
    void synthesizeMusicTracks();
    void loadSfxPcm(SfxId id, const short* samples, int numSamples, float cooldownSec, float defaultVolume);

    bool ready_{false};
    bool muted_{false};
    MusicTrack currentTrack_{MusicTrack::None};
    float currentMusicVol_{0.36f};
    unsigned int rngState_{0x9E3779B9u};

    Sound baseSounds_[kSfxCount]{};
    Sound voicePool_[kSfxCount][kVoicesPerSfx]{};
    int nextVoice_[kSfxCount]{};
    float cooldownTimer_[kSfxCount]{};
    float minCooldown_[kSfxCount]{};
    float baseVolume_[kSfxCount]{};
    bool sfxLoaded_[kSfxCount]{};

    unsigned char* menuMusicWav_{nullptr};
    int menuMusicWavBytes_{0};
    Music menuMusic_{};
    bool menuMusicLoaded_{false};

    unsigned char* gameplayMusicWav_{nullptr};
    int gameplayMusicWavBytes_{0};
    Music gameplayMusic_{};
    bool gameplayMusicLoaded_{false};
};

} // namespace game::audio
