#include "ui/Hud.h"

#include "ui/Viewport.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace game::ui {
namespace {

constexpr float kIdleAlpha = 0.75f;
constexpr float kActiveAlpha = 1.0f;

// Compact Top-Left HUD (ends cleanly at x=834, well clear of Stage 1 Main Gate HP bar)
constexpr Rectangle kTopHudBounds{224.0f, 14.0f, 610.0f, 48.0f};
constexpr Rectangle kStagePillRect{224.0f, 14.0f, 244.0f, 48.0f};
constexpr Rectangle kGoldPillRect{478.0f, 14.0f, 178.0f, 48.0f};
constexpr Rectangle kWavePillRect{666.0f, 14.0f, 168.0f, 48.0f};

// Compact Top-Right Audio Mute + Pause Cluster
constexpr Rectangle kTopRightClusterBounds{1746.0f, 14.0f, 130.0f, 62.0f};
constexpr Rectangle kMuteButtonRect{1746.0f, 17.0f, 56.0f, 56.0f};
constexpr Rectangle kPauseButtonRect{1814.0f, 14.0f, 62.0f, 62.0f};

// Sleek Compact Bottom Tower Bar
constexpr Rectangle kBottomBarRect{455.0f, 994.0f, 1010.0f, 74.0f};
constexpr Rectangle kTowerBtnRects[4] = {
    {469.0f, 1002.0f, 184.0f, 58.0f},
    {663.0f, 1002.0f, 184.0f, 58.0f},
    {857.0f, 1002.0f, 184.0f, 58.0f},
    {1051.0f, 1002.0f, 184.0f, 58.0f},
};
constexpr Rectangle kUndoButtonRect{1249.0f, 1002.0f, 202.0f, 58.0f};

constexpr Rectangle kSkipButtonRect{1060.0f, 78.0f, 250.0f, 42.0f};

// Pause / Defeat modal buttons (always full 1.0 opacity)
constexpr Rectangle kModalResumeRect{770.0f, 495.0f, 380.0f, 64.0f};
constexpr Rectangle kModalRestartRect{770.0f, 575.0f, 380.0f, 64.0f};
constexpr Rectangle kModalMenuRect{770.0f, 655.0f, 380.0f, 64.0f};

struct TowerBtnInfo {
    game::entities::TowerType type;
    const char* keyLabel;
    const char* name;
    int price;
    Color accent;
};

constexpr TowerBtnInfo kTowerButtons[4] = {
    {game::entities::TowerType::Normal, "1", "SPEED", 70, {255, 209, 59, 255}},
    {game::entities::TowerType::Ice, "2", "ICE", 110, {110, 225, 255, 255}},
    {game::entities::TowerType::Tesla, "3", "TESLA", 150, {255, 175, 50, 255}},
    {game::entities::TowerType::Artillery, "4", "MORTAR", 160, {235, 95, 60, 255}},
};

Color fadeColor(Color c, float factor) {
    c.a = static_cast<unsigned char>(std::clamp(static_cast<float>(c.a) * factor, 0.0f, 255.0f));
    return c;
}

void drawPanelBox(Rectangle rect, Color fill, Color border, float borderW = 2.0f, float alphaMult = 1.0f) {
    DrawRectangleRounded(rect, 0.20f, 8, fadeColor(fill, alphaMult));
    DrawRectangleRoundedLinesEx(rect, 0.20f, 8, borderW, fadeColor(border, alphaMult));
}

void drawPixelGoldCoin(Vector2 topLeft, int pixelSize, float alphaMult) {
    static const char* kCoinBitmap[9] = {
        "..OOOOO..",
        ".OGHHHGO.",
        "OGHHGGSGO",
        "OGHGGGSGO",
        "OGHGGGSGO",
        "OGGGGGSGO",
        "OGGGGGSGO",
        ".OGGGGGO.",
        "..OOOOO.."
    };
    const Color outline = fadeColor({112, 64, 8, 255}, alphaMult);
    const Color body = fadeColor({255, 206, 45, 255}, alphaMult);
    const Color shine = fadeColor({255, 248, 175, 255}, alphaMult);
    const Color slot = fadeColor({204, 134, 14, 255}, alphaMult);

    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 9; ++c) {
            const char ch = kCoinBitmap[r][c];
            if (ch == '.') continue;
            Color col = body;
            if (ch == 'O') col = outline;
            else if (ch == 'H') col = shine;
            else if (ch == 'S') col = slot;
            DrawRectangle(
                static_cast<int>(topLeft.x) + c * pixelSize,
                static_cast<int>(topLeft.y) + r * pixelSize,
                pixelSize,
                pixelSize,
                col
            );
        }
    }
}

