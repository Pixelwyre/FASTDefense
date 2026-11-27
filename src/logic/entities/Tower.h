#pragma once

#include "logic/dsa/structures/DoublyLinkedList.h"
#include "logic/entities/Enemy.h"
#include "logic/entities/Entity.h"
#include "logic/entities/Projectile.h"

namespace game::entities {

/**
 * @brief Defensive tower archetypes available on campus build pads.
 */
enum class TowerType {
    Normal,     ///< High fire rate, standard single-target damage.
    Ice,        ///< Slows enemies and raises graph edge traversal cost.
    Tesla,      ///< Stuns targets for 1.25s with electric arcs.
    Artillery   ///< Slow fire rate, heavy AoE splash cannon damage.
};

/**
 * @brief Priority rule used with PriorityQueue when selecting an enemy in range.
 */
enum class TargetPriority {
    SmartRisk,
    ClosestToGoal,
    FurthestFromGoal,
    HighestHp
};

/**
 * @brief Abstract base class for defensive towers wired to the campus MST power grid.
 */
class Tower : public Entity {
public:
    /**
     * @brief Constructs a defensive tower anchored on a fixed pad and connected to a power node.
     * @param type Tower archetype identifier.
     * @param position Pad center position in 1920x1080 space.
     * @param padId Index of the GridMap tower pad occupied by this tower.
     * @param powerNodeId Vertex ID inside PowerGrid's graph.
     * @param baseCost Base gold cost excluding MST wire surcharge.
     * @param totalCost Total gold paid (baseCost + MST wire cost) for Stack Undo refunds.
     * @param range Attack radius in pixels.
     * @param damage Damage per shot.
     * @param fireInterval Seconds between consecutive shots.
     * @param priority Target acquisition priority rule.
     */
    Tower(TowerType type,
          Vector2 position,
          int padId,
          unsigned int powerNodeId,
          int baseCost,
          int totalCost,
          float range,
          float damage,
          float fireInterval,
          TargetPriority priority)
        : Entity(position, 90.0f, 165.0f),
          type_(type),
          padId_(padId),
          powerNodeId_(powerNodeId),
          baseCost_(baseCost),
          totalCost_(totalCost),
          range_(range),
          damage_(damage),
          fireInterval_(fireInterval),
          priority_(priority) {}

    ~Tower() override = default;

    /**
     * @brief Advances firing cooldown timers for the current frame.
     * @param deltaTime Elapsed frame time in seconds.
     */
    void update(float deltaTime) override;

    /**
     * @brief Draws the tower sprite bottom-anchored on the pad.
     */
    void render() const override;

    /**
     * @brief Draws the tower's attack range ring when hovered or selected.
     */
    void renderRangeIndicator() const;

    /**
     * @brief Selects the highest-priority active enemy within range using PriorityQueue.
     * @param activeEnemies DoublyLinkedList of live enemies on the current stage.
     * @return Pointer to the selected target, or nullptr if no enemy is in range.
     */
    virtual Enemy* acquireTarget(const dsa::DoublyLinkedList<Enemy*>& activeEnemies) const;

    /**
     * @brief Spawns a tower-specific projectile aimed at @p target.
     * @param target Valid enemy target in range.
     * @return Heap-allocated Projectile to insert into the active projectile list.
     */
    virtual Projectile* fireAt(Enemy* target) = 0;

    /**
     * @brief Returns the human-readable archetype name for HUD tooltips.
     * @return Null-terminated display name.
     */
    virtual const char* getName() const = 0;

    static constexpr float kOvalHorizontalRatio = 1.45f;

    void setSprite(const Texture2D* sprite) { sprite_ = sprite; }
    void setPriority(TargetPriority priority) { priority_ = priority; }
    static const char* getPriorityShortName(TargetPriority priority);
    static const char* getPriorityDescription(TargetPriority priority);
    void applyPadBonuses(float rangeMult, float speedMult) {
        range_ *= rangeMult;
        if (speedMult > 0.0f) {
            fireInterval_ /= speedMult;
        }
    }
    static int getBasePriceForType(TowerType type);
    static float getRangeForType(TowerType type);

