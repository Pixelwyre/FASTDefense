#pragma once

namespace game::logic {

/**
 * @brief Top-level Finite State Machine phases for the 2-stage FAST Defense campaign.
 */
enum class GameplayPhase {
    Loading,
    MainMenu,
    About,
    Stage1Gate,
    IntermissionToStage2,  ///< 90-second setup countdown before Stage 2 waves begin.
    Stage2Campus,
    GameOverVictory,
    GameOverDefeat
};

/**
 * @brief Per-stage economy, lives, and pad metadata.
 */
struct StageConfig {
    int startingGold{250};
    int startingLives{20};
    float intermissionDuration{90.0f};
    unsigned int padCount{16};
};

} // namespace game::logic
