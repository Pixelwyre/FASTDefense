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

Font MainMenu::loadGameFont(const char* filename, int fontSize) {
    const std::string localPath = std::string("assets/fonts/") + filename;
    const std::string parentPath = std::string("../assets/fonts/") + filename;
    const char* resolvedPath = FileExists(localPath.c_str()) ? localPath.c_str() : parentPath.c_str();

    Font font = LoadFontEx(resolvedPath, fontSize, nullptr, 0);
    if (font.texture.id != 0 && font.texture.id != GetFontDefault().texture.id) {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }
    return font;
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
    pixelFont_ = loadGameFont("mota_pixel_bold.otf", 96);
    hasCustomFont_ = (pixelFont_.texture.id != 0 && pixelFont_.texture.id != GetFontDefault().texture.id);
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
    if (hasCustomFont_) {
        UnloadFont(pixelFont_);
        pixelFont_ = {};
        hasCustomFont_ = false;
    }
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

    if (IsKeyPressed(KEY_ESCAPE)) {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        return MainMenuAction::Quit;
    }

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

    const Font& font = hasCustomFont_ ? pixelFont_ : GetFontDefault();

    constexpr float kCenterX = 960.0f;
    constexpr float kRowLeftX = 490.0f;
    constexpr float kRowRightX = 1430.0f;

    const char* heading = "GAME MADE BY";
    constexpr float kHeadingSize = 68.0f;
    constexpr float kHeadingSpacing = 3.0f;
    const Vector2 headingSize = MeasureTextEx(font, heading, kHeadingSize, kHeadingSpacing);
    const Vector2 headingPos{kCenterX - headingSize.x * 0.5f, 325.0f};
    DrawTextEx(font, heading, {headingPos.x + 2.0f, headingPos.y + 2.0f}, kHeadingSize, kHeadingSpacing, {255, 245, 225, 160});
    DrawTextEx(font, heading, headingPos, kHeadingSize, kHeadingSpacing, {59, 35, 20, 255});

    DrawLineEx({520.0f, 415.0f}, {1400.0f, 415.0f}, 4.0f, {140, 90, 43, 200});

    struct CreditEntry {
        const char* name;
        const char* roll;
        float y;
    };

    constexpr CreditEntry kCredits[] = {
        {"Muhammad Sameer Adnan", "25K-0600", 465.0f},
        {"Muhammad Rohail", "25K-0804", 545.0f},
        {"Muhammad Shayan Asim", "25K-0557", 625.0f},
    };

    constexpr float kRowFontSize = 46.0f;
    constexpr float kRowSpacing = 2.0f;
    for (const CreditEntry& entry : kCredits) {
        DrawTextEx(font, entry.name, {kRowLeftX, entry.y}, kRowFontSize, kRowSpacing, {48, 30, 18, 255});

        const Vector2 rollSize = MeasureTextEx(font, entry.roll, kRowFontSize, kRowSpacing);
        DrawTextEx(
            font,
            entry.roll,
            {kRowRightX - rollSize.x, entry.y},
            kRowFontSize,
            kRowSpacing,
            {26, 86, 148, 255}
        );
    }

    const char* footer = "Press ESC to return to Main Menu";
    constexpr float kFooterSize = 28.0f;
    constexpr float kFooterSpacing = 1.5f;
    const Vector2 footerSize = MeasureTextEx(font, footer, kFooterSize, kFooterSpacing);
    DrawTextEx(
        font,
        footer,
        {kCenterX - footerSize.x * 0.5f, 750.0f},
        kFooterSize,
        kFooterSpacing,
        {110, 82, 58, 230}
    );
}

} // namespace game::ui
