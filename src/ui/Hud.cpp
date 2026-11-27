#include "ui/Hud.h"

#include "ui/Viewport.h"

#include <algorithm>
#include <cstdio>

namespace game::ui {
namespace {

constexpr Rectangle kTopStatsBar{235.0f, 16.0f, 900.0f, 62.0f};
constexpr Rectangle kPauseButtonRect{1814.0f, 18.0f, 82.0f, 82.0f};
constexpr Rectangle kBottomBarRect{350.0f, 968.0f, 1220.0f, 96.0f};
constexpr Rectangle kSkipButtonRect{1065.0f, 94.0f, 270.0f, 46.0f};

constexpr Rectangle kTowerBtnRects[4] = {
    {370.0f, 980.0f, 215.0f, 72.0f},
    {600.0f, 980.0f, 215.0f, 72.0f},
    {830.0f, 980.0f, 215.0f, 72.0f},
    {1060.0f, 980.0f, 215.0f, 72.0f},
};
constexpr Rectangle kUndoButtonRect{1300.0f, 980.0f, 245.0f, 72.0f};

// Pause / End-screen modal buttons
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
    {game::entities::TowerType::Normal, "1", "HIGH SPEED", 70, {255, 209, 59, 255}},
    {game::entities::TowerType::Ice, "2", "ICE SLOW", 110, {110, 225, 255, 255}},
    {game::entities::TowerType::Tesla, "3", "TESLA STUN", 150, {255, 175, 50, 255}},
    {game::entities::TowerType::Artillery, "4", "ARTILLERY", 160, {235, 95, 60, 255}},
};

void drawPanelBox(Rectangle rect, Color fill, Color border, float borderW = 2.5f) {
    DrawRectangleRounded(rect, 0.16f, 8, fill);
    DrawRectangleRoundedLinesEx(rect, 0.16f, 8, borderW, border);
}

} // namespace

bool Hud::isMouseOverHud(Vector2 virtualMouse, const HudViewState& state) const {
    if (state.paused ||
        state.phase == game::logic::GameplayPhase::GameOverVictory ||
        state.phase == game::logic::GameplayPhase::GameOverDefeat) {
        return true;
    }
    if (CheckCollisionPointRec(virtualMouse, kTopStatsBar) ||
        CheckCollisionPointRec(virtualMouse, kPauseButtonRect) ||
        CheckCollisionPointRec(virtualMouse, kBottomBarRect)) {
        return true;
    }
    if (state.phase == game::logic::GameplayPhase::IntermissionToStage2 &&
        CheckCollisionPointRec(virtualMouse, kSkipButtonRect)) {
        return true;
    }
    return false;
}

HudAction Hud::update(Vector2 virtualMouse, const HudViewState& state) {
    hoveredButtonIndex_ = -1;

    const bool isGameOver = (state.phase == game::logic::GameplayPhase::GameOverVictory ||
                             state.phase == game::logic::GameplayPhase::GameOverDefeat);

    if (isGameOver) {
        if (CheckCollisionPointRec(virtualMouse, kModalRestartRect)) hoveredButtonIndex_ = 11;
        else if (CheckCollisionPointRec(virtualMouse, kModalMenuRect)) hoveredButtonIndex_ = 12;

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

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (hoveredButtonIndex_ == 10) return HudAction::TogglePause;
            if (hoveredButtonIndex_ == 11) return HudAction::RestartGame;
            if (hoveredButtonIndex_ == 12) return HudAction::ReturnToMenu;
        }
        return HudAction::None;
    }

    // Keyboard hotkeys
    if (IsKeyPressed(KEY_ONE)) return HudAction::SelectNormalTower;
    if (IsKeyPressed(KEY_TWO)) return HudAction::SelectIceTower;
    if (IsKeyPressed(KEY_THREE)) return HudAction::SelectTeslaTower;
    if (IsKeyPressed(KEY_FOUR)) return HudAction::SelectArtilleryTower;
    if (IsKeyPressed(KEY_Z)) return HudAction::UndoPlacement;
    if (IsKeyPressed(KEY_P)) return HudAction::TogglePause;
    if (state.phase == game::logic::GameplayPhase::IntermissionToStage2 && IsKeyPressed(KEY_SPACE)) {
        return HudAction::SkipIntermission;
    }

    // Mouse hover + click checks
    for (int i = 0; i < 4; ++i) {
        if (CheckCollisionPointRec(virtualMouse, kTowerBtnRects[i])) {
            hoveredButtonIndex_ = i;
            break;
        }
    }
    if (hoveredButtonIndex_ < 0 && CheckCollisionPointRec(virtualMouse, kUndoButtonRect)) {
        hoveredButtonIndex_ = 4;
    } else if (hoveredButtonIndex_ < 0 && CheckCollisionPointRec(virtualMouse, kPauseButtonRect)) {
        hoveredButtonIndex_ = 5;
    } else if (hoveredButtonIndex_ < 0 &&
               state.phase == game::logic::GameplayPhase::IntermissionToStage2 &&
               CheckCollisionPointRec(virtualMouse, kSkipButtonRect)) {
        hoveredButtonIndex_ = 6;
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
        default: break;
        }
    }

    return HudAction::None;
}

