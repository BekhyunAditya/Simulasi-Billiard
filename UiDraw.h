#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace ui {
inline const sf::Color background(11, 20, 31);
inline const sf::Color panel(23, 37, 51);
inline const sf::Color outline(57, 79, 91);
inline const sf::Color mint(91, 226, 180);
inline const sf::Color amber(255, 201, 105);
inline const sf::Color white(240, 247, 246);
inline const sf::Color muted(154, 174, 184);

inline void rect(sf::RenderTarget& window, sf::FloatRect area, sf::Color fill,
                 sf::Color border = sf::Color::Transparent, float thickness = 0.f) {
    sf::RectangleShape shape(area.size);
    shape.setPosition(area.position);
    shape.setFillColor(fill);
    if (thickness > 0.f) {
        shape.setOutlineThickness(thickness);
        shape.setOutlineColor(border);
    }
    window.draw(shape);
}

// Persegi panjang bersudut bulat (dipakai gambar bawaan bila asset tidak ada).
inline void roundedRect(sf::RenderTarget& target, sf::FloatRect area, float radius, sf::Color fill,
                        sf::Color border = sf::Color::Transparent, float thickness = 0.f) {
    radius = std::min(radius, std::min(area.size.x, area.size.y) / 2.f);
    constexpr int arcPoints = 8;
    sf::ConvexShape shape;
    shape.setPointCount(arcPoints * 4);
    const sf::Vector2f corners[4] = {
        {area.position.x + area.size.x - radius, area.position.y + radius},
        {area.position.x + area.size.x - radius, area.position.y + area.size.y - radius},
        {area.position.x + radius, area.position.y + area.size.y - radius},
        {area.position.x + radius, area.position.y + radius}};
    for (int c = 0; c < 4; ++c) {
        for (int i = 0; i < arcPoints; ++i) {
            const float a = (-90.f + c * 90.f + 90.f * i / (arcPoints - 1)) * 3.14159265f / 180.f;
            shape.setPoint(static_cast<std::size_t>(c * arcPoints + i),
                           corners[c] + sf::Vector2f(std::cos(a), std::sin(a)) * radius);
        }
    }
    shape.setFillColor(fill);
    if (thickness > 0.f) {
        shape.setOutlineThickness(thickness);
        shape.setOutlineColor(border);
    }
    target.draw(shape);
}

// Warna campuran a -> b (k 0..1).
inline sf::Color mix(sf::Color a, sf::Color b, float k) {
    k = std::clamp(k, 0.f, 1.f);
    const auto lerp = [k](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * k);
    };
    return sf::Color(lerp(a.r, b.r), lerp(a.g, b.g), lerp(a.b, b.b), lerp(a.a, b.a));
}

// Persegi panjang bersudut bulat dengan gradasi kiri -> kanan (seperti tombol hijau desain).
inline void roundedGradientRect(sf::RenderTarget& target, sf::FloatRect area, float radius,
                                sf::Color left, sf::Color right) {
    if (area.size.x <= 0.f || area.size.y <= 0.f) return;
    radius = std::min(radius, std::min(area.size.x, area.size.y) / 2.f);
    constexpr int arcPoints = 8;
    const auto colorAt = [&](float x) { return mix(left, right, (x - area.position.x) / area.size.x); };
    const sf::Vector2f corners[4] = {
        {area.position.x + area.size.x - radius, area.position.y + radius},
        {area.position.x + area.size.x - radius, area.position.y + area.size.y - radius},
        {area.position.x + radius, area.position.y + area.size.y - radius},
        {area.position.x + radius, area.position.y + radius}};
    sf::VertexArray fan(sf::PrimitiveType::TriangleFan);
    const sf::Vector2f center = area.position + area.size / 2.f;
    fan.append(sf::Vertex{center, colorAt(center.x)});
    for (int c = 0; c < 4; ++c) {
        for (int i = 0; i < arcPoints; ++i) {
            const float a = (-90.f + c * 90.f + 90.f * i / (arcPoints - 1)) * 3.14159265f / 180.f;
            const sf::Vector2f p = corners[c] + sf::Vector2f(std::cos(a), std::sin(a)) * radius;
            fan.append(sf::Vertex{p, colorAt(p.x)});
        }
    }
    const sf::Vertex first = fan[1];
    fan.append(first);
    target.draw(fan);
}

