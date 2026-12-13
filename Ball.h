#pragma once
#include <SFML/Graphics.hpp>

// UNASSIGNED dipakai untuk kelompok pemain saat meja masih terbuka.
enum BallType { WHITE, SOLID, STRIPE, EIGHT, UNASSIGNED };

// Warna bola menurut nomor (dipakai bola di meja dan indikator bola masuk).
sf::Color ballColorForId(int id);

class Ball {
public:
    int id;
    BallType type;
    sf::Vector2f position;
    sf::Vector2f velocity;
    // Kecepatan titik sentuh akibat putaran bola. Sama dengan velocity saat bola
    // menggelinding murni; berbeda saat meluncur (baru dipukul / baru ditumbuk).
    sf::Vector2f rollVelocity;
    float radius;
    bool isActive;
    // Orientasi 3D bola (matriks rotasi 3x3, baris demi baris) untuk tampilan menggelinding.
    // Sumbu: x kanan, y bawah, z menjauhi penonton (masuk layar). Titik menghadap penonton: z < 0.
    float orientation[9];
    sf::CircleShape shape;

    Ball(int id, BallType type, sf::Vector2f startPos);
    void update(float dt);
    void resetOrientation();   // angka menghadap ke atas (dipakai saat rack dan bola putih ditaruh)
    // Gesekan kain: meluncur (slide) sampai menggelinding, lalu hambatan gulir (roll).
    void applyFriction(float slideDecel, float rollDecel, float dt);
    void render(sf::RenderWindow& window, const sf::Font& font);
    void renderRolling(sf::RenderWindow& window, const sf::Font& font) const;
};
