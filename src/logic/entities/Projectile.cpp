#include "logic/entities/Projectile.h"

#include <cmath>

namespace game::entities {

void Projectile::update(float deltaTime) {
    if (!active_ || impacted_) {
        return;
    }

    if (target_ && target_->isActive()) {
        lastKnownTargetPos_ = target_->getPosition();
    } else {
        target_ = nullptr;
    }

    const float dx = lastKnownTargetPos_.x - position_.x;
    const float dy = lastKnownTargetPos_.y - position_.y;
    const float dist = std::sqrt(dx * dx + dy * dy);
    const float step = speed_ * deltaTime;

    if (dist <= step || dist < 6.0f) {
        position_ = lastKnownTargetPos_;
        impacted_ = true;
        return;
    }

    position_.x += (dx / dist) * step;
    position_.y += (dy / dist) * step;
}

void Projectile::render() const {
    if (!active_) {
        return;
    }

    switch (type_) {
    case ProjectileType::Bullet:
        DrawCircleV(position_, 7.0f, {25, 25, 25, 255});
        DrawCircleV(position_, 5.0f, {255, 215, 64, 255});
        break;
    case ProjectileType::FrostShard:
        DrawCircleV(position_, 9.0f, {20, 70, 120, 230});
        DrawCircleV(position_, 6.5f, {120, 235, 255, 255});
        break;
    case ProjectileType::LightningArc:
        DrawCircleV(position_, 10.0f, {45, 170, 255, 190});
        DrawCircleV(position_, 6.0f, {235, 250, 255, 255});
        break;
    case ProjectileType::ArtilleryShell:
        DrawCircleV(position_, 11.0f, {30, 25, 25, 255});
        DrawCircleV(position_, 8.0f, {245, 125, 40, 255});
        break;
    }
}

} // namespace game::entities
