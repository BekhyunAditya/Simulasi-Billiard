#pragma once
#include "Anim.h"
#include <SFML/Graphics.hpp>

class AudioManager;

// Panel "PENGATURAN": slider volume Master, Musik, SFX dan tombol Kembali.
// Gayanya sama dengan panel jeda (panel_jeda.png, judul putih berbayang, tombol hijau).
// Dipakai di menu utama dan di dalam permainan.
class SettingsPanel {
public:
    void open();
    void close();
    bool isOpen() const { return visible; }
    // Mengembalikan true bila tombol Kembali ditekan (pemanggil lalu menutup panel).
    bool handleInput(sf::Vector2f mouse, bool pressed, bool justPressed, AudioManager& audio);
    void update(float dt, sf::Vector2f mouse);
    void draw(sf::RenderWindow& window, const sf::Font& font, const AudioManager& audio) const;

    // Tombol roda gigi kecil (sama gaya dengan tombol jeda) untuk membuka panel ini.
    static void drawGearButton(sf::RenderTarget& target, const sf::FloatRect& area, float hover, float time);

private:
    bool visible = false;
    float time = 10.f;        // sejak panel dibuka (animasi pop)
    int dragging = -1;        // slider yang sedang ditarik
    sf::Vector2f mouse{};
    anim::Hover hover;
};
