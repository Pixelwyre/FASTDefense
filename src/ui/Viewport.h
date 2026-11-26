#pragma once

#include "raylib.h"

#include <algorithm>

namespace game::ui {

/**
 * @brief Fixed 1080p (16:9) virtual viewport utility so all game logic and rendering
 * operate in 1920x1080 space regardless of window size or fullscreen state.
 */
struct Viewport {
    static constexpr int kWidth = 1920;
    static constexpr int kHeight = 1080;
    static constexpr float kWidthF = 1920.0f;
    static constexpr float kHeightF = 1080.0f;

    /**
     * @brief Computes the largest centered 16:9 destination rectangle inside the current window.
     * @return Letterboxed/pillarboxed destination rectangle in physical screen coordinates.
     */
    static Rectangle destinationRect() {
        const float screenW = static_cast<float>(GetScreenWidth());
        const float screenH = static_cast<float>(GetScreenHeight());
        if (screenW <= 0.0f || screenH <= 0.0f) {
            return {0.0f, 0.0f, kWidthF, kHeightF};
        }

        const float scale = std::min(screenW / kWidthF, screenH / kHeightF);
        const float destW = kWidthF * scale;
        const float destH = kHeightF * scale;
        const float destX = (screenW - destW) * 0.5f;
        const float destY = (screenH - destH) * 0.5f;
        return {destX, destY, destW, destH};
    }

    /**
     * @brief Converts physical window coordinates into fixed 1920x1080 virtual viewport coordinates.
     * @param screenPos Point in physical window coordinates (e.g. from GetMousePosition()).
     * @return Corresponding point in 1920x1080 virtual coordinates.
     */
    static Vector2 screenToVirtual(Vector2 screenPos) {
        const Rectangle dest = destinationRect();
        if (dest.width <= 0.0f || dest.height <= 0.0f) {
            return {0.0f, 0.0f};
        }
        return {
            (screenPos.x - dest.x) * (kWidthF / dest.width),
            (screenPos.y - dest.y) * (kHeightF / dest.height)
        };
    }
};

} // namespace game::ui
