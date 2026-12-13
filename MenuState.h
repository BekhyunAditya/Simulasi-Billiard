#pragma once
#include "State.h"
#include "Anim.h"
#include "SettingsPanel.h"
#include <SFML/Graphics.hpp>

class MenuState : public State {
private:
    sf::Font font;
    bool mouseWasPressed = false;
    bool showRules = false;
    float elapsed = 0.f;              // waktu sejak menu dibuka (animasi masuk dan denyut)
    float rulesTime = 10.f;           // sejak panel aturan dibuka
    anim::Hover hover;
    SettingsPanel settings;           // panel volume (tombol roda gigi di kanan atas)
    sf::Vector2f mousePosition{};
    void drawBackground();
    void drawTablePreview();
    void drawRulesPanel();
public:
    explicit MenuState(GameApp* app);
    void handleInput() override;
    void update(float dt) override;
    void render() override;
};
