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

enum class AboutLinkStyle {
    GitHub,
    LinkedIn,
    Repo
};

struct AboutLink {
    Rectangle bounds;
    const char* label;
    const char* url;
    AboutLinkStyle style;
};

constexpr AboutLink kAboutLinks[] = {
    {{1205.0f, 408.0f, 132.0f, 44.0f}, "GitHub", "https://github.com/MSameer0", AboutLinkStyle::GitHub},
    {{1352.0f, 408.0f, 148.0f, 44.0f}, "LinkedIn", "https://www.linkedin.com/in/muhammadsameeradnan/", AboutLinkStyle::LinkedIn},
    {{1205.0f, 486.0f, 132.0f, 44.0f}, "GitHub", "https://github.com/Rohail004", AboutLinkStyle::GitHub},
    {{1352.0f, 486.0f, 148.0f, 44.0f}, "LinkedIn", "https://www.linkedin.com/in/rohail-arsalan-7739302a6", AboutLinkStyle::LinkedIn},
    {{1205.0f, 564.0f, 132.0f, 44.0f}, "GitHub", "https://github.com/shayanasim171", AboutLinkStyle::GitHub},
    {{1352.0f, 564.0f, 148.0f, 44.0f}, "LinkedIn", "https://www.linkedin.com/in/shayanasim10/", AboutLinkStyle::LinkedIn},
    {{640.0f, 664.0f, 640.0f, 52.0f}, "GITHUB REPO: Pixelwyre/FASTDefense", "https://github.com/Pixelwyre/FASTDefense", AboutLinkStyle::Repo},
};

constexpr int kAboutLinkCount = static_cast<int>(sizeof(kAboutLinks) / sizeof(kAboutLinks[0]));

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
    hoveredAboutLink_ = -1;
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
}

bool MainMenu::consumeHoverSoundTrigger() {
    const bool triggered = hoverSoundTriggered_;
    hoverSoundTriggered_ = false;
    return triggered;
}

