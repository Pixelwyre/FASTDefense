#include "logic/entities/Enemy.h"

#include "ui/GameAssets.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace game::entities {
namespace {

float vecDistance(Vector2 a, Vector2 b) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace

void Enemy::setPath(dsa::DynamicSafeArray<unsigned int>&& path,
                    dsa::DynamicSafeArray<Vector2>&& waypoints) {
    path_ = std::move(path);
    waypoints_ = std::move(waypoints);
    pathIndex_ = waypoints_.getSize() > 1 ? 1 : 0;
    recomputeRemainingDistance();
}

unsigned int Enemy::getCurrentWaypointVertex() const {
    if (path_.empty()) {
        return 0;
    }
    const unsigned int idx = pathIndex_ < path_.getSize() ? pathIndex_ : (path_.getSize() - 1);
    return path_[idx];
}

void Enemy::recomputeRemainingDistance() {
    if (waypoints_.empty() || pathIndex_ >= waypoints_.getSize()) {
        distanceToGoal_ = 0.0f;
        return;
    }

    float total = vecDistance(position_, waypoints_[pathIndex_]);
    for (unsigned int i = pathIndex_; i + 1 < waypoints_.getSize(); ++i) {
        total += vecDistance(waypoints_[i], waypoints_[i + 1]);
    }
    distanceToGoal_ = total;
}

void Enemy::takeDamage(float amount) {
    if (!active_ || amount <= 0.0f) {
        return;
    }
    hp_ -= amount;
    hitFlashTimer_ = 0.10f;
    if (hp_ <= 0.0f) {
        hp_ = 0.0f;
        active_ = false;
    }
}

void Enemy::applySlow(float slowFactor, float duration) {
    if (slowFactor < slowMultiplier_ || slowTimer_ <= 0.0f) {
        slowMultiplier_ = std::clamp(slowFactor, 0.25f, 1.0f);
    }
    slowTimer_ = std::max(slowTimer_, duration);
}

void Enemy::applyStun(float duration) {
    stunTimer_ = std::max(stunTimer_, duration);
}

void Enemy::update(float deltaTime) {
    if (!active_) {
        return;
    }

    if (hitFlashTimer_ > 0.0f) {
        hitFlashTimer_ = std::max(0.0f, hitFlashTimer_ - deltaTime);
    }

    if (slowTimer_ > 0.0f) {
        slowTimer_ -= deltaTime;
        if (slowTimer_ <= 0.0f) {
            slowTimer_ = 0.0f;
            slowMultiplier_ = 1.0f;
        }
    }

    if (stunTimer_ > 0.0f) {
        stunTimer_ = std::max(0.0f, stunTimer_ - deltaTime);
        animState_ = EnemyAnimState::Idle;
        return;
    }

    if (waypoints_.empty() || pathIndex_ >= waypoints_.getSize()) {
        reachedGoal_ = true;
        animState_ = EnemyAnimState::Attack;
        active_ = false;
        distanceToGoal_ = 0.0f;
        return;
    }

    animState_ = EnemyAnimState::Run;
    animTimer_ += deltaTime;

    float remainingMove = baseSpeed_ * slowMultiplier_ * deltaTime;
    while (remainingMove > 0.0f && pathIndex_ < waypoints_.getSize()) {
        const Vector2 target = waypoints_[pathIndex_];
        const float dx = target.x - position_.x;
        const float dy = target.y - position_.y;
        const float dist = std::sqrt(dx * dx + dy * dy);

        if (std::fabs(dx) > 1.0f) {
            facingLeft_ = (dx < 0.0f);
        }

        if (dist <= remainingMove) {
            position_ = target;
            remainingMove -= dist;
            ++pathIndex_;
        } else {
            position_.x += (dx / dist) * remainingMove;
            position_.y += (dy / dist) * remainingMove;
            remainingMove = 0.0f;
        }
    }

    if (pathIndex_ >= waypoints_.getSize()) {
        reachedGoal_ = true;
        animState_ = EnemyAnimState::Attack;
        active_ = false;
        distanceToGoal_ = 0.0f;
    } else {
        recomputeRemainingDistance();
    }
}

void Enemy::render() const {
    if (!active_) {
        return;
    }

    // Ground shadow
    DrawEllipse(
        static_cast<int>(position_.x),
        static_cast<int>(position_.y + height_ * 0.40f),
        width_ * 0.34f,
        height_ * 0.11f,
        {0, 0, 0, 95}
    );

    // Status aura rings under feet
    if (isSlowed()) {
        DrawCircleLines(static_cast<int>(position_.x), static_cast<int>(position_.y + height_ * 0.34f), 28.0f, {90, 210, 255, 210});
    }
    if (isStunned()) {
        DrawCircleLines(static_cast<int>(position_.x), static_cast<int>(position_.y), 36.0f, {255, 235, 80, 230});
    }

    Color tint = WHITE;
    if (hitFlashTimer_ > 0.0f) {
        tint = {255, 165, 165, 255};
    } else if (isStunned()) {
        tint = {255, 245, 160, 255};
    } else if (isSlowed()) {
        tint = {150, 225, 255, 255};
    }

    const Texture2D* frame = nullptr;
    if (spriteSet_) {
        if (animState_ == EnemyAnimState::Idle) {
            frame = &spriteSet_->idle;
        } else if (animState_ == EnemyAnimState::Attack) {
            frame = &spriteSet_->attack;
        } else {
            const int step = static_cast<int>(animTimer_ / 0.18f) % 2;
            frame = (step == 0) ? &spriteSet_->run1 : &spriteSet_->run2;
        }
    }

    if (frame && frame->id != 0) {
        const float srcW = facingLeft_ ? -static_cast<float>(frame->width) : static_cast<float>(frame->width);
        const Rectangle src{0.0f, 0.0f, srcW, static_cast<float>(frame->height)};
        const Rectangle dest{
            position_.x - width_ * 0.5f,
            position_.y - height_ * 0.5f,
            width_,
            height_
        };
        DrawTexturePro(*frame, src, dest, {0.0f, 0.0f}, 0.0f, tint);
    } else {
        DrawCircleV(position_, 20.0f, RED);
    }

    // Health bar
    const float barW = width_ * 0.65f;
    const float barH = 8.0f;
    const float barX = position_.x - barW * 0.5f;
    const float barY = position_.y - height_ * 0.56f;
    const float hpRatio = std::clamp(hp_ / maxHp_, 0.0f, 1.0f);

    DrawRectangle(static_cast<int>(barX - 1.0f), static_cast<int>(barY - 1.0f), static_cast<int>(barW + 2.0f), static_cast<int>(barH + 2.0f), {18, 18, 22, 230});
    DrawRectangle(static_cast<int>(barX), static_cast<int>(barY), static_cast<int>(barW), static_cast<int>(barH), {70, 24, 24, 230});
    const Color barColor = hpRatio > 0.5f ? Color{68, 212, 92, 255} : (hpRatio > 0.25f ? Color{245, 185, 50, 255} : Color{230, 60, 50, 255});
    DrawRectangle(static_cast<int>(barX), static_cast<int>(barY), static_cast<int>(barW * hpRatio), static_cast<int>(barH), barColor);
}

} // namespace game::entities