void drawSpeakerIcon(Rectangle btn, bool muted, float alphaMult) {
    const float cx = btn.x + btn.width * 0.5f;
    const float cy = btn.y + btn.height * 0.5f - 4.0f;
    const Color col = fadeColor(muted ? Color{255, 120, 110, 255} : Color{230, 242, 255, 255}, alphaMult);

    // Speaker body + flared horn
    DrawRectangle(static_cast<int>(cx - 12.0f), static_cast<int>(cy - 5.0f), 7, 10, col);
    DrawTriangle(
        {cx - 6.0f, cy - 5.0f},
        {cx + 3.0f, cy - 11.0f},
        {cx + 3.0f, cy + 11.0f},
        col
    );
    DrawTriangle(
        {cx - 6.0f, cy - 5.0f},
        {cx + 3.0f, cy + 11.0f},
        {cx - 6.0f, cy + 5.0f},
        col
    );

    if (muted) {
        DrawLineEx({cx - 13.0f, cy + 11.0f}, {cx + 14.0f, cy - 11.0f}, 3.2f, fadeColor({255, 80, 70, 255}, alphaMult));
    } else {
        DrawRing({cx + 5.0f, cy}, 5.5f, 8.0f, -45.0f, 45.0f, 10, col);
        DrawRing({cx + 5.0f, cy}, 10.5f, 13.0f, -45.0f, 45.0f, 10, fadeColor(col, 0.85f));
    }
}

float distPointToRect(Vector2 p, Rectangle r) {
    const float dx = std::max(0.0f, std::max(r.x - p.x, p.x - (r.x + r.width)));
    const float dy = std::max(0.0f, std::max(r.y - p.y, p.y - (r.y + r.height)));
    return std::sqrt(dx * dx + dy * dy);
}

float computePredictiveClusterAlpha(Rectangle rect,
                                    Vector2 mouse,
                                    Vector2 predictedMouse,
                                    Vector2 velocity,
                                    float wakeTimer) {
    if (wakeTimer > 0.0f) {
        return kActiveAlpha;
    }

    const float dNow = distPointToRect(mouse, rect);
    const float dPred = distPointToRect(predictedMouse, rect);
    const float minDist = std::min(dNow, dPred);

    // Check if cursor is actively moving toward the UI cluster within a generous outer radar
    const Vector2 center{rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f};
    const Vector2 toCluster{center.x - mouse.x, center.y - mouse.y};
    const float distCenter = std::sqrt(toCluster.x * toCluster.x + toCluster.y * toCluster.y);
    const float speedSq = velocity.x * velocity.x + velocity.y * velocity.y;
    bool movingToward = false;
    if (distCenter > 1.0f && speedSq > 1600.0f) { // > 40 px/s deliberate motion
        const float dot = toCluster.x * velocity.x + toCluster.y * velocity.y;
        const float cosAngle = dot / (distCenter * std::sqrt(speedSq));
        movingToward = (cosAngle > 0.35f && dNow < 260.0f);
    }

    if (minDist <= 28.0f || movingToward) {
        return kActiveAlpha;
    }
    if (minDist >= 175.0f) {
        return kIdleAlpha;
    }

    const float t = 1.0f - (minDist - 28.0f) / (175.0f - 28.0f);
    const float smooth = t * t * (3.0f - 2.0f * t);
    return kIdleAlpha + (kActiveAlpha - kIdleAlpha) * smooth;
}

float approachAlpha(float current, float target, float deltaTime) {
    const float speed = (target > current) ? 12.0f : 5.5f;
    return current + (target - current) * std::min(1.0f, deltaTime * speed);
}

Rectangle computeTowerInspectorRect(Vector2 towerPos) {
    constexpr float kW = 368.0f;
    constexpr float kH = 114.0f;
    const float x = std::clamp(towerPos.x - kW * 0.5f, 20.0f, Viewport::kWidthF - kW - 20.0f);
    float y = towerPos.y - 196.0f;
    if (y < 74.0f) {
        y = towerPos.y + 42.0f;
    }
    y = std::clamp(y, 74.0f, Viewport::kHeightF - kH - 96.0f);
    return {x, y, kW, kH};
}

Rectangle computePriorityButtonRect(Rectangle panel, int idx) {
    constexpr float kBtnW = 81.0f;
    constexpr float kBtnH = 34.0f;
    constexpr float kGap = 6.0f;
    return {panel.x + 13.0f + static_cast<float>(idx) * (kBtnW + kGap), panel.y + 42.0f, kBtnW, kBtnH};
}

Rectangle computeInspectorCloseRect(Rectangle panel) {
    return {panel.x + panel.width - 34.0f, panel.y + 8.0f, 26.0f, 24.0f};
}

} // namespace

bool Hud::consumeHoverSoundTrigger() {
    const bool triggered = hoverSoundTriggered_;
    hoverSoundTriggered_ = false;
    return triggered;
}