    TowerType getType() const { return type_; }
    int getPadId() const { return padId_; }
    unsigned int getPowerNodeId() const { return powerNodeId_; }
    int getBaseCost() const { return baseCost_; }
    int getTotalCost() const { return totalCost_; }
    float getRange() const { return range_; }
    float getRangeX() const { return range_ * kOvalHorizontalRatio; }
    float getRangeY() const { return range_; }
    float getDamage() const { return damage_; }
    float getFireInterval() const { return fireInterval_; }
    bool isReadyToFire() const { return cooldownTimer_ <= 0.0f; }
    bool isPowered() const { return powered_; }
    void setPowered(bool powered) { powered_ = powered; }
    TargetPriority getPriority() const { return priority_; }

protected:
    TowerType type_;
    int padId_{-1};
    unsigned int powerNodeId_{0};
    int baseCost_{0};
    int totalCost_{0};
    float range_{220.0f};
    float damage_{20.0f};
    float fireInterval_{1.0f};
    float cooldownTimer_{0.0f};
    bool powered_{true};
    TargetPriority priority_{TargetPriority::ClosestToGoal};
    const Texture2D* sprite_{nullptr};
};

/**
 * @brief Low-cost rapid-fire single-target turret (ideal for chaining MST power wires).
 */
class NormalTower : public Tower {
public:
    NormalTower(Vector2 pos, int padId, unsigned int powerNodeId, int totalCost)
        : Tower(TowerType::Normal, pos, padId, powerNodeId, 70, totalCost, 285.0f, 22.0f, 0.40f, TargetPriority::SmartRisk) {}

    Projectile* fireAt(Enemy* target) override;
    const char* getName() const override { return "High Speed Tower"; }
};

/**
 * @brief Utility tower that slows enemies and raises graph traversal costs for Dijkstra rerouting.
 */
class IceTower : public Tower {
public:
    IceTower(Vector2 pos, int padId, unsigned int powerNodeId, int totalCost)
        : Tower(TowerType::Ice, pos, padId, powerNodeId, 110, totalCost, 275.0f, 12.0f, 0.85f, TargetPriority::SmartRisk) {}

    Projectile* fireAt(Enemy* target) override;
    const char* getName() const override { return "Ice Tower"; }

    float getSlowFactor() const { return slowFactor_; }
    float getSlowDuration() const { return slowDuration_; }

private:
    float slowFactor_{0.50f};
    float slowDuration_{2.50f};
};

/**
 * @brief Precision control tower that stuns high-HP enemies for 1.25 seconds via electric arcs.
 */
class TeslaTower : public Tower {
public:
    TeslaTower(Vector2 pos, int padId, unsigned int powerNodeId, int totalCost)
        : Tower(TowerType::Tesla, pos, padId, powerNodeId, 150, totalCost, 300.0f, 40.0f, 1.45f, TargetPriority::SmartRisk) {}

    Projectile* fireAt(Enemy* target) override;
    const char* getName() const override { return "Tesla Tower"; }

    float getStunDuration() const { return stunDuration_; }

private:
    float stunDuration_{1.25f};
};

/**
 * @brief Heavy siege tower firing slow-cadence AoE splash shells against clustered waves.
 */
class ArtilleryTower : public Tower {
public:
    ArtilleryTower(Vector2 pos, int padId, unsigned int powerNodeId, int totalCost)
        : Tower(TowerType::Artillery, pos, padId, powerNodeId, 160, totalCost, 340.0f, 75.0f, 2.05f, TargetPriority::SmartRisk) {}

    Projectile* fireAt(Enemy* target) override;
    const char* getName() const override { return "Artillery Tower"; }

    float getSplashRadius() const { return splashRadius_; }

private:
    float splashRadius_{105.0f};
};

} // namespace game::entities
