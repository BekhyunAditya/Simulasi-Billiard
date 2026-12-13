#pragma once
#include <SFML/Graphics.hpp>
#include "UiDraw.h"
#include "Config.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <string>

// =====================================================================
//  ASSET GAMBAR DESAIN
//  Semua gambar ada di folder  assets/images/.  Kalau sebuah file tidak ada,
//  game memakai gambar bawaan (digambar dengan kode).
//  Nama file berbeda? Cukup ubah string di bawah ini.
// =====================================================================
namespace assets {

// ---- Layar permainan ----
inline const std::string background = "background.png";            // latar (ditutup lapisan #002c44, lihat bawah)
inline const std::string table      = "meja.png";                  // meja: bingkai, bantalan, felt (TANPA lubang)
inline const std::string pocket     = "lubang_meja.png";           // satu lubang; digambar 6x, ukuran diatur di Config.h
inline const std::string rack       = "rak.png";                   // segitiga rak, ujung lancip menghadap KIRI
inline const std::string ballReturn = "rel_bola.png";              // rel penampung bola di kanan meja
inline const std::string powerTrack = "jalur_power.png";           // bingkai jalur stik power di kiri meja
inline const std::string cueStickP1 = "stik_p1.png";               // stik BIRU Pemain 1 (vertikal, ujung di atas)
inline const std::string cueStickP2 = "stik_p2.png";               // stik MERAH Pemain 2
inline const std::string cueStick   = "stick.png";                 // cadangan bila stik_p1/stik_p2 tidak ada
inline const std::string badgeP1    = "p1.png";
inline const std::string badgeP2    = "p2.png";
inline const std::string versus     = "vs.png";

// ---- Menu ----
inline const std::string menuTitle   = "judul.png";
inline const std::string menuTable   = "meja_menu.png";
inline const std::string buttonStart = "tombol_mulai.png";
inline const std::string buttonRules = "aturan.png";
inline const std::string buttonQuitMenu = "tombol_keluar.png";

// ---- Jeda ----
inline const std::string pausePanel  = "panel_jeda.png";
inline const std::string pauseTitle  = "judul_jeda.png";
inline const std::string buttonClose = "tombol_tutup.png";
inline const std::string buttonResume = "tombol_lanjutkan.png";
inline const std::string buttonRestart = "tombol_ulangi.png";
inline const std::string buttonMenu  = "tombol_menu.png";          // "Kembali Ke Menu" (jeda dan hasil)
inline const std::string buttonQuit  = "tombol_keluar jeda.png";   // "Keluar Game" versi lebar

// ---- Hasil ----
inline const std::string resultPanel = "panel_hasil.png";
inline const std::string resultTitle = "judul_hasil.png";
inline const std::string crown       = "mahkota.png";
// Letak mahkota emas di dalam mahkota.png (pecahan ukuran gambar); sisanya pendar biru.
// Game menyesuaikan ukuran gambar supaya mahkota emasnya sebesar di desain.
constexpr float crownGoldLeft = 81.f / 399.f;
constexpr float crownGoldTop = 26.f / 222.f;
constexpr float crownGoldWidth = 219.f / 399.f;
constexpr float crownGoldHeight = 150.f / 222.f;
inline const std::string winnerP1    = "pemenang_p1.png";
inline const std::string winnerP2    = "pemenang_p2.png";
inline const std::string buttonReplay = "tombol_main_lagi.png";

// Bola: bola_putih.png, bola_1.png ... bola_15.png (bola_8.png = bola hitam).
inline std::string ballFile(int id) {
    return id == 0 ? std::string("bola_putih.png") : "bola_" + std::to_string(id) + ".png";
}
// Gambar bola punya bayangan di kanan bawah. Badan bolanya (bagian bulat yang
// dipakai fisika) selebar 156/175 gambar dan pusatnya di 83/175 dari kiri-atas.
constexpr float ballBodyScale = 156.f / 175.f;
constexpr float ballBodyCenter = 83.f / 175.f;

// Latar dan lapisan gelap memakai warna #002c44 dengan opacity dikurangi.
inline const sf::Color backdrop(0x00, 0x2c, 0x44);
constexpr std::uint8_t backgroundOverlayAlpha = 204;   // 80% di atas background.png
constexpr std::uint8_t dimOverlayAlpha = 153;          // 60% di atas meja saat jeda / hasil

// Mengembalikan texture dari assets/images/<file>, atau nullptr jika file tidak ada.
// Hasil disimpan di cache, jadi file hanya dibaca sekali.
inline const sf::Texture* texture(const std::string& file) {
    // Sengaja tidak pernah dihapus: texture SFML yang dihancurkan saat program
    // keluar (setelah window tertutup) bisa membuat crash di sebagian driver.
    static auto* cache = new std::map<std::string, std::unique_ptr<sf::Texture>>();
    const auto found = cache->find(file);
    if (found != cache->end()) return found->second.get();

    const std::string paths[] = {
        "assets/images/" + file,
#ifdef BILLIARD_ASSET_DIR
        std::string(BILLIARD_ASSET_DIR) + "/images/" + file,
#endif
    };
    std::unique_ptr<sf::Texture> loaded;
    for (const auto& path : paths) {
        if (!std::ifstream(path).good()) continue;
        auto candidate = std::make_unique<sf::Texture>();
        if (candidate->loadFromFile(path)) {
            candidate->setSmooth(true);
            // Mipmap membuat gambar besar tetap halus (tidak bergerigi) saat diperkecil.
            if (!candidate->generateMipmap())
                std::cerr << "[asset] mipmap gagal untuk " << file << '\n';
            loaded = std::move(candidate);
            break;
        }
    }
    if (!loaded) std::cerr << "[asset] " << file << " tidak ditemukan, memakai gambar bawaan.\n";
    auto& slot = (*cache)[file];
    slot = std::move(loaded);
    return slot.get();
}

// Stik pemain yang sedang giliran; bila file pemain itu tidak ada, pakai stik cadangan.
inline const sf::Texture* cueTexture(int playerId) {
    if (const sf::Texture* tex = texture(playerId == 2 ? cueStickP2 : cueStickP1)) return tex;
    return texture(cueStick);
}

// Gambar texture direntangkan memenuhi kotak tujuan. flipX = dicerminkan kiri-kanan.
inline void drawStretched(sf::RenderTarget& target, const sf::Texture& tex, sf::FloatRect dest,
                          std::uint8_t alpha = 255, bool flipX = false,
                          const sf::BlendMode& blend = sf::BlendAlpha) {
    sf::Sprite sprite(tex);
    const auto size = sf::Vector2f(tex.getSize());
    const float sx = dest.size.x / size.x;
    sprite.setScale({flipX ? -sx : sx, dest.size.y / size.y});
    sprite.setPosition({flipX ? dest.position.x + dest.size.x : dest.position.x, dest.position.y});
    sprite.setColor(sf::Color(255, 255, 255, alpha));
    target.draw(sprite, blend);
}

// Gambar texture tanpa mengubah rasio, menutupi seluruh kotak (kelebihan terpotong layar).
inline void drawCover(sf::RenderTarget& target, const sf::Texture& tex, sf::FloatRect dest) {
    sf::Sprite sprite(tex);
    const auto size = sf::Vector2f(tex.getSize());
    const float scale = std::max(dest.size.x / size.x, dest.size.y / size.y);
    sprite.setOrigin({size.x / 2.f, size.y / 2.f});
    sprite.setScale({scale, scale});
    sprite.setPosition(dest.position + dest.size / 2.f);
    target.draw(sprite);
}

// Gambar texture di tengah titik dengan ukuran tertentu.
inline void drawCentered(sf::RenderTarget& target, const sf::Texture& tex, sf::Vector2f center,
                         sf::Vector2f size, std::uint8_t alpha = 255) {
    drawStretched(target, tex, {center - size / 2.f, size}, alpha);
}

// Gambar bola: badan bola tepat berpusat di `center` dengan radius `radius`;
// bayangan di gambar ikut tampil di luarnya.
inline void drawBall(sf::RenderTarget& target, 
                     const sf::Texture& tex, 
                     sf::Vector2f center,
                     float radius, std::uint8_t alpha = 255) {
    const float size = 2.f * radius / ballBodyScale;
    drawStretched(target, tex, 
                 {center - sf::Vector2f(size, size) * ballBodyCenter, 
                 {size, size}}, alpha);
}

// Gambar stik: ujung stik (tip) diletakkan di titik `tip`, badan stik mengarah ke
// sudut `buttAngle` (arah dari ujung ke pangkal). Gambar stik boleh horizontal
// (ujung di KANAN) atau vertikal (ujung di ATAS); orientasi dideteksi dari ukurannya.
inline void drawStick(sf::RenderTarget& target, 
                      const sf::Texture& tex, 
                      sf::Vector2f tip, sf::Angle buttAngle, 
                      float length) {
    sf::Sprite sprite(tex);
    const auto size = sf::Vector2f(tex.getSize());
    const bool vertical = size.y > size.x;
    const float scale = length / std::max(size.x, size.y);
    sprite.setScale({scale, scale});
    if (vertical) {
        sprite.setOrigin({size.x / 2.f, 0.f});
        sprite.setRotation(buttAngle - sf::degrees(90.f));
    } else {
        sprite.setOrigin({size.x, size.y / 2.f});
        sprite.setRotation(buttAngle + sf::degrees(180.f));
    }
    sprite.setPosition(tip);
    target.draw(sprite);
}

// Tombol bergambar. `hover` 0..1 (berubah halus, lihat anim::Hover): tombol membesar
// sampai 5% dan sedikit lebih terang. `alpha` dipakai animasi muncul.
// Tanpa gambar, tombol digambar seperti biasa dengan teks `label`.
inline void drawButton(sf::RenderTarget& target, const sf::Font& font, const std::string& file,
                       sf::FloatRect area, const std::string& label, float hover,
                       bool primary = false, bool danger = false, unsigned fontSize = 22,
                       std::uint8_t alpha = 255) {
    if (const sf::Texture* tex = texture(file)) {
        const sf::Vector2f grow = area.size * (0.025f * hover);
        const sf::FloatRect dest(area.position - grow, area.size + grow * 2.f);
        drawStretched(target, *tex, dest, alpha);
        if (hover > 0.01f)   // lapisan terang: gambar yang sama dengan blend tambah
            drawStretched(target, *tex, dest, static_cast<std::uint8_t>(45.f * hover * alpha / 255.f),
                          false, sf::BlendAdd);
        return;
    }
    ui::button(target, font, area, label, hover > 0.5f, primary, danger, fontSize);
}

// Latar layar: background.png ditutup #002c44 dengan opacity 80%.
inline void drawBackdrop(sf::RenderTarget& target) {
    const sf::FloatRect screen({0.f, 0.f}, {cfg::screenWidthF, cfg::screenHeightF});
    target.clear(backdrop);
    if (const sf::Texture* tex = texture(background)) drawCover(target, *tex, screen);
    ui::rect(target, screen, sf::Color(backdrop.r, backdrop.g, backdrop.b, backgroundOverlayAlpha));
}

} // namespace assets
