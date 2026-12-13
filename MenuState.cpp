#include "MenuState.h"
#include "GameApp.h"
#include "PlayState.h"
#include "Ball.h"
#include "FontLoader.h"
#include "UiDraw.h"
#include "Assets.h"
#include "Config.h"
#include <cmath>
#include <memory>
#include <string>

// Posisi diambil dari mockup menu. Bagian kiri (judul, tombol) memakai rumus skala
// di Config.h; meja di kanan dirapatkan ke tepi kanan layar, seperti di desain.
namespace {
const sf::FloatRect titleArea({141.5f, 147.7f}, {489.4f, 215.0f});
const sf::FloatRect playButton({149.3f, 455.6f}, {377.0f, 81.9f});
const sf::FloatRect rulesButton({149.3f, 560.6f}, {377.0f, 81.9f});
const sf::FloatRect exitButton({149.3f, 666.6f}, {377.0f, 81.9f});

const sf::FloatRect menuTableArea({714.7f, 110.6f}, {685.3f, 711.6f});
const sf::FloatRect menuRackArea({1012.8f, 342.2f}, {259.7f, 313.1f});   // segitiga, ujung ke KANAN
const sf::Vector2f rackApex(1204.1f, 497.8f);                             // bola di ujung segitiga
constexpr float rackColumnStep = 37.0f;
constexpr float rackRowStep = 48.75f;
constexpr float menuBallRadius = 18.3f;
const sf::Vector2f stickTipTop(1170.3f, 284.5f);      // stik atas: merah (stik_p2.png)
const sf::Vector2f stickTipBottom(1170.3f, 332.8f);   // stik bawah: biru (stik_p1.png)
constexpr float menuStickLength = 422.f;

// Panel aturan memakai panel jeda.
const sf::FloatRect panelArea({258.8f, 34.4f}, {855.6f, 858.3f});
const sf::FloatRect panelBody({359.7f, 129.9f}, {661.1f, 661.1f});
const sf::FloatRect backButton({469.4f, 675.9f}, {441.6f, 81.6f});
// Tombol pengaturan (roda gigi), posisi sama dengan tombol jeda di layar permainan.
const sf::FloatRect settingsButton({1300.f, 24.f}, {52.f, 52.f});

void boldText(sf::RenderTarget& target, const sf::Font& font, const std::string& label,
              sf::Vector2f anchor, unsigned size, float alignX, sf::Color color = ui::white) {
    sf::Text text(font, label, size);
    text.setFillColor(color);
    const auto bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x * alignX,
                    bounds.position.y + bounds.size.y * .5f});
    text.setPosition(anchor);
    target.draw(text);
}
}

MenuState::MenuState(GameApp* app) : State(app) {
    loadGameFont(font);
    mouseWasPressed = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
}

void MenuState::handleInput() {
    const bool pressed = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    mousePosition = app->window.mapPixelToCoords(sf::Mouse::getPosition(app->window));
    const bool clicked = app->window.hasFocus() && pressed && !mouseWasPressed;
    mouseWasPressed = pressed;
    if (settings.isOpen()) {
        const bool escape = app->window.hasFocus() && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape);
        if (settings.handleInput(mousePosition, pressed, clicked, app->audio) || escape) {
            settings.close();
            app->audio.save();
        }
        return;
    }
    if (!clicked) return;
    if (showRules) {
        if (backButton.contains(mousePosition)) showRules = false;
        return;
    }
    if (settingsButton.contains(mousePosition)) {
        settings.open();
        return;
    }
    if (playButton.contains(mousePosition))
        app->changeState(std::make_unique<PlayState>(app));
    else if (rulesButton.contains(mousePosition)) {
        showRules = true;
        rulesTime = 0.f;
    }
    else if (exitButton.contains(mousePosition)) app->window.close();
}

void MenuState::update(float dt) {
    elapsed += dt;
    rulesTime += dt;
    settings.update(dt, mousePosition);
    const auto over = [&](const sf::FloatRect& r) { return r.contains(mousePosition); };
    const bool free = !showRules && !settings.isOpen();
    hover.update(0, free && over(playButton), dt);
    hover.update(1, free && over(rulesButton), dt);
    hover.update(2, free && over(exitButton), dt);
    hover.update(3, showRules && over(backButton), dt);
    hover.update(4, free && over(settingsButton), dt);
}

