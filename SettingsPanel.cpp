#include "SettingsPanel.h"
#include "AudioManager.h"
#include "Assets.h"
#include "Config.h"
#include "UiDraw.h"
#include <algorithm>
#include <cmath>
#include <string>

// Tata letak di dalam panel jeda (kotak gelap 359,7..1020,8 x 129,9..791).
namespace {
const sf::FloatRect panelArea({258.8f, 34.4f}, {855.6f, 858.3f});   // seluruh panel_jeda.png, termasuk pendar
const sf::FloatRect panelBody({359.7f, 129.9f}, {661.1f, 661.1f});  // kotak gelap
constexpr float centerX = 690.25f;
constexpr float titleY = 214.f;
constexpr float subtitleY = 268.f;
constexpr float firstRowY = 365.f;
constexpr float rowStep = 98.f;
constexpr float rowLeft = 405.f, rowRight = 976.f, rowHeight = 78.f;
constexpr float labelX = 432.f;
constexpr float trackLeft = 568.f, trackRight = 862.f, trackHeight = 14.f;
constexpr float valueX = 920.f;
constexpr float knobRadius = 15.f;
const sf::FloatRect backButton({469.4f, 675.9f}, {441.6f, 81.6f});
enum { HoverBack = 10 };

// Warna dari aset desain.
const sf::Color greenLeft(19, 154, 65), greenRight(23, 203, 104);   // tombol_lanjutkan.png
const sf::Color navy(2, 66, 102);                                   // tombol_ulangi.png
const sf::Color panelBorder(0, 79, 114);                            // bingkai panel_jeda.png
const sf::Color titleShadow(3, 52, 73);                             // bayangan judul_jeda.png
const sf::Color trackDark(0, 24, 40);

const char* const labels[3] = {"Master", "Musik", "SFX"};

float rowCenterY(int i) { return firstRowY + rowStep * static_cast<float>(i); }

sf::FloatRect sliderHitArea(int i) {
    return {{trackLeft - 16.f, rowCenterY(i) - 24.f}, {trackRight - trackLeft + 32.f, 48.f}};
}

float valueFromMouse(float x) {
    return std::round(std::clamp((x - trackLeft) / (trackRight - trackLeft), 0.f, 1.f) * 100.f);
}

void shadowText(sf::RenderTarget& target, const sf::Font& font, const std::string& label,
                sf::Vector2f anchor, unsigned size, float alignX, sf::Color color, float shadow) {
    sf::Text text(font, label, size);
    const auto bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x * alignX, bounds.position.y + bounds.size.y * .5f});
    if (shadow > 0.f) {
        text.setFillColor(titleShadow);
        text.setPosition(anchor + sf::Vector2f(0.f, shadow));
        target.draw(text);
    }
    text.setFillColor(color);
    text.setPosition(anchor);
    target.draw(text);
}
}

void SettingsPanel::open() {
    visible = true;
    time = 0.f;
    dragging = -1;
}

void SettingsPanel::close() {
    visible = false;
    dragging = -1;
}

bool SettingsPanel::handleInput(sf::Vector2f mousePos, bool pressed, bool justPressed, AudioManager& audio) {
    mouse = mousePos;
    if (!visible) return false;
    if (justPressed) {
        for (int i = 0; i < 3; ++i)
            if (sliderHitArea(i).contains(mouse)) dragging = i;
        if (dragging < 0 && backButton.contains(mouse)) return true;
    }
    if (dragging >= 0) {
        if (pressed) {
            audio.setVolume(static_cast<AudioManager::Channel>(dragging), valueFromMouse(mouse.x));
        } else {
            // Contoh bunyi supaya pemain langsung mendengar volume SFX yang baru.
            if (dragging != AudioManager::Music) audio.playBallHit(0.7f);
            audio.save();
            dragging = -1;
        }
    }
    return false;
}

void SettingsPanel::update(float dt, sf::Vector2f mousePos) {
    mouse = mousePos;
    time += dt;
    for (int i = 0; i < 3; ++i)
        hover.update(i, visible && (dragging == i || (dragging < 0 && sliderHitArea(i).contains(mouse))), dt);
    hover.update(HoverBack, visible && dragging < 0 && backButton.contains(mouse), dt);
}

