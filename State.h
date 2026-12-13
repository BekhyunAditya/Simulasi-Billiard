#pragma once
class GameApp;

class State {
protected:
    GameApp* app;
public:
    State(GameApp* app) : app(app) {}
    virtual ~State() = default;
    virtual void handleInput() = 0;
    virtual void update(float dt) = 0;
    virtual void render() = 0;
};