namespace {
// Animasi masuk: nilai 0..1 yang mulai setelah `delay` detik dan selesai dalam `duration`.
float appear(float elapsed, float delay, float duration) {
    return anim::easeOutCubic((elapsed - delay) / duration);
}
sf::FloatRect shifted(sf::FloatRect r, sf::Vector2f by) { r.position += by; return r; }
}

void MenuState::drawBackground() {
    auto& w = app->window;
    assets::drawBackdrop(w);   // background.png + #002c44 opacity 80%

    // Judul turun sambil muncul, lalu melayang pelan.
    const float titleIn = appear(elapsed, 0.f, 0.55f);
    const sf::FloatRect title = shifted(titleArea, {0.f, -30.f * (1.f - titleIn) + 3.f * std::sin(elapsed * 1.5f)});
    if (const sf::Texture* tex = assets::texture(assets::menuTitle)) {
        assets::drawStretched(w, *tex, title, static_cast<std::uint8_t>(255.f * titleIn));
    } else {
        boldText(w, font, "8 BALL", {titleArea.position.x + 15.f, titleArea.position.y + 50.f}, 96, 0.f);
        boldText(w, font, "POOL", {titleArea.position.x + 15.f, titleArea.position.y + 160.f}, 96, 0.f);
    }
    // Tombol masuk dari kiri satu per satu.
    const struct { const std::string& file; sf::FloatRect rect; const char* label; bool primary, danger; } buttons[] = {
        {assets::buttonStart, playButton, "MULAI SEKARANG", true, false},
        {assets::buttonRules, rulesButton, "ATURAN SINGKAT", false, false},
        {assets::buttonQuitMenu, exitButton, "KELUAR GAME", false, true}};
    for (int i = 0; i < 3; ++i) {
        const float in = appear(elapsed, 0.2f + 0.09f * i, 0.45f);
        assets::drawButton(w, font, buttons[i].file, shifted(buttons[i].rect, {-50.f * (1.f - in), 0.f}),
                           buttons[i].label, hover(i), buttons[i].primary, buttons[i].danger, 22,
                           static_cast<std::uint8_t>(255.f * in));
    }
}

void MenuState::drawTablePreview() {
    auto& w = app->window;
    // Meja beserta isinya masuk dari kanan (view digeser, jadi semua ikut bergerak).
    const float tableIn = appear(elapsed, 0.05f, 0.7f);
    sf::View view = w.getDefaultView();
    view.move({-140.f * (1.f - tableIn), 0.f});
    w.setView(view);
    // Meja (terpotong di tepi kanan layar).
    if (const sf::Texture* tex = assets::texture(assets::menuTable)) {
        assets::drawStretched(w, *tex, menuTableArea);
    } else {
        ui::roundedRect(w, {menuTableArea.position, menuTableArea.size + sf::Vector2f(60.f, 0.f)}, 36.f,
                        sf::Color(253, 230, 195));
        ui::rect(w, {menuTableArea.position + sf::Vector2f(60.f, 60.f),
                     menuTableArea.size - sf::Vector2f(60.f, 120.f)}, sf::Color(158, 192, 138));
    }

    // Segitiga rak (gambar rak.png dicerminkan supaya ujungnya ke kanan).
    if (const sf::Texture* tex = assets::texture(assets::rack))
        assets::drawStretched(w, *tex, menuRackArea, 255, true);

    // Bola tersusun di dalam rak: kolom 0 = ujung kanan (1 bola), kolom 4 = sisi kiri (5 bola).
    const int rack[5][5] = {
        {1, 0, 0, 0, 0},
        {9, 2, 0, 0, 0},
        {10, 8, 3, 0, 0},
        {4, 11, 12, 5, 0},
        {6, 13, 7, 14, 15}};
    for (int column = 0; column < 5; ++column) {
        for (int row = 0; row <= column; ++row) {
            const int id = rack[column][row];
            const sf::Vector2f center(rackApex.x - column * rackColumnStep,
                                      rackApex.y + (row - column * .5f) * rackRowStep);
            if (cfg::rollingBalls) {
                // Bola 3D yang sama dengan bola di meja permainan (angka diputar acak seperti rack).
                Ball ball(id, id == 8 ? EIGHT : (id < 8 ? SOLID : STRIPE), center);
                ball.radius = menuBallRadius;
                ball.renderRolling(w, font);
            } else if (const sf::Texture* tex = assets::texture(assets::ballFile(id))) {
                assets::drawBall(w, *tex, center, menuBallRadius);
            } else {
                ui::billiardBall(w, center, menuBallRadius, ballColorForId(id), &font, std::to_string(id));
            }
        }
    }

    // Dua stik mendatar, ujungnya di kiri dan badannya keluar layar di kanan.
    const std::pair<sf::Vector2f, int> sticks[] = {{stickTipTop, 2}, {stickTipBottom, 1}};
    for (const auto& stick : sticks) {
        // Stik maju-mundur pelan, bergantian, seperti siap memukul.
        const float nudge = 6.f * std::sin(elapsed * 1.8f + (stick.second == 1 ? 1.6f : 0.f));
        const sf::Vector2f tip = stick.first + sf::Vector2f(nudge, 0.f);
        if (const sf::Texture* tex = assets::cueTexture(stick.second)) {
            assets::drawStick(w, *tex, tip, sf::degrees(0.f), menuStickLength);
        } else {
            ui::rect(w, {tip - sf::Vector2f(0.f, 6.f), {menuStickLength, 12.f}}, sf::Color(246, 204, 112));
            ui::rect(w, {tip - sf::Vector2f(0.f, 6.f), {18.f, 12.f}},
                     stick.second == 1 ? sf::Color(45, 140, 230) : sf::Color(228, 62, 58));
        }
    }
    w.setView(w.getDefaultView());
}

