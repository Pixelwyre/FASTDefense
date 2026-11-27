#pragma once

#include "logic/dsa/structures/DynamicSafeArray.h"
#include "logic/entities/Entity.h"

namespace game::ui {
struct EnemySpriteSet;
}

namespace game::entities {

/**
 * @brief Enemy archetypes supported across FAST Defense stages.
 */
enum class EnemyType {
    Normal,     ///< Balanced speed and HP (PC-tower unit).
    Strider,    ///< High movement speed, low HP rusher/flanker.
    Juggernaut  ///< Low movement speed, heavy armored tank.
};

/**
 * @brief Animation clip state matching exported 4-frame enemy sprite sheets.
 */
enum class EnemyAnimState {
    Idle,
    Run,
    Attack
};

/**
 * @brief Abstract base class for campus-invading enemies following graph waypoint paths.
 */
class Enemy : public Entity {
public:
    /**
     * @brief Constructs an enemy with base combat, movement, and economy attributes.
     * @param type Enemy archetype identifier.
     * @param position Initial spawn coordinate in 1920x1080 space.
     * @param maxHp Maximum health points.
     * @param baseSpeed Un-debuffed movement speed in pixels/second.
     * @param goldReward Gold granted to the player on defeat.
     * @param breachDamage Lives deducted if the enemy reaches the objective.
     * @param width Rendered sprite width in pixels.
     * @param height Rendered sprite height in pixels.
     */
    Enemy(EnemyType type,
          Vector2 position,
          float maxHp,
          float baseSpeed,
          int goldReward,
          int breachDamage,
          float width,
          float height)
        : Entity(position, width, height),
          type_(type),
          maxHp_(maxHp),
          hp_(maxHp),
          baseSpeed_(baseSpeed),
          goldReward_(goldReward),
          breachDamage_(breachDamage) {}

    ~Enemy() override = default;

    void update(float deltaTime) override;
    void render() const override;

    /**
     * @brief Applies incoming damage and marks the enemy inactive if HP reaches zero.
     * @param amount Positive damage value.
     */
    virtual void takeDamage(float amount);

    /**
     * @brief Applies a movement slow multiplier (from Ice Tower) for @p duration seconds.
     * @param slowFactor Speed multiplier in (0, 1].
     * @param duration Slow duration in seconds.
     */
    virtual void applySlow(float slowFactor, float duration);

    /**
     * @brief Stuns the enemy in place (from Tesla Tower) for @p duration seconds.
     * @param duration Stun duration in seconds (1.0s - 1.5s).
     */
    virtual void applyStun(float duration);

    /**
     * @brief Assigns a computed graph waypoint sequence and matching world positions.
     * @param path Ordered array of navigation vertex IDs from current node to objective.
     * @param waypoints World coordinates in 1920x1080 space matching @p path.
     */
    virtual void setPath(dsa::DynamicSafeArray<unsigned int>&& path,
                         dsa::DynamicSafeArray<Vector2>&& waypoints);

    void setSpriteSet(const game::ui::EnemySpriteSet* sprites) { spriteSet_ = sprites; }
    void scaleHealth(float multiplier) {
        if (multiplier > 0.0f) {
            maxHp_ *= multiplier;
            hp_ = maxHp_;
        }
    }
    void scaleSpeed(float multiplier) {
        if (multiplier > 0.0f) {
            baseSpeed_ *= multiplier;
        }
    }
    void setBreachDamage(int dmg) {
        if (dmg > 0) {
            breachDamage_ = dmg;
        }
    }

    EnemyType getType() const { return type_; }
    float getHp() const { return hp_; }
    float getMaxHp() const { return maxHp_; }
    float getBaseSpeed() const { return baseSpeed_; }
    int getGoldReward() const { return goldReward_; }
    int getBreachDamage() const { return breachDamage_; }
    float getDistanceToGoal() const { return distanceToGoal_; }
    bool hasReachedGoal() const { return reachedGoal_; }
    bool isStunned() const { return stunTimer_ > 0.0f; }
    bool isSlowed() const { return slowTimer_ > 0.0f; }
    EnemyAnimState getAnimState() const { return animState_; }
    unsigned int getCurrentWaypointVertex() const;

protected:
    void recomputeRemainingDistance();

    EnemyType type_;
    float maxHp_{100.0f};
    float hp_{100.0f};
    float baseSpeed_{80.0f};
    int goldReward_{15};
    int breachDamage_{1};

    float slowMultiplier_{1.0f};
    float slowTimer_{0.0f};
    float stunTimer_{0.0f};

    dsa::DynamicSafeArray<unsigned int> path_{};
    dsa::DynamicSafeArray<Vector2> waypoints_{};
    unsigned int pathIndex_{0};
    float distanceToGoal_{0.0f};
    bool reachedGoal_{false};
    bool facingLeft_{false};

    const game::ui::EnemySpriteSet* spriteSet_{nullptr};
    EnemyAnimState animState_{EnemyAnimState::Run};
    float animTimer_{0.0f};
    float hitFlashTimer_{0.0f};
};

/**
 * @brief Standard balanced enemy unit (retro PC-tower sprite set).
 */
class NormalEnemy : public Enemy {
public:
    explicit NormalEnemy(Vector2 spawnPos)
        : Enemy(EnemyType::Normal, spawnPos, 115.0f, 92.0f, 20, 1, 86.0f, 94.0f) {}
};

/**
 * @brief Fast, low-HP rusher/flanker enemy unit (fan-bot Strider sprite set).
 */
class StriderEnemy : public Enemy {
public:
    explicit StriderEnemy(Vector2 spawnPos)
        : Enemy(EnemyType::Strider, spawnPos, 68.0f, 155.0f, 15, 1, 82.0f, 98.0f) {}
};

/**
 * @brief Slow, heavily armored tank enemy unit (Juggernaut sprite set).
 */
class JuggernautEnemy : public Enemy {
public:
    explicit JuggernautEnemy(Vector2 spawnPos)
        : Enemy(EnemyType::Juggernaut, spawnPos, 430.0f, 52.0f, 45, 3, 110.0f, 116.0f) {}
};

} // namespace game::entities
