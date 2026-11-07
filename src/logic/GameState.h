#pragma once

namespace game::logic {

class GameState {
public:
    GameState();
    ~GameState() = default;

    void update(float deltaTime);
    void render() const;
    bool shouldClose() const;

private:
    bool running_{true};
    float elapsedTime_{0.0f};
};

} // namespace game::logic

