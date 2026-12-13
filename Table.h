#pragma once
#include <SFML/Graphics.hpp>
#include "Ball.h"
#include <vector>

// Satu lubang meja. Posisi dihitung dari pivot (ujung luar lubang) dan scale di Config.h.
struct Pocket {
    sf::Vector2f center;      // pusat lubang di layar
    float radius = 0.f;       // radius gambar lubang di layar
    sf::Vector2f toFelt;      // arah (satuan) dari pusat lubang ke felt; sisi terang gambar menghadap ke sini
    bool corner = false;
    // Kanal mulut lubang (dalam ruang PUSAT bola): persegi panjang miring dengan
    // titik awal `mouthOrigin`, sumbu `mouthAxis` (menjauhi felt), panjang u0..u1
    // dan setengah lebar `mouthHalfWidth`.
    sf::Vector2f mouthOrigin;
    sf::Vector2f mouthAxis;
    float mouthU0 = 0.f, mouthU1 = 0.f, mouthHalfWidth = 0.f;
};

class Table {
public:
    sf::FloatRect bounds;                 // area felt = batas fisika
    std::vector<sf::Vector2f> pockets;    // pusat lubang (urutan: kiri atas, tengah atas, kanan atas,
                                          // kiri bawah, tengah bawah, kanan bawah)
    std::vector<Pocket> pocketInfo;       // data lengkap tiap lubang, urutan sama dengan `pockets`
    float pocketRadius;                   // radius masuk terbesar (dipakai untuk info saja)

    Table();
    // margin > 0 memperluas area lubang (dipakai untuk menaruh bola putih).
    bool isPointInPocket(sf::Vector2f point, float margin = 0.f) const;
    bool isBallInPocket(const Ball& ball) const;
    // Radius masuk lubang ke-i: bola jatuh bila pusatnya lebih dekat dari ini.
    float captureRadius(std::size_t index) const;
    // Menjaga pusat bola tetap di area yang boleh dilalui (felt + mulut lubang).
    // Mengembalikan true bila posisi dikoreksi; `normal` = arah dorongan (satuan, ke dalam meja).
    bool constrainBall(sf::Vector2f& position, float radius, sf::Vector2f& normal) const;
    // Kotak tempat gambar meja.png digambar (bingkai luar).
    sf::FloatRect frameRect() const;
    void render(sf::RenderTarget& target) const;

private:
    void buildPockets();
    void renderPockets(sf::RenderTarget& target) const;
    void renderFallback(sf::RenderTarget& target) const;
};