void MenuState::drawRulesPanel() {
    auto& w = app->window;
    // Sama dengan panel jeda: lapisan gelap memudar masuk, panel "pop".
    ui::rect(w, {{0.f, 0.f}, {cfg::screenWidthF, cfg::screenHeightF}},
             sf::Color(assets::backdrop.r, assets::backdrop.g, assets::backdrop.b,
                       static_cast<std::uint8_t>(assets::dimOverlayAlpha * anim::easeOutCubic(rulesTime / 0.2f))));
    w.setView(anim::scaledView(w, panelBody.position + panelBody.size / 2.f,
                               0.85f + 0.15f * anim::easeOutBack(rulesTime / 0.32f)));
    if (const sf::Texture* tex = assets::texture(assets::pausePanel))
        assets::drawStretched(w, *tex, panelArea);
    else
        ui::roundedRect(w, panelBody, 46.f, assets::backdrop, sf::Color(0, 79, 114), 12.f);

    const float cx = panelBody.position.x + panelBody.size.x / 2.f;
    boldText(w, font, "ATURAN SINGKAT", {cx, 205.f}, 42, .5f);
    const std::string rules[] = {
        "01   Meja terbuka: bola sah pertama menentukan solid/stripe.",
        "02   Pukul bola kelompok sendiri terlebih dahulu.",
        "03   Bola sendiri masuk sah? Giliran berlanjut.",
        "04   Salah sasaran, scratch, atau tanpa rail/pocket: foul.",
        "05   Foul = giliran lawan + bebas posisi bola putih.",
        "06   Habiskan kelompok sebelum memasukkan bola 8.",
        "07   Bola 8 masuk terlalu awal / saat foul = kalah.",
        "08   Bidik dengan mouse, tahan klik, lalu lepaskan."
    };
    for (int i = 0; i < 8; ++i)
        ui::text(w, font, rules[i], {panelBody.position.x + 42.f, 262.f + i * 47.f}, 16,
                 i == 7 ? ui::mint : ui::white);
    assets::drawButton(w, font, assets::buttonMenu, backButton, "KEMBALI", hover(3));
    w.setView(w.getDefaultView());
}

void MenuState::render() {
    drawBackground();
    drawTablePreview();
    SettingsPanel::drawGearButton(app->window, settingsButton, hover(4), elapsed);
    if (showRules) drawRulesPanel();
    else if (settings.isOpen()) settings.draw(app->window, font, app->audio);
}
