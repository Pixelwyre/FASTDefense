#include "ui/GameAssets.h"

#include <string>

namespace game::ui {
namespace {

std::string resolveAssetPath(const char* relativePath) {
    const std::string localPath = std::string("assets/") + relativePath;
    if (FileExists(localPath.c_str())) {
        return localPath;
    }
    return std::string("../assets/") + relativePath;
}

void unloadTex(Texture2D& texture) {
    if (texture.id != 0) {
        UnloadTexture(texture);
        texture = {};
    }
}

void unloadEnemySet(EnemySpriteSet& set) {
    unloadTex(set.idle);
    unloadTex(set.run1);
    unloadTex(set.run2);
    unloadTex(set.attack);
}

} // namespace

GameAssets::~GameAssets() {
    unload();
}

Texture2D GameAssets::loadSpriteTexture(const char* relativePath) {
    const std::string resolved = resolveAssetPath(relativePath);
    Texture2D tex = LoadTexture(resolved.c_str());
    if (tex.id != 0) {
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    }
    return tex;
}

void GameAssets::loadFontOnly() {
    if (pixelFont_.texture.id != 0) {
        return;
    }

    const std::string fontPath = resolveAssetPath("fonts/mota_pixel_bold.otf");
    pixelFont_ = LoadFontEx(fontPath.c_str(), 64, nullptr, 0);
    hasCustomFont_ = (pixelFont_.texture.id != 0 && pixelFont_.texture.id != GetFontDefault().texture.id);
    if (hasCustomFont_) {
        SetTextureFilter(pixelFont_.texture, TEXTURE_FILTER_BILINEAR);
    } else {
        pixelFont_ = GetFontDefault();
    }
}

void GameAssets::loadTowersAndHud() {
    if (towerNormal_.id != 0) {
        return;
    }

    towerNormal_ = loadSpriteTexture("sprites/towers/tower_normal.png");
    towerIce_ = loadSpriteTexture("sprites/towers/tower_ice.png");
    towerTesla_ = loadSpriteTexture("sprites/towers/tower_tesla.png");
    towerArtillery_ = loadSpriteTexture("sprites/towers/tower_artillery.png");
    pauseButton_ = loadSpriteTexture("ui/hud/btn_pause.png");
}

void GameAssets::loadEnemySprites() {
    if (loaded_) {
        return;
    }

    normalEnemy_.idle = loadSpriteTexture("sprites/enemies/normal/enemy_normal_idle.png");
    normalEnemy_.run1 = loadSpriteTexture("sprites/enemies/normal/enemy_normal_run_1.png");
    normalEnemy_.run2 = loadSpriteTexture("sprites/enemies/normal/enemy_normal_run_2.png");
    normalEnemy_.attack = loadSpriteTexture("sprites/enemies/normal/enemy_normal_attack.png");

    striderEnemy_.idle = loadSpriteTexture("sprites/enemies/strider/enemy_strider_idle.png");
    striderEnemy_.run1 = loadSpriteTexture("sprites/enemies/strider/enemy_strider_run_1.png");
    striderEnemy_.run2 = loadSpriteTexture("sprites/enemies/strider/enemy_strider_run_2.png");
    striderEnemy_.attack = loadSpriteTexture("sprites/enemies/strider/enemy_strider_attack.png");

    juggernautEnemy_.idle = loadSpriteTexture("sprites/enemies/juggernaut/enemy_juggernaut_idle.png");
    juggernautEnemy_.run1 = loadSpriteTexture("sprites/enemies/juggernaut/enemy_juggernaut_run_1.png");
    juggernautEnemy_.run2 = loadSpriteTexture("sprites/enemies/juggernaut/enemy_juggernaut_run_2.png");
    juggernautEnemy_.attack = loadSpriteTexture("sprites/enemies/juggernaut/enemy_juggernaut_attack.png");

    loaded_ = true;
}

void GameAssets::load() {
    loadFontOnly();
    loadTowersAndHud();
    loadEnemySprites();
}

void GameAssets::unload() {
    unloadTex(towerNormal_);
    unloadTex(towerIce_);
    unloadTex(towerTesla_);
    unloadTex(towerArtillery_);

    unloadEnemySet(normalEnemy_);
    unloadEnemySet(striderEnemy_);
    unloadEnemySet(juggernautEnemy_);

    unloadTex(pauseButton_);

    if (hasCustomFont_) {
        UnloadFont(pixelFont_);
        hasCustomFont_ = false;
    }
    pixelFont_ = {};
    loaded_ = false;
}

const Texture2D& GameAssets::getTowerTexture(game::entities::TowerType type) const {
    switch (type) {
    case game::entities::TowerType::Normal:
        return towerNormal_;
    case game::entities::TowerType::Ice:
        return towerIce_;
    case game::entities::TowerType::Tesla:
        return towerTesla_;
    case game::entities::TowerType::Artillery:
        return towerArtillery_;
    }
    return towerNormal_;
}

const EnemySpriteSet& GameAssets::getEnemySprites(game::entities::EnemyType type) const {
    switch (type) {
    case game::entities::EnemyType::Normal:
        return normalEnemy_;
    case game::entities::EnemyType::Strider:
        return striderEnemy_;
    case game::entities::EnemyType::Juggernaut:
        return juggernautEnemy_;
    }
    return normalEnemy_;
}

} // namespace game::ui