bool Hud::isMouseOverHud(Vector2 virtualMouse, const HudViewState& state) const {
    if (state.paused ||
        state.phase == game::logic::GameplayPhase::GameOverVictory ||
        state.phase == game::logic::GameplayPhase::GameOverDefeat) {
        return true;
    }
    if (CheckCollisionPointRec(virtualMouse, kTopHudBounds) ||
        CheckCollisionPointRec(virtualMouse, kTopRightClusterBounds) ||
        CheckCollisionPointRec(virtualMouse, kBottomBarRect)) {
        return true;
    }
    if (state.hasSelectedTower &&
        CheckCollisionPointRec(virtualMouse, computeTowerInspectorRect(state.selectedTowerPos))) {
        return true;
    }
    if (state.phase == game::logic::GameplayPhase::IntermissionToStage2 &&
        CheckCollisionPointRec(virtualMouse, kSkipButtonRect)) {
        return true;
    }
    return false;
}

HudAction Hud::update(float deltaTime, Vector2 virtualMouse, const HudViewState& state) {
    prevHoveredButtonIndex_ = hoveredButtonIndex_;
    hoveredButtonIndex_ = -1;

    // 1. Smart predictive cursor tracking for 75% <-> 100% cluster opacity
    Vector2 velocity{0.0f, 0.0f};
    if (hasPrevMouse_ && deltaTime > 0.0005f) {
        velocity.x = std::clamp((virtualMouse.x - prevMouse_.x) / deltaTime, -2200.0f, 2200.0f);
        velocity.y = std::clamp((virtualMouse.y - prevMouse_.y) / deltaTime, -2200.0f, 2200.0f);
    }
    prevMouse_ = virtualMouse;
    hasPrevMouse_ = true;

    const Vector2 predictedMouse{virtualMouse.x + velocity.x * 0.14f, virtualMouse.y + velocity.y * 0.14f};
    bottomWakeTimer_ = std::max(0.0f, bottomWakeTimer_ - deltaTime);
    topWakeTimer_ = std::max(0.0f, topWakeTimer_ - deltaTime);
    topRightWakeTimer_ = std::max(0.0f, topRightWakeTimer_ - deltaTime);

    const float targetTop = computePredictiveClusterAlpha(kTopHudBounds, virtualMouse, predictedMouse, velocity, topWakeTimer_);
    const float targetBottom = computePredictiveClusterAlpha(kBottomBarRect, virtualMouse, predictedMouse, velocity, bottomWakeTimer_);
    const float targetTopRight = computePredictiveClusterAlpha(kTopRightClusterBounds, virtualMouse, predictedMouse, velocity, topRightWakeTimer_);

    topAlpha_ = approachAlpha(topAlpha_, targetTop, deltaTime);
    bottomAlpha_ = approachAlpha(bottomAlpha_, targetBottom, deltaTime);
    topRightAlpha_ = approachAlpha(topRightAlpha_, targetTopRight, deltaTime);

    // 2. Modals & Game Over interaction
    const bool isGameOver = (state.phase == game::logic::GameplayPhase::GameOverVictory ||
                             state.phase == game::logic::GameplayPhase::GameOverDefeat);

    if (isGameOver) {
        if (CheckCollisionPointRec(virtualMouse, kModalRestartRect)) hoveredButtonIndex_ = 11;
        else if (CheckCollisionPointRec(virtualMouse, kModalMenuRect)) hoveredButtonIndex_ = 12;

        if (hoveredButtonIndex_ >= 0 && hoveredButtonIndex_ != prevHoveredButtonIndex_) {
            hoverSoundTriggered_ = true;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hoveredButtonIndex_ == 11) return HudAction::RestartGame;
            if (hoveredButtonIndex_ == 12) return HudAction::ReturnToMenu;
        }
        return HudAction::None;
    }

    if (state.paused) {
        if (CheckCollisionPointRec(virtualMouse, kModalResumeRect)) hoveredButtonIndex_ = 10;
        else if (CheckCollisionPointRec(virtualMouse, kModalRestartRect)) hoveredButtonIndex_ = 11;
        else if (CheckCollisionPointRec(virtualMouse, kModalMenuRect)) hoveredButtonIndex_ = 12;

        if (hoveredButtonIndex_ >= 0 && hoveredButtonIndex_ != prevHoveredButtonIndex_) {
            hoverSoundTriggered_ = true;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hoveredButtonIndex_ == 10) return HudAction::TogglePause;
            if (hoveredButtonIndex_ == 11) return HudAction::RestartGame;
            if (hoveredButtonIndex_ == 12) return HudAction::ReturnToMenu;
        }
        return HudAction::None;
    }

    // 3. Keyboard hotkeys (wake corresponding HUD cluster briefly!)
    if (IsKeyPressed(KEY_ONE)) { bottomWakeTimer_ = 1.15f; return HudAction::SelectNormalTower; }
    if (IsKeyPressed(KEY_TWO)) { bottomWakeTimer_ = 1.15f; return HudAction::SelectIceTower; }
    if (IsKeyPressed(KEY_THREE)) { bottomWakeTimer_ = 1.15f; return HudAction::SelectTeslaTower; }
    if (IsKeyPressed(KEY_FOUR)) { bottomWakeTimer_ = 1.15f; return HudAction::SelectArtilleryTower; }
    if (IsKeyPressed(KEY_Z)) { bottomWakeTimer_ = 1.15f; return HudAction::UndoPlacement; }
    if (IsKeyPressed(KEY_M)) { topRightWakeTimer_ = 1.15f; return HudAction::ToggleMute; }
    if (IsKeyPressed(KEY_P)) { topRightWakeTimer_ = 1.15f; return HudAction::TogglePause; }
    if (state.phase == game::logic::GameplayPhase::IntermissionToStage2 && IsKeyPressed(KEY_SPACE)) {
        return HudAction::SkipIntermission;
    }

    // 4. Mouse hover + click checks
    if (state.hasSelectedTower) {
        const Rectangle inspector = computeTowerInspectorRect(state.selectedTowerPos);
        if (CheckCollisionPointRec(virtualMouse, computeInspectorCloseRect(inspector))) {
            hoveredButtonIndex_ = 24;
        } else {
            for (int i = 0; i < 4; ++i) {
                if (CheckCollisionPointRec(virtualMouse, computePriorityButtonRect(inspector, i))) {
                    hoveredButtonIndex_ = 20 + i;
                    break;
                }
            }
        }
    }

    if (hoveredButtonIndex_ < 0) {
        for (int i = 0; i < 4; ++i) {
            if (CheckCollisionPointRec(virtualMouse, kTowerBtnRects[i])) {
                hoveredButtonIndex_ = i;
                break;
            }
        }
    }
    if (hoveredButtonIndex_ < 0 && CheckCollisionPointRec(virtualMouse, kUndoButtonRect)) {
        hoveredButtonIndex_ = 4;
    } else if (hoveredButtonIndex_ < 0 && CheckCollisionPointRec(virtualMouse, kPauseButtonRect)) {
        hoveredButtonIndex_ = 5;
    } else if (hoveredButtonIndex_ < 0 && CheckCollisionPointRec(virtualMouse, kMuteButtonRect)) {
        hoveredButtonIndex_ = 7;
    } else if (hoveredButtonIndex_ < 0 &&
               state.phase == game::logic::GameplayPhase::IntermissionToStage2 &&
               CheckCollisionPointRec(virtualMouse, kSkipButtonRect)) {
        hoveredButtonIndex_ = 6;
    }

    if (hoveredButtonIndex_ >= 0 && hoveredButtonIndex_ != prevHoveredButtonIndex_) {
        hoverSoundTriggered_ = true;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        switch (hoveredButtonIndex_) {
        case 0: return HudAction::SelectNormalTower;
        case 1: return HudAction::SelectIceTower;
        case 2: return HudAction::SelectTeslaTower;
        case 3: return HudAction::SelectArtilleryTower;
        case 4: return HudAction::UndoPlacement;
        case 5: return HudAction::TogglePause;
        case 6: return HudAction::SkipIntermission;
        case 7: return HudAction::ToggleMute;
        case 20: return HudAction::SetTowerPrioritySmart;
        case 21: return HudAction::SetTowerPriorityClosest;
        case 22: return HudAction::SetTowerPriorityFurthest;
        case 23: return HudAction::SetTowerPriorityHighestHp;
        case 24: return HudAction::CloseTowerInspector;
        default: break;
        }
    }

    return HudAction::None;
}