void SettingsPanel::draw(sf::RenderWindow& w, const sf::Font& font, const AudioManager& audio) const {
    if (!visible) return;
    // Sama dengan panel jeda: lapisan #002c44 memudar masuk, panel "pop" dari 85%.
    ui::rect(w, {{0.f, 0.f}, {cfg::screenWidthF, cfg::screenHeightF}},
             sf::Color(assets::backdrop.r, assets::backdrop.g, assets::backdrop.b,
                       static_cast<std::uint8_t>(assets::dimOverlayAlpha * anim::easeOutCubic(time / 0.2f))));
    w.setView(anim::scaledView(w, panelBody.position + panelBody.size / 2.f,
                               0.85f + 0.15f * anim::easeOutBack(time / 0.32f)));

    if (const sf::Texture* tex = assets::texture(assets::pausePanel))
        assets::drawStretched(w, *tex, panelArea);
    else
        ui::roundedRect(w, panelBody, 46.f, assets::backdrop, panelBorder, 12.f);

    shadowText(w, font, "PENGATURAN", {centerX, titleY}, 48, .5f, sf::Color::White, 5.f);
    shadowText(w, font, "Atur volume musik dan efek suara", {centerX, subtitleY}, 16, .5f,
               sf::Color(150, 186, 206), 0.f);

    for (int i = 0; i < 3; ++i) {
        const float y = rowCenterY(i);
        const float h = hover(i);
        const float value = audio.volume(static_cast<AudioManager::Channel>(i));
        const float t = value / 100.f;

        // Kartu baris (biru tombol sekunder), sedikit lebih terang saat disentuh.
        ui::roundedRect(w, {{rowLeft, y - rowHeight / 2.f}, {rowRight - rowLeft, rowHeight}}, 16.f,
                        ui::mix(sf::Color(navy.r, navy.g, navy.b, 120), sf::Color(navy.r, navy.g, navy.b, 220), h));
        shadowText(w, font, labels[i], {labelX, y}, 24, 0.f, value <= 0.f ? sf::Color(150, 170, 182) : ui::white, 3.f);

        // Jalur slider: dasar gelap, isi gradasi hijau sampai kenop.
        const sf::FloatRect track({trackLeft, y - trackHeight / 2.f}, {trackRight - trackLeft, trackHeight});
        ui::roundedRect(w, track, trackHeight / 2.f, trackDark, panelBorder, 2.f);
        const float knobX = trackLeft + (trackRight - trackLeft) * t;
        if (knobX - trackLeft > 1.f)
            ui::roundedGradientRect(w, {track.position, {knobX - trackLeft, trackHeight}}, trackHeight / 2.f,
                                    greenLeft, ui::mix(greenLeft, greenRight, t));

        // Kenop: putih berbingkai biru, membesar dan berpendar mint saat disentuh / ditarik.
        const float r = knobRadius * (1.f + 0.18f * h);
        if (h > 0.02f)
            ui::circle(w, {knobX, y}, r + 7.f, sf::Color(ui::mint.r, ui::mint.g, ui::mint.b,
                                                         static_cast<std::uint8_t>(70.f * h)));
        ui::circle(w, {knobX, y + 3.f}, r, sf::Color(0, 20, 34, 150));   // bayangan
        ui::circle(w, {knobX, y}, r, sf::Color::White, panelBorder, 4.f);

        // Angka volume (rata kanan di dalam kartu).
        shadowText(w, font, std::to_string(static_cast<int>(value)), {valueX + 38.f, y}, 24, 1.f,
                   value <= 0.f ? sf::Color(150, 170, 182) : ui::white, 3.f);
    }

    // Tombol Kembali: hijau seperti tombol "Lanjutkan", membesar 2,5% saat disentuh.
    const float hb = hover(HoverBack);
    const sf::Vector2f grow = backButton.size * (0.025f * hb);
    const sf::FloatRect button(backButton.position - grow, backButton.size + grow * 2.f);
    ui::roundedRect(w, {button.position + sf::Vector2f(0.f, 5.f), button.size}, 12.f, sf::Color(0, 20, 34, 140));
    ui::roundedGradientRect(w, button, 12.f, ui::mix(greenLeft, sf::Color(40, 190, 95), hb * .5f),
                            ui::mix(greenRight, sf::Color(70, 230, 135), hb * .5f));
    shadowText(w, font, "Kembali", button.position + button.size / 2.f, 32, .5f, sf::Color::White, 0.f);

    w.setView(w.getDefaultView());
}

void SettingsPanel::drawGearButton(sf::RenderTarget& target, const sf::FloatRect& area, float h, float t) {
    const sf::Vector2f grow = area.size * (0.05f * h);
    const sf::Color fill(static_cast<std::uint8_t>(10 + 39 * h), static_cast<std::uint8_t>(36 + 39 * h),
                         static_cast<std::uint8_t>(66 + 42 * h), 210);
    ui::roundedRect(target, {area.position - grow, area.size + grow * 2.f}, 12.f, fill,
                    sf::Color(175, 190, 210, 150), 1.5f);
    // Roda gigi berputar pelan saat kursor di atasnya.
    ui::gearIcon(target, area.position + area.size / 2.f, area.size.x * 0.27f, ui::white,
                 sf::Color(fill.r, fill.g, fill.b), 40.f * t * h);
}
