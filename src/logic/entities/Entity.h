#pragma once

#include "raylib.h"

namespace game::entities {

/**
 * @brief Abstract base class for all 2.5D world objects (towers, enemies, projectiles).
 */
class Entity {
public:
    /**
     * @brief Constructs an active entity at @p position with sprite footprint @p width x @p height.
     * @param position World coordinate in 1920x1080 virtual viewport space.
     * @param width Rendered width in pixels.
     * @param height Rendered height in pixels.
     */
    Entity(Vector2 position = {0.0f, 0.0f}, float width = 0.0f, float height = 0.0f)
        : position_(position), width_(width), height_(height) {}

    virtual ~Entity() = default;

    /**
     * @brief Advances entity simulation state for the current frame.
     * @param deltaTime Elapsed frame time in seconds.
     */
    virtual void update(float deltaTime) = 0;

    /**
     * @brief Draws the entity into the 1920x1080 virtual viewport.
     */
    virtual void render() const = 0;

    /**
     * @brief Returns bottom-center Y screen coordinate used by Painter's Algorithm sorting.
     * @return Bottom Y coordinate for 2.5D depth ordering.
     */
    virtual float getSortY() const { return position_.y + height_ * 0.5f; }

    Vector2 getPosition() const { return position_; }
    void setPosition(Vector2 position) { position_ = position; }

    float getWidth() const { return width_; }
    float getHeight() const { return height_; }

    bool isActive() const { return active_; }
    void destroy() { active_ = false; }

protected:
    Vector2 position_{0.0f, 0.0f};
    float width_{0.0f};
    float height_{0.0f};
    bool active_{true};
};

} // namespace game::entities
