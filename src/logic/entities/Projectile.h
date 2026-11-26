#pragma once

#include "logic/entities/Enemy.h"
#include "logic/entities/Entity.h"

namespace game::entities {

/**
 * @brief Projectile visual and payload archetypes fired by defensive towers.
 */
enum class ProjectileType {
    Bullet,         ///< Fast single-target projectile from NormalTower.
    FrostShard,     ///< Chilling projectile from IceTower applying movement slow.
    LightningArc,   ///< High-voltage bolt from TeslaTower applying stun.
    ArtilleryShell  ///< Heavy explosive shell from ArtilleryTower dealing AoE splash damage.
};

/**
 * @brief In-flight projectile managed inside a DoublyLinkedList for O(1) collision removal.
 */
class Projectile : public Entity {
public:
    /**
     * @brief Constructs a projectile fired from @p origin toward @p target.
     * @param type Projectile archetype.
     * @param origin Starting world coordinate.
     * @param target Pointer to the tracked target enemy (non-owning).
     * @param speed Travel speed in pixels/second.
     * @param damage Direct or splash damage inflicted on impact.
     * @param splashRadius Area-of-effect radius in pixels (0 for single-target).
     * @param slowFactor Movement speed multiplier on hit (1.0f = no slow).
     * @param slowDuration Slow effect duration in seconds.
     * @param stunDuration Stun duration in seconds (0.0f = no stun).
     */
    Projectile(ProjectileType type,
               Vector2 origin,
               Enemy* target,
               float speed,
               float damage,
               float splashRadius = 0.0f,
               float slowFactor = 1.0f,
               float slowDuration = 0.0f,
               float stunDuration = 0.0f)
        : Entity(origin, 16.0f, 16.0f),
          type_(type),
          target_(target),
          lastKnownTargetPos_(target ? target->getPosition() : origin),
          speed_(speed),
          damage_(damage),
          splashRadius_(splashRadius),
          slowFactor_(slowFactor),
          slowDuration_(slowDuration),
          stunDuration_(stunDuration) {}

    ~Projectile() override = default;

    void update(float deltaTime) override;
    void render() const override;

    ProjectileType getType() const { return type_; }
    Enemy* getTarget() const { return target_; }
    void clearTarget() { target_ = nullptr; }

    float getDamage() const { return damage_; }
    float getSplashRadius() const { return splashRadius_; }
    float getSlowFactor() const { return slowFactor_; }
    float getSlowDuration() const { return slowDuration_; }
    float getStunDuration() const { return stunDuration_; }
    bool hasImpacted() const { return impacted_; }

protected:
    ProjectileType type_;
    Enemy* target_{nullptr};
    Vector2 lastKnownTargetPos_{0.0f, 0.0f};
    float speed_{450.0f};
    float damage_{20.0f};
    float splashRadius_{0.0f};
    float slowFactor_{1.0f};
    float slowDuration_{0.0f};
    float stunDuration_{0.0f};
    bool impacted_{false};
};

} // namespace game::entities
