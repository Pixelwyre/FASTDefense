#include "logic/entities/Tower.h"

#include "logic/dsa/structures/PriorityQueue.h"

#include <algorithm>
#include <cmath>

namespace game::entities {
namespace {

struct TargetCandidate {
    int ccTier;           ///< Higher tier (1) spreads Ice slow / Tesla stun onto un-CC'd threats first.
    float priorityScore;  ///< Higher score is prioritized at the top of the Max-Heap.
    Enemy* enemy;

    bool operator<(const TargetCandidate& other) const {
        if (ccTier != other.ccTier) {
            return ccTier < other.ccTier;
        }
        return priorityScore < other.priorityScore;
    }
};

float computeSmartRiskScore(const Enemy* enemy) {
    const float dist = std::max(0.0f, enemy->getDistanceToGoal());
    const float closenessScore = std::max(0.0f, 1800.0f - dist) * 0.14f;

    // Gate-breach emergency surge: overrides distant Juggernauts when any enemy nears the gate
    float breachEmergency = 0.0f;
    if (dist < 320.0f) {
        breachEmergency = std::pow((320.0f - dist) / 320.0f, 1.5f) * 1400.0f;
    }

    const float hpScore = std::min(260.0f, std::sqrt(std::max(1.0f, enemy->getHp())) * 7.5f);
    const float dmgScore = static_cast<float>(enemy->getBreachDamage()) * 45.0f;

    float typeBonus = 15.0f;
    if (enemy->getType() == EnemyType::Juggernaut) {
        typeBonus = 90.0f;
    } else if (enemy->getType() == EnemyType::Strider) {
        typeBonus = 35.0f;
    }

    return closenessScore + breachEmergency + hpScore + dmgScore + typeBonus;
}

Vector2 muzzlePosition(Vector2 padCenter, float towerHeight) {
    return {padCenter.x, padCenter.y - towerHeight * 0.65f};
}

} // namespace

const char* Tower::getPriorityShortName(TargetPriority priority) {
    switch (priority) {
    case TargetPriority::SmartRisk:
        return "SMART";
    case TargetPriority::ClosestToGoal:
        return "FIRST";
    case TargetPriority::FurthestFromGoal:
        return "LAST";
    case TargetPriority::HighestHp:
        return "STRONG";
    }
    return "SMART";
}

const char* Tower::getPriorityDescription(TargetPriority priority) {
    switch (priority) {
    case TargetPriority::SmartRisk:
        return "Risk points: Gate proximity + HP + type";
    case TargetPriority::ClosestToGoal:
        return "Attacks enemy closest to the objective";
    case TargetPriority::FurthestFromGoal:
        return "Attacks enemy furthest from the objective";
    case TargetPriority::HighestHp:
        return "Focuses highest-HP & boss enemies";
    }
    return "";
}

int Tower::getBasePriceForType(TowerType type) {
    switch (type) {
    case TowerType::Normal:
        return 70;
    case TowerType::Ice:
        return 110;
    case TowerType::Tesla:
        return 150;
    case TowerType::Artillery:
        return 160;
    }
    return 70;
}

float Tower::getRangeForType(TowerType type) {
    switch (type) {
    case TowerType::Normal:
        return 285.0f;
    case TowerType::Ice:
        return 275.0f;
    case TowerType::Tesla:
        return 300.0f;
    case TowerType::Artillery:
        return 340.0f;
    }
    return 285.0f;
}

void Tower::update(float deltaTime) {
    if (cooldownTimer_ > 0.0f) {
        cooldownTimer_ = std::max(0.0f, cooldownTimer_ - deltaTime);
    }
}

void Tower::renderRangeIndicator() const {
    Color fillColor{45, 170, 226, 28};
    Color ringColor{45, 170, 226, 170};
    if (type_ == TowerType::Ice) {
        fillColor = {110, 225, 255, 32};
        ringColor = {110, 225, 255, 185};
    } else if (type_ == TowerType::Tesla) {
        fillColor = {255, 209, 59, 28};
        ringColor = {255, 209, 59, 185};
    } else if (type_ == TowerType::Artillery) {
        fillColor = {240, 105, 55, 28};
        ringColor = {240, 105, 55, 185};
    }

    const float rx = getRangeX();
    const float ry = getRangeY();
    DrawEllipse(static_cast<int>(position_.x), static_cast<int>(position_.y), rx, ry, fillColor);
    DrawEllipseLines(static_cast<int>(position_.x), static_cast<int>(position_.y), rx, ry, ringColor);
}

void Tower::render() const {
    if (!active_) {
        return;
    }

    if (sprite_ && sprite_->id != 0) {
        const float aspect = static_cast<float>(sprite_->width) / static_cast<float>(sprite_->height);
        const float drawH = height_;
        const float drawW = drawH * aspect;
        const Rectangle src{0.0f, 0.0f, static_cast<float>(sprite_->width), static_cast<float>(sprite_->height)};
        const Rectangle dest{
            position_.x - drawW * 0.5f,
            position_.y + 18.0f - drawH,
            drawW,
            drawH
        };
        DrawTexturePro(*sprite_, src, dest, {0.0f, 0.0f}, 0.0f, powered_ ? WHITE : Color{140, 140, 140, 255});
    } else {
        DrawCircleV(position_, 28.0f, BLUE);
    }
}

Enemy* Tower::acquireTarget(const dsa::DoublyLinkedList<Enemy*>& activeEnemies) const {
    if (!powered_) {
        return nullptr;
    }

    // Max-Heap Priority Queue (MinHeap = false) extracts highest risk/priority target in O(1)
    dsa::PriorityQueue<TargetCandidate, false> pq;
    const float rx = getRangeX();
    const float ry = getRangeY();

    for (auto* node = activeEnemies.getHead(); node != nullptr; node = node->next) {
        Enemy* enemy = node->data;
        if (!enemy || !enemy->isActive()) {
            continue;
        }
        const Vector2 epos = enemy->getPosition();
        const float nx = (epos.x - position_.x) / rx;
        const float ny = (epos.y - position_.y) / ry;
        if (nx * nx + ny * ny > 1.0f) {
            continue;
        }

        float score = 0.0f;
        switch (priority_) {
        case TargetPriority::SmartRisk:
            score = computeSmartRiskScore(enemy);
            break;
        case TargetPriority::ClosestToGoal:
            score = -enemy->getDistanceToGoal();
            break;
        case TargetPriority::FurthestFromGoal:
            score = enemy->getDistanceToGoal();
            break;
        case TargetPriority::HighestHp:
            score = enemy->getHp() * 10.0f + static_cast<float>(enemy->getBreachDamage()) * 100.0f;
            break;
        }

        // Smart CC spreading: prioritize un-slowed (Ice) or un-stunned (Tesla) enemies first,
        // while never ignoring an enemy about to breach the gate (< 130px) in SmartRisk mode.
        int ccTier = 0;
        const bool imminentBreach = (priority_ == TargetPriority::SmartRisk && enemy->getDistanceToGoal() < 130.0f);
        if (type_ == TowerType::Ice) {
            ccTier = (!enemy->isSlowed() || imminentBreach) ? 1 : 0;
        } else if (type_ == TowerType::Tesla) {
            ccTier = (!enemy->isStunned() || imminentBreach) ? 1 : 0;
        }

        pq.push(TargetCandidate{ccTier, score, enemy});
    }

    return pq.empty() ? nullptr : pq.top().enemy;
}

Projectile* NormalTower::fireAt(Enemy* target) {
    cooldownTimer_ = fireInterval_;
    return new Projectile(ProjectileType::Bullet, muzzlePosition(position_, height_), target, 760.0f, damage_);
}

Projectile* IceTower::fireAt(Enemy* target) {
    cooldownTimer_ = fireInterval_;
    return new Projectile(
        ProjectileType::FrostShard,
        muzzlePosition(position_, height_),
        target,
        540.0f,
        damage_,
        0.0f,
        slowFactor_,
        slowDuration_,
        0.0f
    );
}

Projectile* TeslaTower::fireAt(Enemy* target) {
    cooldownTimer_ = fireInterval_;
    return new Projectile(
        ProjectileType::LightningArc,
        muzzlePosition(position_, height_),
        target,
        920.0f,
        damage_,
        0.0f,
        1.0f,
        0.0f,
        stunDuration_
    );
}

Projectile* ArtilleryTower::fireAt(Enemy* target) {
    cooldownTimer_ = fireInterval_;
    return new Projectile(
        ProjectileType::ArtilleryShell,
        muzzlePosition(position_, height_),
        target,
        420.0f,
        damage_,
        splashRadius_,
        1.0f,
        0.0f,
        0.0f
    );
}

} // namespace game::entities
