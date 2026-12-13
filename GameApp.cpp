#include "GameApp.h"
#include "MenuState.h"
#include <algorithm>

GameApp::GameApp() {
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 4;
    // UI memakai koordinat logis tetap 1400x900 (lihat Config.h): non-resizable agar klik presisi.
    window.create(sf::VideoMode({screenWidth, screenHeight}), "8 BALL POOL | Dua Pemain",
                  sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed, settings);
    window.setFramerateLimit(60);
    window.setMouseCursorVisible(true);
    changeState(std::make_unique<MenuState>(this));
    applyStateChange();
}

void GameApp::run() {
    sf::Clock clock;
    while (window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
        }
        if (!window.isOpen()) break;
        if (currentState) {
            currentState->handleInput();
            if (!window.isOpen()) break;
            applyStateChange();
            currentState->update(dt);
            applyStateChange();
        }
        if (!window.isOpen()) break;
        window.clear(sf::Color(11, 20, 31));
        if (currentState) currentState->render();
        window.display();
    }
}

void GameApp::changeState(std::unique_ptr<State> newState) {
    // Hindari menghancurkan state ketika handleInput/update masih dieksekusi.
    pendingState = std::move(newState);
}

void GameApp::applyStateChange() {
    if (pendingState) currentState = std::move(pendingState);
}