void Hud::render(const HudViewState& state, const GameAssets& assets) const {
    const Font& font = assets.getPixelFont();
    const Texture2D& pauseIcon = assets.getPauseIcon();

    // 1. Compact Top-Left HUD Cluster (predictive 75% -> 100% opacity)
    drawPanelBox(kStagePillRect, {20, 26, 36, 232}, {215, 165, 65, 255}, 2.0f, topAlpha_);
    const char* stageLabel =
        (state.phase == game::logic::GameplayPhase::Stage1Gate) ? "STAGE 1: MAIN GATE"
        : (state.phase == game::logic::GameplayPhase::IntermissionToStage2) ? "GATE FALLEN: SETUP"
        : "STAGE 2: COURTYARD";
    DrawTextEx(font, stageLabel, {kStagePillRect.x + 16.0f, kStagePillRect.y + 14.0f}, 19.0f, 1.2f, fadeColor({255, 245, 215, 255}, topAlpha_));

    // Metallic Gold Cover Pill + 9x9 Pixel Gold Coin
    drawPanelBox(kGoldPillRect, {194, 136, 16, 248}, {255, 230, 102, 255}, 2.5f, topAlpha_);
    DrawRectangle(
        static_cast<int>(kGoldPillRect.x + 8.0f),
        static_cast<int>(kGoldPillRect.y + 3.0f),
        static_cast<int>(kGoldPillRect.width - 16.0f),
        5,
        fadeColor({255, 242, 165, 95}, topAlpha_)
    );
    drawPixelGoldCoin({kGoldPillRect.x + 14.0f, kGoldPillRect.y + 10.0f}, 3, topAlpha_);
    char goldText[32];
    std::snprintf(goldText, sizeof(goldText), "$%d", state.gold);
    DrawTextEx(font, goldText, {kGoldPillRect.x + 52.0f, kGoldPillRect.y + 13.0f}, 24.0f, 1.3f, fadeColor({48, 28, 4, 240}, topAlpha_));
    DrawTextEx(font, goldText, {kGoldPillRect.x + 50.0f, kGoldPillRect.y + 11.0f}, 24.0f, 1.3f, fadeColor({255, 252, 224, 255}, topAlpha_));

    // Escalating Wave Threat Pill
    const bool highThreat = (state.currentWave >= 7);
    const bool midThreat = (state.currentWave >= 4 && !highThreat);
    const Color waveFill = highThreat ? Color{54, 20, 20, 240}
                         : (midThreat ? Color{46, 36, 16, 238} : Color{18, 32, 46, 236});
    const Color waveBorder = highThreat ? Color{255, 85, 65, 255}
                           : (midThreat ? Color{255, 195, 55, 255} : Color{70, 195, 245, 255});
    const Color waveTextColor = highThreat ? Color{255, 175, 155, 255}
                              : (midThreat ? Color{255, 230, 150, 255} : Color{195, 238, 255, 255});
    drawPanelBox(kWavePillRect, waveFill, waveBorder, 2.0f, topAlpha_);
    char waveText[32];
    if (state.phase == game::logic::GameplayPhase::IntermissionToStage2) {
        std::snprintf(waveText, sizeof(waveText), "SETUP");
    } else {
        std::snprintf(waveText, sizeof(waveText), "W%u  %.1fx", state.currentWave, state.waveThreatMultiplier);
    }
    DrawTextEx(font, waveText, {kWavePillRect.x + 16.0f, kWavePillRect.y + 14.0f}, 20.0f, 1.2f, fadeColor(waveTextColor, topAlpha_));

    // 2. Top-Right Mute & Pause Buttons (predictive 75% -> 100% opacity)
    const bool muteHover = (hoveredButtonIndex_ == 7);
    drawPanelBox(
        kMuteButtonRect,
        muteHover ? Color{46, 58, 76, 245} : Color{24, 30, 42, 232},
        state.muted ? Color{240, 90, 80, 255} : (muteHover ? Color{255, 209, 59, 255} : Color{110, 145, 175, 230}),
        2.0f,
        topRightAlpha_
    );
    drawSpeakerIcon(kMuteButtonRect, state.muted, topRightAlpha_);
    DrawTextEx(font, "[M]", {kMuteButtonRect.x + 16.0f, kMuteButtonRect.y + 39.0f}, 12.0f, 1.0f, fadeColor({205, 220, 235, 230}, topRightAlpha_));

    if (pauseIcon.id != 0) {
        const float scale = (hoveredButtonIndex_ == 5) ? 1.08f : 1.0f;
        const float w = kPauseButtonRect.width * scale;
        const float h = kPauseButtonRect.height * scale;
        const Rectangle src{0.0f, 0.0f, static_cast<float>(pauseIcon.width), static_cast<float>(pauseIcon.height)};
        const Rectangle dest{
            kPauseButtonRect.x + kPauseButtonRect.width * 0.5f,
            kPauseButtonRect.y + kPauseButtonRect.height * 0.5f,
            w,
            h
        };
        DrawTexturePro(pauseIcon, src, dest, {w * 0.5f, h * 0.5f}, 0.0f, fadeColor(WHITE, topRightAlpha_));
    } else {
        drawPanelBox(kPauseButtonRect, {45, 50, 62, 235}, {255, 209, 59, 255}, 2.0f, topRightAlpha_);
    }

    // 3. Intermission 90s countdown banner
    if (state.phase == game::logic::GameplayPhase::IntermissionToStage2) {
        const Rectangle banner{580.0f, 76.0f, 468.0f, 46.0f};
        drawPanelBox(banner, {24, 38, 56, 238}, {45, 170, 226, 255}, 2.2f, 1.0f);
        char timerText[96];
        std::snprintf(
            timerText,
            sizeof(timerText),
            "GATE FELL! STAGE 2 IN %ds",
            static_cast<int>(std::max(0.0f, state.intermissionSecondsRemaining))
        );
        DrawTextEx(font, timerText, {banner.x + 20.0f, banner.y + 12.0f}, 21.0f, 1.3f, {120, 228, 255, 255});

        const bool skipHover = (hoveredButtonIndex_ == 6);
        drawPanelBox(
            kSkipButtonRect,
            skipHover ? Color{185, 62, 42, 255} : Color{135, 52, 34, 245},
            skipHover ? Color{255, 220, 90, 255} : Color{230, 168, 56, 255},
            2.2f,
            1.0f
        );
        DrawTextEx(font, "[SPACE] START NOW", {kSkipButtonRect.x + 22.0f, kSkipButtonRect.y + 11.0f}, 19.0f, 1.1f, WHITE);
    }

    // 4. Compact Bottom Tower Dock + Undo Bar (predictive 75% -> 100% opacity)
    drawPanelBox(kBottomBarRect, {18, 24, 34, 232}, {195, 148, 58, 255}, 2.2f, bottomAlpha_);
    for (int i = 0; i < 4; ++i) {
        const TowerBtnInfo& info = kTowerButtons[i];
        const Rectangle r = kTowerBtnRects[i];
        const bool selected = (state.selectedTower == info.type);
        const bool hovered = (hoveredButtonIndex_ == i);
        const Color fill = selected ? Color{44, 66, 94, 255} : (hovered ? Color{38, 46, 62, 255} : Color{26, 32, 44, 255});
        const Color border = selected ? info.accent : (hovered ? Color{220, 220, 220, 220} : Color{86, 96, 114, 220});
        drawPanelBox(r, fill, border, selected ? 3.0f : 1.8f, bottomAlpha_);

        // Mini tower sprite thumbnail
        const Texture2D& iconTex = assets.getTowerTexture(info.type);
        if (iconTex.id != 0) {
            const float aspect = static_cast<float>(iconTex.width) / static_cast<float>(iconTex.height);
            const float iconH = 44.0f;
            const float iconW = iconH * aspect;
            const Rectangle src{0.0f, 0.0f, static_cast<float>(iconTex.width), static_cast<float>(iconTex.height)};
            const Rectangle dest{r.x + 26.0f - iconW * 0.5f, r.y + (r.height - iconH) * 0.5f, iconW, iconH};
            DrawTexturePro(iconTex, src, dest, {0.0f, 0.0f}, 0.0f, fadeColor(WHITE, bottomAlpha_));
        }

        char topLine[32];
        std::snprintf(topLine, sizeof(topLine), "[%s] %s", info.keyLabel, info.name);
        char priceLine[24];
        std::snprintf(priceLine, sizeof(priceLine), "$%d", info.price);

        DrawTextEx(font, topLine, {r.x + 54.0f, r.y + 9.0f}, 18.0f, 1.1f, fadeColor(WHITE, bottomAlpha_));
        DrawTextEx(font, priceLine, {r.x + 54.0f, r.y + 32.0f}, 19.0f, 1.2f, fadeColor(info.accent, bottomAlpha_));
    }

    // Compact Undo Button
    const bool undoHover = (hoveredButtonIndex_ == 4);
    const Color undoFill = state.canUndo
                               ? (undoHover ? Color{165, 62, 42, 255} : Color{122, 48, 34, 255})
                               : Color{42, 44, 52, 200};
    const Color undoBorder = state.canUndo ? Color{255, 209, 59, 255} : Color{90, 95, 105, 160};
    drawPanelBox(kUndoButtonRect, undoFill, undoBorder, 2.2f, bottomAlpha_);
    DrawTextEx(
        font,
        "[Z] UNDO",
        {kUndoButtonRect.x + 50.0f, kUndoButtonRect.y + 9.0f},
        19.0f,
        1.2f,
        fadeColor(state.canUndo ? WHITE : Color{140, 145, 155, 200}, bottomAlpha_)
    );
    DrawTextEx(
        font,
        state.canUndo ? "REFUND BASE+WIRE" : "STACK EMPTY",
        {kUndoButtonRect.x + 22.0f, kUndoButtonRect.y + 34.0f},
        15.0f,
        1.0f,
        fadeColor(state.canUndo ? Color{255, 225, 130, 255} : Color{130, 135, 145, 180}, bottomAlpha_)
    );

    // 5. Hovered pad MST wire cost & Special Plate tooltip (full opacity while interacting with pad)
    if (state.hoveredPadPreview.valid && !state.paused) {
        const bool isSpecial = state.hoveredPadIsSpecial;
        const float boxW = isSpecial ? 430.0f : 335.0f;
        const float boxH = isSpecial ? 78.0f : 48.0f;
        const float x = std::clamp(state.hoveredPadPos.x - boxW * 0.5f, 20.0f, Viewport::kWidthF - boxW - 20.0f);
        const float y = std::clamp(state.hoveredPadPos.y - (isSpecial ? 118.0f : 90.0f), 74.0f, Viewport::kHeightF - boxH - 100.0f);
        const bool canAfford = (state.gold >= state.hoveredPadPreview.totalCost);
        const Color borderCol = canAfford
                                    ? (isSpecial ? Color{255, 209, 59, 255} : Color{45, 170, 226, 255})
                                    : Color{230, 65, 55, 255};
        drawPanelBox({x, y, boxW, boxH}, {18, 22, 32, 244}, borderCol, 2.2f, 1.0f);

        char costMsg[112];
        const int base = state.hoveredPadPreview.totalCost - state.hoveredPadPreview.wireSurcharge - state.hoveredPadBonusCost;
        if (isSpecial) {
            DrawTextEx(
                font,
                "SPECIAL PLATE (+35% RANGE & HIT SPEED)",
                {x + 14.0f, y + 10.0f},
                17.0f,
                1.1f,
                {255, 220, 90, 255}
            );
            std::snprintf(
                costMsg,
                sizeof(costMsg),
                "BASE $%d + PAD $%d + WIRE $%d = $%d",
                base,
                state.hoveredPadBonusCost,
                state.hoveredPadPreview.wireSurcharge,
                state.hoveredPadPreview.totalCost
            );
            DrawTextEx(
                font,
                costMsg,
                {x + 14.0f, y + 40.0f},
                19.0f,
                1.1f,
                canAfford ? Color{140, 240, 170, 255} : Color{255, 120, 110, 255}
            );
        } else {
            std::snprintf(
                costMsg,
                sizeof(costMsg),
                "BASE $%d + WIRE $%d = $%d",
                base,
                state.hoveredPadPreview.wireSurcharge,
                state.hoveredPadPreview.totalCost
            );
            DrawTextEx(
                font,
                costMsg,
                {x + 14.0f, y + 13.0f},
                19.0f,
                1.1f,
                canAfford ? Color{140, 240, 170, 255} : Color{255, 120, 110, 255}
            );
        }
    }

    // 5b. Selected placed tower Priority Queue Inspector (live mid-wave targeting mode switch)
    if (state.hasSelectedTower && !state.paused) {
        const Rectangle panel = computeTowerInspectorRect(state.selectedTowerPos);
        const Color panelBorder = state.selectedTowerIsSpecial ? Color{255, 209, 59, 255} : Color{70, 195, 245, 255};
        drawPanelBox(panel, {16, 22, 34, 246}, panelBorder, 2.4f, 1.0f);

        const char* title = state.selectedTowerName ? state.selectedTowerName : "TOWER";
        DrawTextEx(font, title, {panel.x + 14.0f, panel.y + 10.0f}, 18.0f, 1.1f, {255, 248, 225, 255});
        if (state.selectedTowerIsSpecial) {
            DrawTextEx(font, "SPECIAL", {panel.x + 242.0f, panel.y + 11.0f}, 16.0f, 1.0f, {255, 215, 70, 255});
        }

        const Rectangle closeRect = computeInspectorCloseRect(panel);
        const bool closeHover = (hoveredButtonIndex_ == 24);
        drawPanelBox(closeRect, closeHover ? Color{165, 52, 42, 255} : Color{48, 32, 34, 240}, {245, 110, 95, 255}, 1.5f, 1.0f);
        DrawTextEx(font, "X", {closeRect.x + 8.0f, closeRect.y + 4.0f}, 15.0f, 1.0f, WHITE);

        static constexpr game::entities::TargetPriority kModes[4] = {
            game::entities::TargetPriority::SmartRisk,
            game::entities::TargetPriority::ClosestToGoal,
            game::entities::TargetPriority::FurthestFromGoal,
            game::entities::TargetPriority::HighestHp
        };

        for (int i = 0; i < 4; ++i) {
            const Rectangle btn = computePriorityButtonRect(panel, i);
            const bool active = (state.selectedTowerPriority == kModes[i]);
            const bool hovered = (hoveredButtonIndex_ == 20 + i);
            const Color fill = active ? Color{38, 108, 152, 255} : (hovered ? Color{42, 52, 72, 255} : Color{26, 32, 46, 255});
            const Color border = active ? Color{255, 215, 75, 255} : (hovered ? Color{180, 210, 235, 255} : Color{78, 92, 114, 230});
            drawPanelBox(btn, fill, border, active ? 2.4f : 1.6f, 1.0f);

            const char* lbl = game::entities::Tower::getPriorityShortName(kModes[i]);
            const Vector2 lSize = MeasureTextEx(font, lbl, 16.0f, 1.0f);
            DrawTextEx(
                font,
                lbl,
                {btn.x + (btn.width - lSize.x) * 0.5f, btn.y + (btn.height - lSize.y) * 0.5f},
                16.0f,
                1.0f,
                active ? Color{255, 245, 200, 255} : Color{215, 225, 238, 240}
            );
        }

        const char* desc = game::entities::Tower::getPriorityDescription(state.selectedTowerPriority);
        DrawTextEx(font, desc, {panel.x + 14.0f, panel.y + 84.0f}, 15.0f, 1.0f, {175, 225, 248, 255});
    }

    // 6. Insufficient gold warning banner
    if (state.showInsufficientGold) {
        const Rectangle warn{680.0f, 128.0f, 560.0f, 44.0f};
        drawPanelBox(warn, {130, 24, 24, 240}, {255, 115, 95, 255}, 2.2f, 1.0f);
        DrawTextEx(font, "NOT ENOUGH GOLD (BASE + WIRE SURCHARGE)!", {warn.x + 28.0f, warn.y + 11.0f}, 20.0f, 1.1f, WHITE);
    }

    // 7. Pause or Victory/Defeat Modal Overlays (always 1.0 opacity)
    const bool isVictory = (state.phase == game::logic::GameplayPhase::GameOverVictory);
    const bool isDefeat = (state.phase == game::logic::GameplayPhase::GameOverDefeat);
    if (state.paused || isVictory || isDefeat) {
        DrawRectangle(0, 0, Viewport::kWidth, Viewport::kHeight, {10, 14, 22, 185});
        const Rectangle modal{660.0f, 280.0f, 600.0f, 480.0f};
        const Color modalBorder = isVictory ? Color{90, 220, 120, 255}
                                : (isDefeat ? Color{235, 75, 65, 255} : Color{255, 209, 59, 255});
        drawPanelBox(modal, {24, 30, 44, 248}, modalBorder, 3.5f, 1.0f);

        const char* title = isVictory ? "CAMPUS DEFENDED!"
                          : (isDefeat ? "CAMPUS BREACHED!" : "GAME PAUSED");
        const Vector2 tSize = MeasureTextEx(font, title, 48.0f, 2.0f);
        DrawTextEx(font, title, {960.0f - tSize.x * 0.5f, 330.0f}, 48.0f, 2.0f, modalBorder);

        char defeatSub[128];
        if (isDefeat) {
            std::snprintf(
                defeatSub,
                sizeof(defeatSub),
                "Stage 1: Wave %u  |  Stage 2: Wave %u  |  Total: %u",
                state.stage1WavesSurvived,
                state.stage2WavesSurvived,
                state.stage1WavesSurvived + state.stage2WavesSurvived
            );
        }
        const char* subtitle = isVictory
                                   ? "All waves across Gate & Courtyard defeated!"
                                   : (isDefeat ? defeatSub : "Take a breather or restart the stage.");
        const Vector2 sSize = MeasureTextEx(font, subtitle, 24.0f, 1.2f);
        DrawTextEx(font, subtitle, {960.0f - sSize.x * 0.5f, 408.0f}, 24.0f, 1.2f, {220, 228, 240, 255});

        if (state.paused) {
            const bool h10 = (hoveredButtonIndex_ == 10);
            drawPanelBox(kModalResumeRect, h10 ? Color{48, 125, 76, 255} : Color{36, 95, 58, 255}, {120, 230, 150, 255}, 2.5f, 1.0f);
            DrawTextEx(font, "RESUME GAME", {kModalResumeRect.x + 102.0f, kModalResumeRect.y + 18.0f}, 28.0f, 1.5f, WHITE);
        }

        const bool h11 = (hoveredButtonIndex_ == 11);
        drawPanelBox(kModalRestartRect, h11 ? Color{50, 108, 168, 255} : Color{36, 78, 128, 255}, {110, 195, 255, 255}, 2.5f, 1.0f);
        DrawTextEx(font, "PLAY AGAIN", {kModalRestartRect.x + 114.0f, kModalRestartRect.y + 18.0f}, 28.0f, 1.5f, WHITE);

        const bool h12 = (hoveredButtonIndex_ == 12);
        drawPanelBox(kModalMenuRect, h12 ? Color{155, 55, 42, 255} : Color{118, 42, 32, 255}, {255, 165, 115, 255}, 2.5f, 1.0f);
        DrawTextEx(font, "MAIN MENU", {kModalMenuRect.x + 118.0f, kModalMenuRect.y + 18.0f}, 28.0f, 1.5f, WHITE);
    }
}

} // namespace game::ui
