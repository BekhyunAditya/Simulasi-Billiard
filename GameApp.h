#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include "State.h"
#include "Config.h"
#include "AudioManager.h"

class GameApp {
public:
    static constexpr unsigned screenWidth = cfg::screenWidth;    // 1400
    static constexpr unsigned screenHeight = cfg::screenHeight;  // 900
    AudioManager audio;          // musik latar + sfx, hidup selama game berjalan (dibuat sebelum window)
    sf::RenderWindow window;
    std::unique_ptr<State> currentState;

    GameApp();
    void run();
    void changeState(std::unique_ptr<State> newState);
private:
    std::unique_ptr<State> pendingState;
    void applyStateChange();
};
