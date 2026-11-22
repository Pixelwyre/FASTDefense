#include "ui/MainMenu.h"

#include <algorithm>
#include <string>

namespace game::ui {
namespace {

constexpr float kArtworkWidth = 1024.0f;
constexpr float kArtworkHeight = 575.0f;

// Exact overlay placement rects matching extract_menu_assets.py
constexpr Rectangle kStartOverlayArtworkRect{412.0f, 252.0f, 238.0f, 68.0f};
constexpr Rectangle kAboutOverlayArtworkRect{412.0f, 420.0f, 244.0f, 66.0f};
constexpr Rectangle kQuitArtworkRect{862.0f, 4.0f, 154.0f, 74.0f};

// Button hitboxes in 1024x575 artwork space
constexpr Rectangle kStartHitbox{330.0f, 224.0f, 376.0f, 130.0f};
constexpr Rectangle kAboutHitbox{330.0f, 392.0f, 376.0f, 132.0f};
constexpr Rectangle kQuitHitbox = kQuitArtworkRect;

constexpr float kQuitHoverScale = 1.08f;
constexpr float kQuitScaleSpeed = 14.0f;

void unloadIfValid(Texture2D& texture) {
    if (texture.id != 0) {
        UnloadTexture(texture);
        texture = {};
    }
}

void drawTextureRect(const Texture2D& texture, Rectangle dest) {
    if (texture.id == 0) {
        return;
    }
    const Rectangle src{0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height)};
    DrawTexturePro(texture, src, dest, {0.0f, 0.0f}, 0.0f, WHITE);
}

} // namespace

MainMenu::~MainMenu() {
    unload();
}

Texture2D MainMenu::loadMenuTexture(const char* filename) {
    const std::string localPath = std::string("assets/menu/") + filename;
    const std::string parentPath = std::string("../assets/menu/") + filename;
    const char* resolvedPath = FileExists(localPath.c_str()) ? localPath.c_str() : parentPath.c_str();

    Texture2D texture = LoadTexture(resolvedPath);
    if (texture.id != 0) {
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    }
    return texture;
}

void MainMenu::load() {
    if (loaded_) {
        return;
    }

    background_ = loadMenuTexture("background.png");
    aboutBackground_ = loadMenuTexture("about_background.png");
    startHover_ = loadMenuTexture("start_text_hover.png");
    aboutHover_ = loadMenuTexture("about_text_hover.png");
    quitButton_ = loadMenuTexture("quit_button.png");
    loaded_ = true;
}

void MainMenu::unload() {
    if (!loaded_) {
        return;
    }

    unloadIfValid(background_);
    unloadIfValid(aboutBackground_);
    unloadIfValid(startHover_);
    unloadIfValid(aboutHover_);
    unloadIfValid(quitButton_);
    loaded_ = false;
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
}

Vector2 MainMenu::screenToArtwork(Vector2 screenPos) {
    const float screenW = static_cast<float>(GetScreenWidth());
    const float screenH = static_cast<float>(GetScreenHeight());
    if (screenW <= 0.0f || screenH <= 0.0f) {
        return {0.0f, 0.0f};
    }
    return {
        screenPos.x * (kArtworkWidth / screenW),
        screenPos.y * (kArtworkHeight / screenH)
    };
}

Rectangle MainMenu::scaleRectToScreen(Rectangle artworkRect) {
    const float scaleX = static_cast<float>(GetScreenWidth()) / kArtworkWidth;
    const float scaleY = static_cast<float>(GetScreenHeight()) / kArtworkHeight;
    return {
        artworkRect.x * scaleX,
        artworkRect.y * scaleY,
        artworkRect.width * scaleX,
        artworkRect.height * scaleY
    };
}

MainMenuAction MainMenu::update(float deltaTime) {
    const Vector2 mouseArtwork = screenToArtwork(GetMousePosition());

    startHovered_ = CheckCollisionPointRec(mouseArtwork, kStartHitbox);
    aboutHovered_ = CheckCollisionPointRec(mouseArtwork, kAboutHitbox);
    quitHovered_ = CheckCollisionPointRec(mouseArtwork, kQuitHitbox);

    const float targetScale = quitHovered_ ? kQuitHoverScale : 1.0f;
    const float lerpFactor = std::min(1.0f, deltaTime * kQuitScaleSpeed);
    quitScale_ += (targetScale - quitScale_) * lerpFactor;

    const bool anyHovered = startHovered_ || aboutHovered_ || quitHovered_;
    SetMouseCursor(anyHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (startHovered_) {
            SetMouseCursor(MOUSE_CURSOR_DEFAULT);
            return MainMenuAction::Start;
        }
        if (aboutHovered_) {
            SetMouseCursor(MOUSE_CURSOR_DEFAULT);
            return MainMenuAction::About;
        }
        if (quitHovered_) {
            SetMouseCursor(MOUSE_CURSOR_DEFAULT);
            return MainMenuAction::Quit;
        }
    }

    return MainMenuAction::None;
}

void MainMenu::render() const {
    const float screenW = static_cast<float>(GetScreenWidth());
    const float screenH = static_cast<float>(GetScreenHeight());

    drawTextureRect(background_, {0.0f, 0.0f, screenW, screenH});

    if (startHovered_) {
        drawTextureRect(startHover_, scaleRectToScreen(kStartOverlayArtworkRect));
    }

    if (aboutHovered_) {
        drawTextureRect(aboutHover_, scaleRectToScreen(kAboutOverlayArtworkRect));
    }

    if (quitButton_.id != 0) {
        const Rectangle baseDest = scaleRectToScreen(kQuitArtworkRect);
        const float scaledW = baseDest.width * quitScale_;
        const float scaledH = baseDest.height * quitScale_;
        const Rectangle src{
            0.0f,
            0.0f,
            static_cast<float>(quitButton_.width),
            static_cast<float>(quitButton_.height)
        };
        const Rectangle dest{
            baseDest.x + baseDest.width * 0.5f,
            baseDest.y + baseDest.height * 0.5f,
            scaledW,
            scaledH
        };
        DrawTexturePro(quitButton_, src, dest, {scaledW * 0.5f, scaledH * 0.5f}, 0.0f, WHITE);
    }
}

void MainMenu::renderAbout() const {
    const float screenW = static_cast<float>(GetScreenWidth());
    const float screenH = static_cast<float>(GetScreenHeight());
    drawTextureRect(aboutBackground_, {0.0f, 0.0f, screenW, screenH});
}

} // namespace game::ui