inline void circle(sf::RenderTarget& target, sf::Vector2f center, float radius, sf::Color fill,
                   sf::Color border = sf::Color::Transparent, float thickness = 0.f) {
    sf::CircleShape shape(radius, 40);
    shape.setOrigin({radius, radius});
    shape.setPosition(center);
    shape.setFillColor(fill);
    if (thickness > 0.f) {
        shape.setOutlineThickness(thickness);
        shape.setOutlineColor(border);
    }
    target.draw(shape);
}

// Ikon roda gigi (tombol pengaturan). `hole` = warna lubang di tengah (warna latar tombol).
inline void gearIcon(sf::RenderTarget& target, sf::Vector2f center, float radius, sf::Color color,
                     sf::Color hole, float rotationDegrees = 0.f) {
    for (int i = 0; i < 4; ++i) {   // 4 batang melintang = 8 gigi
        sf::RectangleShape tooth({radius * 0.42f, radius * 2.f});
        tooth.setOrigin(tooth.getSize() / 2.f);
        tooth.setPosition(center);
        tooth.setRotation(sf::degrees(rotationDegrees + 45.f * static_cast<float>(i)));
        tooth.setFillColor(color);
        target.draw(tooth);
    }
    circle(target, center, radius * 0.74f, color);
    circle(target, center, radius * 0.32f, hole);
}

inline void centered(sf::RenderTarget& window, const sf::Font& font,
                     const std::string& label, sf::Vector2f center, unsigned size,
                     sf::Color color = white) {
    sf::Text text(font, label, size);
    text.setFillColor(color);
    const auto bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x * .5f,
                    bounds.position.y + bounds.size.y * .5f});
    text.setPosition(center);
    window.draw(text);
}

inline void text(sf::RenderTarget& window, const sf::Font& font,
                 const std::string& label, sf::Vector2f position, unsigned size,
                 sf::Color color = white) {
    sf::Text shape(font, label, size);
    shape.setFillColor(color);
    shape.setPosition(position);
    window.draw(shape);
}

// fontSize ditambahkan di akhir (default 19 seperti sebelumnya).
inline void button(sf::RenderTarget& window, const sf::Font& font,
                   sf::FloatRect area, const std::string& label,
                   bool hovered, bool primary = false, bool danger = false,
                   unsigned fontSize = 19) {
    const sf::Color fill = primary ? (hovered ? sf::Color(113, 241, 193) : mint)
                            : danger ? (hovered ? sf::Color(140, 65, 79) : sf::Color(103, 49, 63))
                            : (hovered ? sf::Color(49, 75, 88) : panel);
    rect(window, area, fill, primary ? mint : outline, 1.5f);
    centered(window, font, label,
             {area.position.x + area.size.x / 2.f, area.position.y + area.size.y / 2.f},
             fontSize, primary ? sf::Color(13, 38, 37) : white);
}

inline void billiardBall(sf::RenderTarget& window, sf::Vector2f position,
                         float radius, sf::Color color,
                         const sf::Font* font = nullptr, const std::string& number = "") {
    sf::CircleShape shadow(radius + 3.f);
    shadow.setOrigin({radius + 3.f, radius + 3.f});
    shadow.setPosition({position.x + 3.f, position.y + 5.f});
    shadow.setFillColor(sf::Color(4, 18, 20, 110));
    window.draw(shadow);
    sf::CircleShape circle(radius);
    circle.setOrigin({radius, radius});
    circle.setPosition(position);
    circle.setFillColor(color);
    circle.setOutlineThickness(1.7f);
    circle.setOutlineColor(sf::Color(8, 25, 28));
    window.draw(circle);
    sf::CircleShape highlight(radius * .22f);
    highlight.setOrigin({radius * .22f, radius * .22f});
    highlight.setPosition({position.x - radius * .36f, position.y - radius * .4f});
    highlight.setFillColor(sf::Color(255, 255, 255, 105));
    window.draw(highlight);
    if (font && !number.empty()) {
        // Angka dua digit: cakram sedikit lebih besar dan huruf lebih kecil agar muat.
        const bool twoDigits = number.size() > 1;
        const float diskRadius = radius * (twoDigits ? .52f : .45f);
        sf::CircleShape disk(diskRadius);
        disk.setOrigin({diskRadius, diskRadius});
        disk.setPosition(position);
        disk.setFillColor(sf::Color::White);
        window.draw(disk);
        centered(window, *font, number, position,
                 static_cast<unsigned>(radius * (twoDigits ? .6f : .9f)),
                 sf::Color(21, 28, 34));
    }
}
} // namespace ui