void Hud::render(const HudViewState& state, const Texture2D& pauseIcon, const Font& font) const {
    // 1. Top stats bar
    drawPanelBox(kTopStatsBar, {20, 26, 36, 228}, {215, 165, 65, 255}, 2.5f);

    const char* stageLabel =
        (state.phase == game::logic::GameplayPhase::Stage1Gate) ? "STAGE 1: MAIN GATE"
        : (state.phase == game::logic::GameplayPhase::IntermissionToStage2) ? "INTERMISSION"
        : "STAGE 2: COURTYARD";

    char statsText[160];
    std::snprintf(
        statsText,
        sizeof(statsText),
        "%s    |    GOLD: $%d    |    LIVES: %d    |    WAVE: %u/%u",
        stageLabel,
        state.gold,
        state.lives,
        state.currentWave,
        state.totalWaves
    );
    DrawTextEx(font, statsText, {kTopStatsBar.x + 22.0f, kTopStatsBar.y + 18.0f}, 24.0f, 1.5f, {255, 248, 225, 255});

    // 2. Top-right pause icon button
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
        DrawTexturePro(pauseIcon, src, dest, {w * 0.5f, h * 0.5f}, 0.0f, WHITE);
    } else {
        drawPanelBox(kPauseButtonRect, {45, 50, 62, 235}, {255, 209, 59, 255});
    }

    // 3. Intermission 90s timer banner
    if (state.phase == game::logic::GameplayPhase::IntermissionToStage2) {
        const Rectangle banner{560.0f, 88.0f, 485.0f, 56.0f};
        drawPanelBox(banner, {24, 38, 56, 235}, {45, 170, 226, 255}, 2.5f);
        char timerText[96];
        std::snprintf(
            timerText,
            sizeof(timerText),
            "SETUP STAGE 2: %ds REMAINING",
            static_cast<int>(std::max(0.0f, state.intermissionSecondsRemaining))
        );
        DrawTextEx(font, timerText, {banner.x + 22.0f, banner.y + 15.0f}, 24.0f, 1.5f, {120, 228, 255, 255});

        const bool skipHover = (hoveredButtonIndex_ == 6);
        drawPanelBox(
            kSkipButtonRect,
            skipHover ? Color{185, 62, 42, 255} : Color{135, 52, 34, 245},
            skipHover ? Color{255, 220, 90, 255} : Color{230, 168, 56, 255},
            2.5f
        );
        DrawTextEx(font, "[SPACE] START NOW", {kSkipButtonRect.x + 24.0f, kSkipButtonRect.y + 11.0f}, 22.0f, 1.2f, WHITE);
    }

    // 4. Bottom tower selector + Undo bar
    drawPanelBox(kBottomBarRect, {20, 26, 36, 232}, {195, 148, 58, 255}, 2.5f);
    for (int i = 0; i < 4; ++i) {
        const TowerBtnInfo& info = kTowerButtons[i];
        const Rectangle r = kTowerBtnRects[i];
        const bool selected = (state.selectedTower == info.type);
        const bool hovered = (hoveredButtonIndex_ == i);
        const Color fill = selected ? Color{46, 68, 96, 255} : (hovered ? Color{40, 48, 64, 255} : Color{28, 34, 46, 255});
        const Color border = selected ? info.accent : (hovered ? Color{220, 220, 220, 220} : Color{90, 100, 118, 220});
        drawPanelBox(r, fill, border, selected ? 3.5f : 2.0f);

        char topLine[48];
        std::snprintf(topLine, sizeof(topLine), "[%s] %s", info.keyLabel, info.name);
        char priceLine[32];
        std::snprintf(priceLine, sizeof(priceLine), "BASE: $%d", info.price);

        DrawTextEx(font, topLine, {r.x + 14.0f, r.y + 11.0f}, 21.0f, 1.2f, WHITE);
        DrawTextEx(font, priceLine, {r.x + 14.0f, r.y + 40.0f}, 20.0f, 1.2f, info.accent);
    }

    // Undo button
    const bool undoHover = (hoveredButtonIndex_ == 4);
    const Color undoFill = state.canUndo
                               ? (undoHover ? Color{165, 62, 42, 255} : Color{122, 48, 34, 255})
                               : Color{42, 44, 52, 200};
    const Color undoBorder = state.canUndo ? Color{255, 209, 59, 255} : Color{90, 95, 105, 160};
    drawPanelBox(kUndoButtonRect, undoFill, undoBorder, 2.5f);
    DrawTextEx(
        font,
        "[Z] UNDO TOWER",
        {kUndoButtonRect.x + 24.0f, kUndoButtonRect.y + 14.0f},
        22.0f,
        1.2f,
        state.canUndo ? WHITE : Color{140, 145, 155, 200}
    );
    DrawTextEx(
        font,
        state.canUndo ? "REFUNDS BASE+WIRE" : "STACK EMPTY",
        {kUndoButtonRect.x + 24.0f, kUndoButtonRect.y + 42.0f},
        17.0f,
        1.0f,
        state.canUndo ? Color{255, 225, 130, 255} : Color{130, 135, 145, 180}
    );

    // 5. Hovered pad MST wire cost tooltip
    if (state.hoveredPadPreview.valid && !state.paused) {
        const float boxW = 360.0f;
        const float boxH = 54.0f;
        const float x = std::clamp(state.hoveredPadPos.x - boxW * 0.5f, 20.0f, Viewport::kWidthF - boxW - 20.0f);
        const float y = std::clamp(state.hoveredPadPos.y - 98.0f, 90.0f, Viewport::kHeightF - boxH - 120.0f);
        const bool canAfford = (state.gold >= state.hoveredPadPreview.totalCost);
        drawPanelBox(
            {x, y, boxW, boxH},
            {18, 22, 32, 240},
            canAfford ? Color{45, 170, 226, 255} : Color{230, 65, 55, 255},
            2.5f
        );

        char costMsg[96];
        const int base = state.hoveredPadPreview.totalCost - state.hoveredPadPreview.wireSurcharge;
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
            {x + 16.0f, y + 15.0f},
            21.0f,
            1.2f,
            canAfford ? Color{140, 240, 170, 255} : Color{255, 120, 110, 255}
        );
    }

    // 6. Insufficient gold warning banner
    if (state.showInsufficientGold) {
        const Rectangle warn{670.0f, 152.0f, 580.0f, 48.0f};
        drawPanelBox(warn, {130, 24, 24, 235}, {255, 115, 95, 255}, 2.5f);
        DrawTextEx(font, "NOT ENOUGH GOLD (BASE + WIRE SURCHARGE)!", {warn.x + 28.0f, warn.y + 12.0f}, 22.0f, 1.2f, WHITE);
    }

    // 7. Pause or Victory/Defeat Modal Overlays
    const bool isVictory = (state.phase == game::logic::GameplayPhase::GameOverVictory);
    const bool isDefeat = (state.phase == game::logic::GameplayPhase::GameOverDefeat);
    if (state.paused || isVictory || isDefeat) {
        DrawRectangle(0, 0, Viewport::kWidth, Viewport::kHeight, {10, 14, 22, 185});
        const Rectangle modal{660.0f, 280.0f, 600.0f, 480.0f};
        const Color modalBorder = isVictory ? Color{90, 220, 120, 255}
                                : (isDefeat ? Color{235, 75, 65, 255} : Color{255, 209, 59, 255});
        drawPanelBox(modal, {24, 30, 44, 248}, modalBorder, 3.5f);

        const char* title = isVictory ? "CAMPUS DEFENDED!"
                          : (isDefeat ? "CAMPUS BREACHED!" : "GAME PAUSED");
        const Vector2 tSize = MeasureTextEx(font, title, 48.0f, 2.0f);
        DrawTextEx(font, title, {960.0f - tSize.x * 0.5f, 330.0f}, 48.0f, 2.0f, modalBorder);

        const char* subtitle = isVictory
                                   ? "All waves across Gate & Courtyard defeated!"
                                   : (isDefeat ? "Enemies reached the Campus Objective." : "Take a breather or restart the stage.");
        const Vector2 sSize = MeasureTextEx(font, subtitle, 24.0f, 1.2f);
        DrawTextEx(font, subtitle, {960.0f - sSize.x * 0.5f, 408.0f}, 24.0f, 1.2f, {220, 228, 240, 255});

        if (state.paused) {
            const bool h10 = (hoveredButtonIndex_ == 10);
            drawPanelBox(kModalResumeRect, h10 ? Color{48, 125, 76, 255} : Color{36, 95, 58, 255}, {120, 230, 150, 255}, 2.5f);
            DrawTextEx(font, "RESUME GAME", {kModalResumeRect.x + 102.0f, kModalResumeRect.y + 18.0f}, 28.0f, 1.5f, WHITE);
        }

        const bool h11 = (hoveredButtonIndex_ == 11);
        drawPanelBox(kModalRestartRect, h11 ? Color{50, 108, 168, 255} : Color{36, 78, 128, 255}, {110, 195, 255, 255}, 2.5f);
        DrawTextEx(font, "PLAY AGAIN", {kModalRestartRect.x + 114.0f, kModalRestartRect.y + 18.0f}, 28.0f, 1.5f, WHITE);

        const bool h12 = (hoveredButtonIndex_ == 12);
        drawPanelBox(kModalMenuRect, h12 ? Color{155, 55, 42, 255} : Color{118, 42, 32, 255}, {255, 165, 115, 255}, 2.5f);
        DrawTextEx(font, "MAIN MENU", {kModalMenuRect.x + 118.0f, kModalMenuRect.y + 18.0f}, 28.0f, 1.5f, WHITE);
    }
}

} // namespace game::ui