MainMenuAction MainMenu::update(float deltaTime, Vector2 virtualMouse) {
    const bool prevStart = startHovered_;
    const bool prevAbout = aboutHovered_;
    const bool prevQuit = quitHovered_;

    startHovered_ = CheckCollisionPointRec(virtualMouse, kStartHitbox);
    aboutHovered_ = CheckCollisionPointRec(virtualMouse, kAboutHitbox);
    quitHovered_ = CheckCollisionPointRec(virtualMouse, kQuitHitbox);

    if ((startHovered_ && !prevStart) || (aboutHovered_ && !prevAbout) || (quitHovered_ && !prevQuit)) {
        hoverSoundTriggered_ = true;
    }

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

bool MainMenu::updateAbout(Vector2 virtualMouse) {
    const int prevLink = hoveredAboutLink_;
    hoveredAboutLink_ = -1;
    for (int i = 0; i < kAboutLinkCount; ++i) {
        if (CheckCollisionPointRec(virtualMouse, kAboutLinks[i].bounds)) {
            hoveredAboutLink_ = i;
            break;
        }
    }
    if (hoveredAboutLink_ >= 0 && hoveredAboutLink_ != prevLink) {
        hoverSoundTriggered_ = true;
    }

    SetMouseCursor(hoveredAboutLink_ >= 0 ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    if (IsKeyPressed(KEY_ESCAPE)) {
        hoveredAboutLink_ = -1;
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        return true;
    }

    if (hoveredAboutLink_ >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        OpenURL(kAboutLinks[hoveredAboutLink_].url);
    }

    return false;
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
    constexpr float kRowLeftX = 425.0f;
    constexpr float kRollLeftX = 965.0f;

    const char* heading = "GAME MADE BY";
    constexpr float kHeadingSize = 60.0f;
    constexpr float kHeadingSpacing = 3.0f;
    const Vector2 headingSize = MeasureTextEx(font, heading, kHeadingSize, kHeadingSpacing);
    const Vector2 headingPos{kCenterX - headingSize.x * 0.5f, 296.0f};
    DrawTextEx(font, heading, {headingPos.x + 2.0f, headingPos.y + 2.0f}, kHeadingSize, kHeadingSpacing, {255, 245, 225, 160});
    DrawTextEx(font, heading, headingPos, kHeadingSize, kHeadingSpacing, {59, 35, 20, 255});

    DrawLineEx({425.0f, 374.0f}, {1500.0f, 374.0f}, 4.0f, {140, 90, 43, 200});

    struct CreditEntry {
        const char* name;
        const char* roll;
        float rowY;
    };

    constexpr CreditEntry kCredits[] = {
        {"Muhammad Sameer Adnan", "25K-0600", 408.0f},
        {"Muhammad Rohail", "25K-0804", 486.0f},
        {"Muhammad Shayan Asim", "25K-0557", 564.0f},
    };

    constexpr float kRowFontSize = 38.0f;
    constexpr float kRowSpacing = 2.0f;
    constexpr float kRowHeight = 44.0f;
    for (const CreditEntry& entry : kCredits) {
        const Vector2 nameSize = MeasureTextEx(font, entry.name, kRowFontSize, kRowSpacing);
        const float textY = entry.rowY + (kRowHeight - nameSize.y) * 0.5f;
        DrawTextEx(font, entry.name, {kRowLeftX, textY}, kRowFontSize, kRowSpacing, {48, 30, 18, 255});
        DrawTextEx(font, entry.roll, {kRollLeftX, textY}, kRowFontSize, kRowSpacing, {26, 86, 148, 255});
    }

    DrawLineEx({425.0f, 640.0f}, {1500.0f, 640.0f}, 3.0f, {140, 90, 43, 150});

    for (int i = 0; i < kAboutLinkCount; ++i) {
        const AboutLink& link = kAboutLinks[i];
        const bool hovered = (i == hoveredAboutLink_);

        Color fill{};
        Color border{};
        Color textColor{255, 250, 240, 255};
        float fontSize = 26.0f;

        switch (link.style) {
        case AboutLinkStyle::GitHub:
            fill = hovered ? Color{56, 62, 74, 255} : Color{36, 41, 47, 255};
            border = hovered ? Color{220, 68, 55, 255} : Color{88, 96, 105, 255};
            break;
        case AboutLinkStyle::LinkedIn:
            fill = hovered ? Color{18, 125, 224, 255} : Color{10, 102, 194, 255};
            border = hovered ? Color{255, 210, 80, 255} : Color{110, 175, 235, 255};
            break;
        case AboutLinkStyle::Repo:
            fill = hovered ? Color{158, 52, 34, 255} : Color{122, 54, 28, 255};
            border = hovered ? Color{255, 206, 75, 255} : Color{210, 148, 54, 255};
            fontSize = 30.0f;
            break;
        }

        DrawRectangleRounded(link.bounds, 0.25f, 8, fill);
        DrawRectangleRoundedLinesEx(link.bounds, 0.25f, 8, hovered ? 3.0f : 2.0f, border);

        const float spacing = 1.5f;
        const Vector2 labelSize = MeasureTextEx(font, link.label, fontSize, spacing);
        DrawTextEx(
            font,
            link.label,
            {
                link.bounds.x + (link.bounds.width - labelSize.x) * 0.5f,
                link.bounds.y + (link.bounds.height - labelSize.y) * 0.5f
            },
            fontSize,
            spacing,
            textColor
        );
    }

    const char* footer = "Press ESC to return to Main Menu";
    constexpr float kFooterSize = 26.0f;
    constexpr float kFooterSpacing = 1.5f;
    const Vector2 footerSize = MeasureTextEx(font, footer, kFooterSize, kFooterSpacing);
    DrawTextEx(
        font,
        footer,
        {kCenterX - footerSize.x * 0.5f, 758.0f},
        kFooterSize,
        kFooterSpacing,
        {110, 82, 58, 230}
    );
}

} // namespace game::ui
