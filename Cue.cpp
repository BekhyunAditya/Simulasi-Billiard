#include "Cue.h"
#include "Config.h"
#include "Assets.h"
#include <algorithm>
#include <cmath>

void Cue::setChargeRatio(float ratio) {
    chargeRatio = std::clamp(ratio, 0.f, 1.f);
}

void Cue::handleInput(sf::Vector2f mousePos, const Ball& cueBall, bool canAim) {
    isAiming = canAim && cueBall.isActive;
    if (!isAiming) return;
    origin = cueBall.position;
    const auto delta = mousePos - origin;
    if (delta.x * delta.x + delta.y * delta.y >= cfg::aimMinDistance * cfg::aimMinDistance)
        angle = std::atan2(delta.y, delta.x);
}

sf::Vector2f Cue::aimDirection() const {
    return {std::cos(angle), std::sin(angle)};
}

void Cue::render(sf::RenderWindow& window) const {
    if (!isAiming) return;
    const sf::Vector2f direction = aimDirection();

    // Garis bidik digambar oleh PlayState::drawAimGuide() (butuh posisi bola lain).

    // Stik mundur saat power terisi. Ujung stik berhenti tepat di depan bola.
    constexpr float tipLength = 10.f;
    constexpr float stickLength = 530.f;   // panjang total stik di meja = 540 px
    constexpr float thickness = 7.f;
    const float back = cfg::ballRadius + 6.f + 70.f * chargeRatio;

    // Gambar stik.png bila ada: ujung stik di depan bola, badan stik ke belakang.
    if (const sf::Texture* tex = assets::cueTexture(playerId)) {
        assets::drawStick(window, *tex, origin - direction * back,
                          sf::radians(angle) + sf::degrees(180.f), stickLength + tipLength);
        return;
    }

    sf::RectangleShape stick({stickLength, thickness});
    stick.setOrigin({0.f, thickness / 2.f});
    stick.setPosition(origin - direction * (back + tipLength + stickLength));
    stick.setRotation(sf::radians(angle));
    stick.setFillColor(sf::Color(190, 139, 86));
    stick.setOutlineThickness(1.f);
    stick.setOutlineColor(sf::Color(85, 54, 35));
    window.draw(stick);

    sf::RectangleShape tip({tipLength, thickness});
    tip.setOrigin({0.f, thickness / 2.f});
    tip.setPosition(origin - direction * (back + tipLength));
    tip.setRotation(sf::radians(angle));
    tip.setFillColor(playerId == 2 ? sf::Color(228, 62, 58) : sf::Color(45, 140, 230));
    window.draw(tip);
}
