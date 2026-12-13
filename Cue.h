#pragma once
#include <SFML/Graphics.hpp>
#include "Ball.h"

class Cue {
public:
    sf::Vector2f origin{0.f, 0.f};
    float angle = 0.f;
    float chargeRatio = 0.f; // 0..1, ditampilkan sebagai power
    bool isAiming = false;
    int playerId = 1;        // menentukan warna stik: 1 = biru, 2 = merah

    void setChargeRatio(float ratio);
    void handleInput(sf::Vector2f mousePos, const Ball& cueBall, bool canAim);
    sf::Vector2f aimDirection() const;
    void render(sf::RenderWindow& window) const;
};
