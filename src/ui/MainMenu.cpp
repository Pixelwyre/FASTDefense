#include "ui/MainMenu.h"

#include "ui/Viewport.h"

#include <algorithm>
#include <string>

namespace game::ui {
namespace {

// Exact trimmed-alpha placement rects in native 1920x1080 space
constexpr Rectangle kStartTextRect{771.0f, 462.0f, 448.0f, 156.0f};
constexpr Rectangle kAboutTextRect{771.0f, 781.0f, 462.0f, 142.0f};
constexpr Rectangle kQuitRect{1623.0f, 15.0f, 274.0f, 122.0f};

// Button hitboxes in native 1920x1080 space
constexpr Rectangle kStartHitbox{619.0f, 420.0f, 705.0f, 244.0f};
constexpr Rectangle kAboutHitbox{619.0f, 735.0f, 705.0f, 248.0f};
constexpr Rectangle kQuitHitbox = kQuitRect;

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
    const std::string localPath = std::string("assets/ui/menu/") + filename;
    const std::string parentPath = std::string("../assets/ui/menu/") + filename;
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

    background_ = loadMenuTexture("bg_main_menu.png");
    aboutBackground_ = loadMenuTexture("bg_about.png");
    startNormal_ = loadMenuTexture("btn_start_normal.png");
    startHover_ = loadMenuTexture("btn_start_hover.png");
    aboutNormal_ = loadMenuTexture("btn_about_normal.png");
    aboutHover_ = loadMenuTexture("btn_about_hover.png");
    quitButton_ = loadMenuTexture("btn_quit.png");
    loaded_ = true;
}

void MainMenu::unload() {
    if (!loaded_) {
        return;
    }

    unloadIfValid(background_);
    unloadIfValid(aboutBackground_);
    unloadIfValid(startNormal_);
    unloadIfValid(startHover_);
    unloadIfValid(aboutNormal_);
    unloadIfValid(aboutHover_);
    unloadIfValid(quitButton_);
    loaded_ = false;
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
}

MainMenuAction MainMenu::update(float deltaTime, Vector2 virtualMouse) {
    startHovered_ = CheckCollisionPointRec(virtualMouse, kStartHitbox);
    aboutHovered_ = CheckCollisionPointRec(virtualMouse, kAboutHitbox);
    quitHovered_ = CheckCollisionPointRec(virtualMouse, kQuitHitbox);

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
    drawTextureRect(background_, {0.0f, 0.0f, Viewport::kWidthF, Viewport::kHeightF});

    drawTextureRect(startHovered_ ? startHover_ : startNormal_, kStartTextRect);
    drawTextureRect(aboutHovered_ ? aboutHover_ : aboutNormal_, kAboutTextRect);

    if (quitButton_.id != 0) {
        const float scaledW = kQuitRect.width * quitScale_;
        const float scaledH = kQuitRect.height * quitScale_;
        const Rectangle src{
            0.0f,
            0.0f,
            static_cast<float>(quitButton_.width),
            static_cast<float>(quitButton_.height)
        };
        const Rectangle dest{
            kQuitRect.x + kQuitRect.width * 0.5f,
            kQuitRect.y + kQuitRect.height * 0.5f,
            scaledW,
            scaledH
        };
        DrawTexturePro(quitButton_, src, dest, {scaledW * 0.5f, scaledH * 0.5f}, 0.0f, WHITE);
    }
}

void MainMenu::renderAbout() const {
    drawTextureRect(aboutBackground_, {0.0f, 0.0f, Viewport::kWidthF, Viewport::kHeightF});
}

} // namespace game::ui
