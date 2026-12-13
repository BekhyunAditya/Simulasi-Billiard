#include "PlayState.h"
#include "GameApp.h"
#include "MenuState.h"
#include "FontLoader.h"
#include "UiDraw.h"
#include "Assets.h"
#include "Config.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>

// Posisi HUD diambil dari desain mockup (lihat rumus skala di Config.h).
namespace {
// ---- Header atas: Pemain 1 | P1 VS P2 | Pemain 2 ----
const sf::FloatRect badgeP1({480.f, 20.f}, {108.f, 108.f});
const sf::FloatRect badgeP2({775.f, 20.f}, {108.f, 108.f});
const sf::FloatRect versusArea({640.5f, 42.9f}, {78.8f, 68.7f});   // seluruh gambar vs.png
constexpr float nameCenterY = 67.f;
constexpr float p1NameRight = 407.f;      // "Pemain 1" rata kanan
constexpr float p2NameLeft = 952.f;       // "Pemain 2" rata kiri
constexpr float hudBallY = 117.f;
constexpr float hudBallRadius = 21.f;
constexpr float hudBallStep = 47.f;
constexpr float p1FirstBallX = 125.f;
constexpr float p2FirstBallX = 961.f;
constexpr float statusCenterX = 691.f;    // tengah meja

// ---- Power (stik vertikal di kiri meja) ----
const sf::FloatRect powerTrack({63.8f, 242.f}, {32.2f, 541.f});
// Ukuran stik di jalur mengikuti desain: 523 px, berjarak 8 px dari atas jalur.
constexpr float powerCueLength = 523.f;
constexpr float powerCueTop = 8.f;
constexpr float powerCueTipShown = 70.f;  // power 100%: ujung stik yang masih terlihat di dasar jalur
constexpr float powerTrackBorder = 4.f;   // tebal bingkai jalur_power.png (isi power di dalamnya)
constexpr int powerSegments = 7;          // garis pembagi isi power, seperti referensi

// ---- Suara tumbukan ----
constexpr float impactMinSpeed = 0.08f * cfg::pxPerMeter;   // tumbukan lebih pelan dari 8 cm/s: tanpa suara
constexpr float impactFullSpeed = 0.6f * cfg::maxShotSpeed; // tumbukan sekeras ini: volume penuh
constexpr int impactSoundsPerFrame = 3;

// ---- Rel bola di kanan meja ----
const sf::FloatRect ballReturnArea({1256.f, 323.f}, {81.f, 502.f});
const sf::FloatRect ballReturnTube({1290.f, 323.f}, {47.f, 502.f});   // hanya untuk gambar bawaan
// Bola di rel hampir selebar salurannya (saluran +-42 px). Jalur pusat saluran diukur dari
// rel_bola.png (162 x 1003): turun lurus di x = 96,5, melengkung (radius 72) ke kiri di
// y = 48 menuju meja. Angka di bawah dalam piksel gambar itu.
constexpr float railBallRadius = 18.f;
constexpr float railImageWidth = 162.f, railImageHeight = 1003.f;
constexpr float railCenterX = 96.5f;       // pusat saluran tegak
constexpr float railBottomY = 995.f;       // dasar saluran (tepi bawah bola)
constexpr float railArcStartY = 120.f;     // lengkung mulai di sini
constexpr float railArcRadius = 72.f;
constexpr float railBallGap = 1.f;

// ---- Waktu giliran ----
constexpr float turnSeconds = 30.f;

// ---- Animasi (detik) ----
constexpr float rackHoldSeconds = 0.6f;   // rak diam di atas bola
constexpr float rackLiftSeconds = 0.55f;  // rak terangkat dan memudar
constexpr float sinkSeconds = 0.28f;      // bola mengecil masuk lubang
constexpr float railDropSeconds = 0.7f;   // bola jatuh di rel kanan
constexpr float panelPopSeconds = 0.32f;  // panel jeda / hasil muncul
constexpr float turnPopSeconds = 0.4f;    // kotak pemain membesar saat giliran berganti
enum ButtonId { BtnPause, BtnClose, BtnResume, BtnReset, BtnMenu, BtnQuit, BtnReplay, BtnResultMenu,
                BtnSettings, BtnPauseSettings };

// ---- Tombol jeda dan pengaturan kecil di pojok kanan atas ----
const sf::FloatRect pauseRect({1300.f, 24.f}, {52.f, 52.f});
const sf::FloatRect settingsRect({1236.f, 24.f}, {52.f, 52.f});

// ---- Panel jeda dan hasil (posisi dari mockup) ----
const sf::FloatRect panelArea({258.8f, 34.4f}, {855.6f, 858.3f});   // seluruh gambar panel, termasuk pendar
const sf::FloatRect panelBody({359.7f, 129.9f}, {661.1f, 661.1f});  // kotak gelap di dalamnya
const sf::FloatRect pauseTitleArea({504.0f, 171.8f}, {377.1f, 106.3f});
const sf::FloatRect closeRect({919.9f, 159.4f}, {72.2f, 71.3f});
// Tombol pengaturan di panel jeda: cermin tombol tutup, di pojok kiri atas panel.
const sf::FloatRect pauseSettingsRect({388.4f, 159.4f}, {72.2f, 71.3f});
const sf::FloatRect resumeRect({467.1f, 354.4f}, {441.6f, 81.6f});
const sf::FloatRect resetRect({467.1f, 453.8f}, {441.6f, 81.6f});
const sf::FloatRect menuRect({467.1f, 553.1f}, {441.6f, 81.6f});
const sf::FloatRect quitRect({467.1f, 650.6f}, {441.6f, 81.6f});

const sf::FloatRect resultTitleArea({442.0f, 172.8f}, {500.2f, 106.1f});
const sf::FloatRect crownArea({491.0f, 274.7f}, {398.4f, 222.2f});
const sf::FloatRect winnerArea({473.7f, 496.9f}, {433.0f, 52.6f});
const sf::FloatRect replayRect({469.4f, 581.3f}, {441.6f, 81.6f});
const sf::FloatRect resultMenuRect({469.4f, 675.9f}, {441.6f, 81.6f});

std::string groupLabel(BallType group) {
    if (group == SOLID) return "SOLID (1-7)";
    if (group == STRIPE) return "STRIPE (9-15)";
    return "Kelompok belum ditentukan";
}

void boldText(sf::RenderTarget& target, const sf::Font& font, const std::string& label,
              sf::Vector2f anchor, unsigned size, float alignX, sf::Color color = ui::white) {
    // alignX: 0 = rata kiri, 0.5 = tengah, 1 = rata kanan; anchor.y = tengah vertikal.
    sf::Text text(font, label, size);
    text.setFillColor(color);
    const auto bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x * alignX,
                    bounds.position.y + bounds.size.y * .5f});
    text.setPosition(anchor);
    target.draw(text);
}
}

PlayState::PlayState(GameApp* app) : State(app) {
    loadGameFont(font);
    resetMatch();
}

void PlayState::resetMatch() {
    physics = PhysicsEngine();
    ruleManager = RuleManager();
    cue = Cue();
    isBallInHand = false;
    shotInProgress = false;
    isPaused = false;
    isCharging = false;
    holdSeconds = 0.f;
    rackTimer = 0.f;
    shownPower = 0.f;
    isDraggingPower = false;
    turnTimeLeft = turnSeconds;
    panelTime = 10.f;
    turnTime = 10.f;
    lastActivePlayer = 1;
    railAge.clear();
    sinking.clear();
    showResult = false;
    winnerId = 0;
    railBalls.clear();
    settings.close();
    settingsFromPause = false;
    mouseWasPressed = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    pauseWasPressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) ||
                      sf::Keyboard::isKeyPressed(sf::Keyboard::Key::P);
    balls.clear();
    balls.reserve(16);

    // Bola putih di head spot (1/4 panjang meja), puncak rack di foot spot (3/4).
    const float centerY = table.bounds.position.y + table.bounds.size.y / 2.f;
    const float headX = table.bounds.position.x + table.bounds.size.x * cfg::headSpotRatio;
    const float footX = table.bounds.position.x + table.bounds.size.x * cfg::footSpotRatio;
    balls.emplace_back(0, WHITE, sf::Vector2f(headX, centerY));

    const int rack[5][5] = {
        {1, 0, 0, 0, 0},
        {9, 2, 0, 0, 0},
        {10, 8, 3, 0, 0},
        {4, 11, 12, 5, 0},
        {6, 13, 7, 14, 15}
    };

    // Rack rapat (lihat Config.h).
    const float spacing = cfg::rackRowStep;
    const float columnStep = cfg::rackColumnStep;
    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column <= row; ++column) {
            const int id = rack[row][column];
            const BallType type = id == 8 ? EIGHT : (id <= 7 ? SOLID : STRIPE);
            const float x = footX + row * columnStep;
            const float y = centerY + (column - row * .5f) * spacing;
            balls.emplace_back(id, type, sf::Vector2f(x, y));
        }
    }
}

bool PlayState::isInsideTable(sf::Vector2f position) const {
    return table.bounds.contains(position);
}

bool PlayState::canPlaceCueBall(sf::Vector2f position) const {
    const float radius = balls.front().radius;
    if (position.x < table.bounds.position.x + radius + 1.f ||
        position.x > table.bounds.position.x + table.bounds.size.x - radius - 1.f ||
        position.y < table.bounds.position.y + radius + 1.f ||
        position.y > table.bounds.position.y + table.bounds.size.y - radius - 1.f)
        return false;
    // Margin = radius bola, supaya bola putih tidak ditaruh menimpa lubang.
    if (table.isPointInPocket(position, radius)) return false;
    for (std::size_t i = 1; i < balls.size(); ++i) {
        if (!balls[i].isActive) continue;
        const auto d = position - balls[i].position;
        const float safe = radius + balls[i].radius + 1.f;
        if (d.x * d.x + d.y * d.y < safe * safe) return false;
    }
    return true;
}

void PlayState::placeCueBall(sf::Vector2f position) {
    Ball& ball = balls.front();
    ball.position = position;
    ball.velocity = {0.f, 0.f};
    ball.rollVelocity = {0.f, 0.f};
    ball.isActive = true;
}

// Ball in hand: bola putih diangkat dari meja (tidak digambar) sampai pemain menaruhnya.
void PlayState::takeCueBallInHand() {
    Ball& ball = balls.front();
    ball.velocity = {0.f, 0.f};
    ball.rollVelocity = {0.f, 0.f};
    ball.isActive = false;
    isBallInHand = true;
}

void PlayState::cancelCharge() {
    isCharging = false;
    isDraggingPower = false;
    holdSeconds = 0.f;
    cue.setChargeRatio(0.f);
}

void PlayState::handleInput() {
    const bool pressed = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    const bool justPressed = app->window.hasFocus() && pressed && !mouseWasPressed;
    const bool justReleased = !pressed && mouseWasPressed;
    mouseWasPressed = pressed;
    mousePosition = app->window.mapPixelToCoords(sf::Mouse::getPosition(app->window));

    const bool pausePressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape) ||
                              sf::Keyboard::isKeyPressed(sf::Keyboard::Key::P);
    const bool pauseToggle = app->window.hasFocus() && pausePressed && !pauseWasPressed;
    pauseWasPressed = pausePressed;

    if (!app->window.hasFocus()) {
        cancelCharge();
        cue.isAiming = false;
        return;
    }
    if (settings.isOpen()) {
        cue.isAiming = false;
        if (pauseToggle || settings.handleInput(mousePosition, pressed, justPressed, app->audio))
            closeSettings();
        return;
    }
    if (showResult) {
        cue.isAiming = false;
        if (justPressed && replayRect.contains(mousePosition)) resetMatch();
        else if (justPressed && resultMenuRect.contains(mousePosition))
            app->changeState(std::make_unique<MenuState>(app));
        return;
    }
    if (pauseToggle) {
        cancelCharge();
        if (isPaused) isPaused = false;
        else openPause();
    }
    if (isPaused) {
        cue.isAiming = false;
        if (justPressed && (resumeRect.contains(mousePosition) || closeRect.contains(mousePosition)))
            isPaused = false;
        else if (justPressed && pauseSettingsRect.contains(mousePosition)) openSettings(true);
        else if (justPressed && resetRect.contains(mousePosition)) resetMatch();
        else if (justPressed && menuRect.contains(mousePosition))
            app->changeState(std::make_unique<MenuState>(app));
        else if (justPressed && quitRect.contains(mousePosition)) app->window.close();
        return;
    }
    if (justPressed && pauseRect.contains(mousePosition)) {
        cancelCharge();
        openPause();
        cue.isAiming = false;
        return;
    }
    if (justPressed && settingsRect.contains(mousePosition)) {
        cancelCharge();
        openSettings(false);
        return;
    }

    if (isBallInHand) {
        cue.isAiming = false;
        cancelCharge();
        if (justPressed && canPlaceCueBall(mousePosition)) {
            placeCueBall(mousePosition);
            isBallInHand = false;
            ruleManager.lastMessage = 
            "Bola putih siap. Bidik, tahan klik, lalu lepaskan.";
        }
        return;
    }

    const bool canShoot = rackIntroDone() && !shotInProgress && balls.front().isActive &&
                          physics.areAllBallsStopped(balls);
    // Saat menarik stik power, arah bidikan dikunci (mouse sedang di jalur power).
    if (!isDraggingPower) cue.handleInput(mousePosition, balls.front(), canShoot);
    if (!canShoot) {
        cancelCharge();
        return;
    }

    // Cara 1 (seperti 8 Ball Pool): tekan stik di samping meja, tarik ke bawah, lepaskan.
    if (justPressed && powerTrack.contains(mousePosition)) {
        isDraggingPower = true;
        isCharging = true;
        dragStartY = mousePosition.y;
        cue.setChargeRatio(0.f);
    }
    if (isDraggingPower) {
        cue.isAiming = true;
        cue.setChargeRatio((mousePosition.y - dragStartY) / cfg::powerDragDistance);
        if (justReleased) {
            if (cue.chargeRatio > 0.02f &&
                physics.shootWithPower(balls.front(), cue.aimDirection(), cue.chargeRatio)) {
                shotInProgress = true;
                app->audio.playCueStrike(cue.chargeRatio);
                ruleManager.lastMessage = "Pukulan dilepas. Menunggu semua bola berhenti...";
            }
            cancelCharge();
            cue.isAiming = false;
        }
        return;
    }

    // Cara 2: tahan klik di meja untuk mengisi power, lepaskan untuk memukul.
    if (justPressed && isInsideTable(mousePosition)) {
        const sf::Vector2f delta = mousePosition - balls.front().position;
        if (delta.x * delta.x + delta.y * delta.y > cfg::aimMinDistance * cfg::aimMinDistance) {
            isCharging = true;
            holdSeconds = 0.f;
            cue.setChargeRatio(0.f);
        }
    }

    if (justReleased && isCharging) {
        if (isInsideTable(mousePosition) &&
            physics.shoot(balls.front(), cue.aimDirection(), std::max(.03f, holdSeconds))) {
            shotInProgress = true;
            app->audio.playCueStrike(PhysicsEngine::chargeForHold(holdSeconds));
            ruleManager.lastMessage = "Pukulan dilepas. Menunggu semua bola berhenti...";
        }
        cancelCharge();
        cue.isAiming = false;
    }
}

bool PlayState::turnClockRunning() const {
    return rackIntroDone() && !shotInProgress && !isPaused && !showResult;
}

bool PlayState::rackIntroDone() const {
    return rackTimer >= rackHoldSeconds + rackLiftSeconds;
}

void PlayState::openPause() {
    isPaused = true;
    panelTime = 0.f;
    cue.isAiming = false;
}

// Panel pengaturan menghentikan permainan seperti jeda. Dibuka dari tombol roda gigi
// di kanan atas (kembali ke permainan) atau dari menu jeda (kembali ke menu jeda).
void PlayState::openSettings(bool fromPause) {
    settingsFromPause = fromPause;
    isPaused = true;
    cue.isAiming = false;
    settings.open();
}

void PlayState::closeSettings() {
    settings.close();
    app->audio.save();
    if (settingsFromPause) panelTime = 0.f;   // menu jeda muncul lagi dengan animasi pop
    else isPaused = false;
    settingsFromPause = false;
}

// Bola beradu: bunyi sfx_pukul, makin keras makin lantang. Dibatasi beberapa bunyi
// per frame supaya break tidak berisik.
void PlayState::playImpactSounds() {
    std::vector<float> impacts = physics.takeImpacts();
    std::sort(impacts.begin(), impacts.end(), std::greater<float>());
    int played = 0;
    for (const float speed : impacts) {
        if (played >= impactSoundsPerFrame || speed < impactMinSpeed) break;
        app->audio.playBallHit(speed / impactFullSpeed);
        ++played;
    }
}

void PlayState::update(float dt) {
    // Animasi tetap berjalan walau permainan dijeda (panel, hover, denyut).
    elapsed += dt;
    // Stik power mengikuti power; saat dilepas cepat kembali ke atas (seperti memukul).
    // Saat dilepas, stik melesat naik dan isi power surut dengan cepat (seperti memukul).
    shownPower = anim::approach(shownPower, isCharging ? cue.chargeRatio : 0.f, isCharging ? 30.f : 20.f, dt);
    settings.update(dt, mousePosition);
    panelTime += dt;
    turnTime += dt;
    if (!isPaused) rackTimer += dt;
    for (auto& age : railAge) age += dt;
    for (auto& ball : sinking) ball.age += dt;
    sinking.erase(std::remove_if(sinking.begin(), sinking.end(),
                                 [](const SinkingBall& b) { return b.age >= sinkSeconds; }),
                  sinking.end());
    if (ruleManager.activePlayerIndex != lastActivePlayer) {
        lastActivePlayer = ruleManager.activePlayerIndex;
        turnTime = 0.f;
    }
    const bool overPanel = isPaused || showResult;
    const bool pauseMenu = isPaused && !settings.isOpen();
    const auto over = [&](const sf::FloatRect& r) { return r.contains(mousePosition); };
    hover.update(BtnPause, !overPanel && over(pauseRect), dt);
    hover.update(BtnSettings, !overPanel && over(settingsRect), dt);
    hover.update(BtnPauseSettings, pauseMenu && over(pauseSettingsRect), dt);
    hover.update(BtnClose, pauseMenu && over(closeRect), dt);
    hover.update(BtnResume, pauseMenu && over(resumeRect), dt);
    hover.update(BtnReset, pauseMenu && over(resetRect), dt);
    hover.update(BtnMenu, pauseMenu && over(menuRect), dt);
    hover.update(BtnQuit, pauseMenu && over(quitRect), dt);
    hover.update(BtnReplay, showResult && over(replayRect), dt);
    hover.update(BtnResultMenu, showResult && over(resultMenuRect), dt);

    if (isPaused || showResult) return;

    // Waktu giliran 30 detik: berjalan selama pemain bisa membidik / menaruh bola putih.
    if (turnClockRunning()) {
        turnTimeLeft -= dt;
        if (turnTimeLeft <= 0.f) {
            cancelCharge();
            cue.isAiming = false;
            ruleManager.timeOut();
            takeCueBallInHand();
            turnTimeLeft = turnSeconds;
            return;
        }
    }
    if (isCharging && !isDraggingPower) {
        holdSeconds = std::min(PhysicsEngine::fullChargeSeconds, holdSeconds + dt);
        cue.setChargeRatio(PhysicsEngine::chargeForHold(holdSeconds));
    }
    if (!shotInProgress) return;
    std::vector<bool> wasActive(balls.size());
    for (std::size_t i = 0; i < balls.size(); ++i) wasActive[i] = balls[i].isActive;
    physics.update(balls, table, dt);
    playImpactSounds();
    for (std::size_t i = 0; i < balls.size(); ++i) {
        // Bola yang baru masuk lubang: animasi mengecil di mulut lubang + bunyi bola masuk.
        if (wasActive[i] && !balls[i].isActive) {
            sinking.push_back({balls[i].id, balls[i].position, 0.f});
            app->audio.playPocket();
        }
    }
    // Bola objek yang baru masuk lubang dimasukkan ke rel kanan sesuai urutan.
    for (const auto& ball : balls) {
        if (ball.id == 0 || ball.isActive) continue;
        if (std::find(railBalls.begin(), railBalls.end(), ball.id) == railBalls.end()) {
            railBalls.push_back(ball.id);
            railAge.push_back(-sinkSeconds);   // jatuh di rel setelah selesai masuk lubang
        }
    }
    if (physics.areAllBallsStopped(balls)) {
        const ShotResult result = physics.getShotResult();
        ruleManager.processShotResult(result);
        shotInProgress = false;
        turnTimeLeft = turnSeconds;   // giliran baru (atau lanjut): waktu penuh lagi
        cue.isAiming = false;
        cancelCharge();
        if (ruleManager.isGameOver) {
            showResult = true;
            panelTime = 0.f;
            winnerId = ruleManager.winnerId;
            return;
        }
        if (ruleManager.isFoul) takeCueBallInHand();
    }
}


// ---------------------------------------------------------------------
//  Gambar layar permainan. Setiap elemen memakai file di assets/images bila ada,
//  dan gambar bawaan (kode) bila belum ada.
// ---------------------------------------------------------------------

void PlayState::drawBackground() {
    auto& w = app->window;
    if (assets::texture(assets::background)) {
        assets::drawBackdrop(w);   // background.png + #002c44 opacity 80%
        return;
    }
    w.clear(sf::Color(8, 56, 96));
    // Bidang-bidang miring transparan seperti latar desain.
    const struct { sf::Vector2f pos, size; float angle; sf::Color color; } shapes[] = {
        {{-120.f, 520.f}, {700.f, 260.f}, -32.f, sf::Color(40, 36, 70, 120)},
        {{980.f, -160.f}, {620.f, 300.f}, 38.f, sf::Color(30, 90, 110, 90)},
        {{900.f, 640.f}, {760.f, 280.f}, -24.f, sf::Color(38, 40, 72, 130)},
        {{200.f, -140.f}, {520.f, 220.f}, 18.f, sf::Color(20, 80, 120, 70)},
    };
    for (const auto& item : shapes) {
        sf::RectangleShape shape(item.size);
        shape.setPosition(item.pos);
        shape.setRotation(sf::degrees(item.angle));
        shape.setFillColor(item.color);
        w.draw(shape);
    }
}

void PlayState::drawRack() {
    // Rak hanya ada di awal: diam sebentar, lalu terangkat ke kanan dan memudar.
    if (rackIntroDone()) return;
    auto& w = app->window;
    const float lift = anim::easeOutCubic((rackTimer - rackHoldSeconds) / rackLiftSeconds);
    const std::uint8_t alpha = static_cast<std::uint8_t>(255.f * (1.f - lift));
    const float slide = 60.f * lift;
    // Posisi segitiga diukur dari bola di ujung rack (sama dengan resetMatch()).
    const float centerY = table.bounds.position.y + table.bounds.size.y / 2.f;
    const float footX = table.bounds.position.x + table.bounds.size.x * cfg::footSpotRatio;
    // Segitiga dibuat setinggi susunan bola + jarak, rasio gambar tetap, dan titik beratnya
    // disejajarkan dengan titik berat tiga bola sudut rack.
    const float r = cfg::ballRadius;
    const float height = 4.f * cfg::rackRowStep + 2.f * r + 2.f * cfg::rackFramePadding * r;
    const float centroidX = footX + cfg::rackColumnStep * 8.f / 3.f;
    const sf::Texture* tex = assets::texture(assets::rack);
    const float width = tex ? height * tex->getSize().x / tex->getSize().y : height * .83f;
    const sf::FloatRect area({centroidX - width * 2.f / 3.f + slide, centerY - height / 2.f}, {width, height});
    if (tex) {
        assets::drawStretched(w, *tex, area, alpha);
        return;
    }
    const float apexX = area.position.x;
    for (const auto& layer : {std::pair<float, sf::Color>(0.f, sf::Color(240, 140, 95)),
                              std::pair<float, sf::Color>(9.f, sf::Color(205, 80, 35))}) {
        const float inset = layer.first + 6.f;
        sf::ConvexShape tri(3);
        tri.setPoint(0, {apexX + inset * 1.9f, centerY});
        tri.setPoint(1, {apexX + width - inset, centerY - height / 2.f + inset * 1.6f});
        tri.setPoint(2, {apexX + width - inset, centerY + height / 2.f - inset * 1.6f});
        tri.setFillColor(sf::Color::Transparent);
        tri.setOutlineThickness(layer.first == 0.f ? 10.f : 3.f);
        sf::Color color = layer.second;
        color.a = alpha;
        tri.setOutlineColor(color);
        w.draw(tri);
    }
}

void PlayState::drawBallIcon(int id, sf::Vector2f center, float radius, std::uint8_t alpha) {
    auto& w = app->window;
    if (const sf::Texture* tex = assets::texture(assets::ballFile(id))) {
        assets::drawBall(w, *tex, center, radius, alpha);
        return;
    }
    if (id == 0) ui::billiardBall(w, center, radius, sf::Color(247, 247, 245));
    else ui::billiardBall(w, center, radius, ballColorForId(id), &font, std::to_string(id));
    if (alpha < 255) {
        sf::CircleShape shade(radius + 2.f);
        shade.setOrigin({radius + 2.f, radius + 2.f});
        shade.setPosition(center);
        shade.setFillColor(sf::Color(8, 40, 70, static_cast<std::uint8_t>(255 - alpha)));
        w.draw(shade);
    }
}

void PlayState::drawBadge(int playerId, const sf::FloatRect& rect, bool active) {
    auto& w = app->window;
    // Saat giliran berpindah, kotak pemain aktif membesar sebentar (maks. 10%).
    float scale = 1.f;
    if (active && turnTime < turnPopSeconds)
        scale += 0.10f * std::sin(3.14159265f * turnTime / turnPopSeconds);
    const sf::Vector2f center = rect.position + rect.size / 2.f;
    const sf::FloatRect area(center - rect.size * (scale / 2.f), rect.size * scale);

    if (const sf::Texture* tex = assets::texture(playerId == 1 ? assets::badgeP1 : assets::badgeP2)) {
        assets::drawStretched(w, *tex, area);
    } else {
        const sf::Color fill = playerId == 1 ? sf::Color(22, 118, 196) : sf::Color(232, 56, 62);
        ui::roundedRect(w, area, 20.f, fill);
        boldText(w, font, "P" + std::to_string(playerId), center, 58, .5f);
    }
    // Penanda giliran sekaligus timer: bingkai mint di tepi kotak pemain aktif yang
    // berkurang searah jarum jam selama 30 detik.
    if (active) drawTurnTimer(area, playerId);
}

namespace {
// Titik-titik di garis tengah bingkai bersudut bulat, searah jarum jam dari tengah atas.
std::vector<sf::Vector2f> roundedOutline(const sf::FloatRect& r, float radius) {
    std::vector<sf::Vector2f> pts;
    const float l = r.position.x, t = r.position.y, ri = l + r.size.x, b = t + r.size.y;
    const auto arc = [&](sf::Vector2f c, float from) {
        for (int i = 0; i <= 8; ++i) {
            const float a = (from + 90.f * i / 8.f) * 3.14159265f / 180.f;
            pts.push_back(c + sf::Vector2f(std::cos(a), std::sin(a)) * radius);
        }
    };
    pts.push_back({(l + ri) / 2.f, t});
    arc({ri - radius, t + radius}, -90.f);
    arc({ri - radius, b - radius}, 0.f);
    arc({l + radius, b - radius}, 90.f);
    arc({l + radius, t + radius}, 180.f);
    pts.push_back({(l + ri) / 2.f, t});
    return pts;
}

// Garis tebal sepanjang `fraction` (0..1) dari polyline, satu draw call.
void strokePath(sf::RenderTarget& target, const std::vector<sf::Vector2f>& pts, float fraction,
                float thickness, sf::Color color) {
    float total = 0.f;
    for (std::size_t i = 1; i < pts.size(); ++i) {
        const sf::Vector2f d = pts[i] - pts[i - 1];
        total += std::sqrt(d.x * d.x + d.y * d.y);
    }
    float remaining = total * std::clamp(fraction, 0.f, 1.f);
    sf::VertexArray tris(sf::PrimitiveType::Triangles);
    for (std::size_t i = 1; i < pts.size() && remaining > 0.f; ++i) {
        sf::Vector2f a = pts[i - 1], b = pts[i];
        const sf::Vector2f d = b - a;
        const float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 1e-3f) continue;
        if (len > remaining) b = a + d * (remaining / len);
        remaining -= len;
        // Sedikit diperpanjang supaya sambungan antarruas tidak berlubang.
        const sf::Vector2f dir = d / len;
        const sf::Vector2f n(-dir.y * thickness / 2.f, dir.x * thickness / 2.f);
        a -= dir * (thickness * 0.25f);
        b += dir * (thickness * 0.25f);
        const sf::Vector2f q[4] = {a + n, b + n, b - n, a - n};
        for (const int k : {0, 1, 2, 0, 2, 3}) tris.append(sf::Vertex{q[k], color});
    }
    target.draw(tris);
}
}

void PlayState::drawTurnTimer(const sf::FloatRect& badge, int playerId) {
    auto& w = app->window;
    const float thickness = 11.f * badge.size.x / badgeP1.size.x;
    const float inset = thickness / 2.f;
    const auto path = roundedOutline({badge.position + sf::Vector2f(inset, inset),
                                      badge.size - sf::Vector2f(2.f * inset, 2.f * inset)},
                                     std::max(4.f, 20.f - inset));
    const float left = std::clamp(turnTimeLeft / turnSeconds, 0.f, 1.f);
    // Mint, lalu kuning di 10 detik terakhir, merah berkedip di 5 detik terakhir.
    sf::Color color(51, 255, 186);
    if (turnTimeLeft <= 5.f) {
        const float blink = 0.5f + 0.5f * std::sin(elapsed * 12.f);
        color = sf::Color(255, 72, 72, static_cast<std::uint8_t>(160.f + 95.f * blink));
    } else if (turnTimeLeft <= 10.f) {
        color = sf::Color(255, 201, 105);
    }
    strokePath(w, path, 1.f, thickness, sf::Color(255, 255, 255, 45));   // jejak bingkai yang sudah habis
    strokePath(w, path, left, thickness, color);

    // Sisa detik di samping kotak (antara nama pemain dan kotak).
    const float x = playerId == 1 ? badge.position.x - 36.f : badge.position.x + badge.size.x + 36.f;
    ui::centered(w, font, std::to_string(static_cast<int>(std::ceil(std::max(turnTimeLeft, 0.f)))),
                 {x, badge.position.y + badge.size.y / 2.f - 4.f}, 26,
                 turnTimeLeft <= 5.f ? sf::Color(255, 110, 110) : turnTimeLeft <= 10.f ? ui::amber : ui::white);
}

void PlayState::drawPlayerHeader(const Player& player, bool active) {
    auto& w = app->window;
    const bool left = player.id == 1;
    boldText(w, font, player.name, {left ? p1NameRight : p2NameLeft, nameCenterY}, 24,
             left ? 1.f : 0.f);
    (void)active;

    // Bola kelompok pemain: terang = masih di meja, redup = sudah masuk.
    // Selama meja terbuka tampil seperti desain: Pemain 1 bola 1-7, Pemain 2 bola 9-15.
    const float firstX = left ? p1FirstBallX : p2FirstBallX;
    const int firstId = player.group == STRIPE ? 9 : player.group == SOLID ? 1 : (left ? 1 : 9);
    for (int i = 0; i < 7; ++i) {
        const int id = firstId + i;
        const bool pocketed = std::find(railBalls.begin(), railBalls.end(), id) != railBalls.end();
        drawBallIcon(id, {firstX + i * hudBallStep, hudBallY}, hudBallRadius, pocketed ? 70 : 255);
    }
}

void PlayState::drawStatusText() {
    auto& w = app->window;
    const Player& active = ruleManager.getActivePlayer();
    const bool targetEight = ruleManager.isReadyForEight();
    const std::string target = targetEight ? std::string("TARGET: BOLA 8")
                             : active.group == UNASSIGNED ? std::string("MEJA TERBUKA")
                             : groupLabel(active.group);
    ui::centered(w, font, "GILIRAN PEMAIN " + std::to_string(active.id) + "  |  " + target,
                 {statusCenterX, 152.f}, 19, targetEight ? ui::amber : ui::mint);
    const bool foulMessage = ruleManager.lastMessage.rfind("FOUL", 0) == 0;
    ui::centered(w, font, ruleManager.lastMessage, {statusCenterX, 180.f}, 16,
                 foulMessage ? sf::Color(255, 130, 130) : sf::Color(205, 220, 232));
}

// Power seperti referensi (8 Ball Pool): stik di dalam tabung TURUN dari atas saat
// ditarik, sementara isi power NAIK dari dasar tabung di belakang stik dengan jarak yang
// sama. Warnanya tetap terhadap tabung: kuning di bawah, oranye, lalu oranye tua di atas,
// dibagi garis segmen. Saat dilepas stik melesat naik dan isi power surut.
void PlayState::drawPowerMeter() {
    auto& w = app->window;
    const float power = std::clamp(shownPower, 0.f, 1.f);
    const float cx = powerTrack.position.x + powerTrack.size.x / 2.f;
    const float top = powerTrack.position.y;
    const float innerLeft = powerTrack.position.x + powerTrackBorder;
    const float innerRight = powerTrack.position.x + powerTrack.size.x - powerTrackBorder;
    const float innerTop = top + powerTrackBorder;
    const float innerBottom = top + powerTrack.size.y - powerTrackBorder;
    const float innerWidth = innerRight - innerLeft;
    const float innerHeight = innerBottom - innerTop;
    const float innerRadius = innerWidth / 2.f;

    // 1) Bagian dalam tabung sedikit gelap supaya isi dan stik terlihat jelas.
    ui::roundedRect(w, {{innerLeft, innerTop}, {innerWidth, innerHeight}}, innerRadius, sf::Color(0, 18, 30, 165));

    // 2) Isi power dari dasar tabung.
    if (power > 0.003f) {
        // Setengah lebar isi pada ketinggian y: ujung atas/bawah membulat mengikuti tabung.
        const auto halfWidthAt = [&](float y) {
            float dy = 0.f;
            if (y > innerBottom - innerRadius) dy = y - (innerBottom - innerRadius);
            else if (y < innerTop + innerRadius) dy = (innerTop + innerRadius) - y;
            return std::sqrt(std::max(0.f, innerRadius * innerRadius - dy * dy));
        };
        // Warna pada ketinggian y (0 = dasar, 1 = puncak tabung), diambil dari referensi.
        const auto colorAt = [&](float y) {
            const float t = std::clamp((innerBottom - y) / innerHeight, 0.f, 1.f);
            const sf::Color yellow(255, 214, 0), amber(255, 176, 6), orange(255, 136, 0), deep(251, 115, 4),
                peak(244, 96, 8);
            if (t < .30f) return ui::mix(yellow, amber, t / .30f);
            if (t < .55f) return ui::mix(amber, orange, (t - .30f) / .25f);
            if (t < .72f) return ui::mix(orange, deep, (t - .55f) / .17f);
            return ui::mix(deep, peak, (t - .72f) / .28f);
        };
        const float fillTop = innerBottom - innerHeight * power;
        // Irisan tipis 2 px berbentuk trapesium: gradasi halus dan ujung bulat, satu draw call.
        sf::VertexArray bar(sf::PrimitiveType::Triangles);
        for (float y0 = innerBottom; y0 > fillTop; y0 -= 2.f) {
            const float y1 = std::max(fillTop, y0 - 2.f);
            const float h0 = halfWidthAt(y0), h1 = halfWidthAt(y1);
            const sf::Color c = colorAt((y0 + y1) / 2.f);
            const sf::Vertex q[4] = {{{cx - h1, y1}, c}, {{cx + h1, y1}, c}, {{cx + h0, y0}, c}, {{cx - h0, y0}, c}};
            for (const int k : {0, 1, 2, 0, 2, 3}) bar.append(q[k]);
        }
        w.draw(bar);
        // Garis segmen (tetap di tempat, hanya tampak di bagian yang sudah terisi).
        const float segment = innerHeight / static_cast<float>(powerSegments);
        for (int i = 1; i < powerSegments; ++i) {
            const float y = innerBottom - segment * static_cast<float>(i);
            if (y <= fillTop + 2.f) break;
            const float hw = halfWidthAt(y);
            ui::rect(w, {{cx - hw, y - 0.75f}, {2.f * hw, 1.5f}}, sf::Color(110, 40, 0, 150));
        }
        // Kilau tipis di permukaan isi.
        const float hw = halfWidthAt(fillTop + 1.f);
        ui::rect(w, {{cx - hw, fillTop}, {2.f * hw, 2.f}}, sf::Color(255, 236, 170, 190));
    }

    // 3) Stik di dalam tabung, dipotong di dalam tabung (viewport seukuran bagian dalam).
    const float travel = powerTrack.size.y - powerCueTop - powerCueTipShown;   // jarak turun power 100%
    const sf::Vector2f tip(cx, top + powerCueTop + travel * power);
    const sf::FloatRect clipArea({innerLeft, innerTop}, {innerWidth, innerHeight - 2.f});
    sf::View clip(clipArea);
    clip.setViewport({{clipArea.position.x / cfg::screenWidthF, clipArea.position.y / cfg::screenHeightF},
                      {clipArea.size.x / cfg::screenWidthF, clipArea.size.y / cfg::screenHeightF}});
    w.setView(clip);
    const float length = powerCueLength;
    if (const sf::Texture* tex = assets::cueTexture(ruleManager.activePlayerIndex)) {
        assets::drawStick(w, *tex, tip, sf::degrees(90.f), length);
    } else {
        const float thick = 9.f;
        ui::rect(w, {{cx - thick / 2.f, tip.y}, {thick, 8.f}}, sf::Color(245, 245, 240));
        ui::rect(w, {{cx - thick / 2.f, tip.y + 8.f}, {thick, length * .65f - 8.f}}, sf::Color(246, 204, 112));
        const sf::Color butt = ruleManager.activePlayerIndex == 2 ? sf::Color(228, 62, 58) : sf::Color(45, 140, 230);
        ui::rect(w, {{cx - thick / 2.f, tip.y + length * .65f}, {thick, length * .35f}}, butt);
    }
    w.setView(w.getDefaultView());

    // 4) Bingkai tabung di atas isi dan stik, supaya stik tampak berada di dalam tabung.
    if (const sf::Texture* tex = assets::texture(assets::powerTrack))
        assets::drawStretched(w, *tex, powerTrack);
    else
        ui::roundedRect(w, powerTrack, powerTrack.size.x / 2.f, sf::Color::Transparent,
                        sf::Color(175, 190, 210, 170), 2.f);

    // 5) Persentase power di atas tabung selama menarik.
    if (isCharging && power > 0.01f) {
        const sf::Color label = ui::mix(sf::Color(255, 214, 0), sf::Color(251, 115, 4), power);
        ui::centered(w, font, std::to_string(static_cast<int>(std::round(cue.chargeRatio * 100.f))) + "%",
                     {cx, top - 18.f}, 18, label);
    }
}

void PlayState::drawBallReturn() {
    auto& w = app->window;
    if (const sf::Texture* tex = assets::texture(assets::ballReturn)) {
        assets::drawStretched(w, *tex, ballReturnArea);
    } else {
        const sf::Color line(160, 172, 205, 150);
        ui::roundedRect(w, ballReturnTube, ballReturnTube.size.x / 2.f, sf::Color(4, 30, 58, 110), line, 2.f);
        ui::roundedRect(w, {ballReturnTube.position + sf::Vector2f(7.f, 7.f), ballReturnTube.size - sf::Vector2f(14.f, 14.f)},
                        ballReturnTube.size.x / 2.f - 7.f, sf::Color::Transparent, line, 1.5f);
    }
    // Bola yang sudah masuk menggelinding dari ujung rel (dekat meja) mengikuti lengkungan,
    // lalu memantul di tumpukan. Tumpukan mulai dari dasar rel.
    const float step = 2.f * railBallRadius + railBallGap;
    const float total = railPathLength();
    const float spacing = railBalls.size() > 1
        ? std::min(step, total / static_cast<float>(railBalls.size() - 1)) : step;   // rapatkan bila penuh
    for (std::size_t i = 0; i < railBalls.size(); ++i) {
        const float age = i < railAge.size() ? railAge[i] : railDropSeconds;
        if (age < 0.f) continue;   // masih dalam animasi masuk lubang
        const float target = static_cast<float>(i) * spacing;
        const float distance = total + (target - total) * anim::easeOutBounce(age / railDropSeconds);
        drawBallIcon(railBalls[i], railPoint(distance), railBallRadius);
    }
}

// Titik di jalur pusat rel, `distance` piksel layar dari posisi bola paling bawah.
sf::Vector2f PlayState::railPoint(float distance) const {
    const float sx = ballReturnArea.size.x / railImageWidth;
    const float sy = ballReturnArea.size.y / railImageHeight;
    const sf::Vector2f origin = ballReturnArea.position;
    const float bottomCenter = railBottomY - railBallRadius / sy;          // pusat bola terbawah (px gambar)
    const float straight = (bottomCenter - railArcStartY) * sy;            // panjang ruas tegak (layar)
    const float arc = 3.14159265f / 2.f * railArcRadius * sx;              // panjang lengkung (layar)
    if (distance <= straight)
        return origin + sf::Vector2f(railCenterX * sx, bottomCenter * sy - distance);
    if (distance <= straight + arc) {
        const float angle = (distance - straight) / (railArcRadius * sx);  // 0 = tegak, pi/2 = mendatar
        const sf::Vector2f c((railCenterX - railArcRadius) * sx, railArcStartY * sy);
        return origin + c + sf::Vector2f(std::cos(angle) * railArcRadius * sx, -std::sin(angle) * railArcRadius * sy);
    }
    const float x = (railCenterX - railArcRadius) * sx - (distance - straight - arc);
    return origin + sf::Vector2f(x, (railArcStartY - railArcRadius) * sy);
}

float PlayState::railPathLength() const {
    const float sx = ballReturnArea.size.x / railImageWidth;
    const float sy = ballReturnArea.size.y / railImageHeight;
    const float bottomCenter = railBottomY - railBallRadius / sy;
    // Sampai ujung kiri gambar rel (tempat bola masuk dari meja).
    return (bottomCenter - railArcStartY) * sy + 3.14159265f / 2.f * railArcRadius * sx +
           (railCenterX - railArcRadius) * sx;
}

void PlayState::drawPauseButton() {
    auto& w = app->window;
    const float h = hover(BtnPause);
    const sf::Vector2f grow = pauseRect.size * (0.05f * h);
    ui::roundedRect(w, {pauseRect.position - grow, pauseRect.size + grow * 2.f}, 12.f,
                    sf::Color(static_cast<std::uint8_t>(10 + 39 * h), static_cast<std::uint8_t>(36 + 39 * h),
                              static_cast<std::uint8_t>(66 + 42 * h), 210),
                    sf::Color(175, 190, 210, 150), 1.5f);
    const sf::Vector2f c = pauseRect.position + pauseRect.size / 2.f;
    ui::rect(w, {{c.x - 9.f, c.y - 11.f}, {6.f, 22.f}}, ui::white);
    ui::rect(w, {{c.x + 3.f, c.y - 11.f}, {6.f, 22.f}}, ui::white);
}

void PlayState::drawHud() {
    auto& w = app->window;
    const bool p1Active = ruleManager.activePlayerIndex == 1;
    drawPlayerHeader(ruleManager.player1, p1Active);
    drawPlayerHeader(ruleManager.player2, !p1Active);
    drawBadge(1, badgeP1, p1Active);
    drawBadge(2, badgeP2, !p1Active);
    if (const sf::Texture* tex = assets::texture(assets::versus))
        assets::drawStretched(w, *tex, versusArea);
    else
        boldText(w, font, "VS", {versusArea.position.x + 39.f, 74.f}, 54, .5f);
    drawStatusText();
    drawPowerMeter();
    drawBallReturn();
    drawPauseButton();
    SettingsPanel::drawGearButton(w, settingsRect, hover(BtnSettings), elapsed);
}

// Lapisan gelap #002c44 (opacity 60%) + panel + judul. Dipakai layar jeda dan hasil.
void PlayState::drawPanel(const std::string& file, const std::string& titleFile,
                          const std::string& titleText, const sf::FloatRect& titleArea) {
    auto& w = app->window;
    if (const sf::Texture* tex = assets::texture(file))
        assets::drawStretched(w, *tex, panelArea);
    else
        ui::roundedRect(w, panelBody, 46.f, assets::backdrop, sf::Color(0, 79, 114), 12.f);
    if (const sf::Texture* tex = assets::texture(titleFile)) {
        assets::drawStretched(w, *tex, titleArea);
    } else {
        // Judul dua baris, mis. "PERMAINAN\nDIJEDA".
        const auto split = titleText.find('\n');
        const float cx = titleArea.position.x + titleArea.size.x / 2.f;
        boldText(w, font, titleText.substr(0, split), {cx, titleArea.position.y + 30.f}, 46, .5f);
        if (split != std::string::npos)
            boldText(w, font, titleText.substr(split + 1), {cx, titleArea.position.y + 82.f}, 46, .5f);
    }
}

// Lapisan gelap memudar masuk, lalu panel "pop": membesar dari 85% dengan sedikit memantul.
// Mengembalikan view panel; pemanggil wajib mengembalikan view bawaan setelah selesai.
namespace {
void beginPanel(sf::RenderWindow& w, float panelTime) {
    const float fade = anim::easeOutCubic(panelTime / 0.2f);
    ui::rect(w, {{0.f, 0.f}, {cfg::screenWidthF, cfg::screenHeightF}},
             sf::Color(assets::backdrop.r, assets::backdrop.g, assets::backdrop.b,
                       static_cast<std::uint8_t>(assets::dimOverlayAlpha * fade)));
    const float scale = 0.85f + 0.15f * anim::easeOutBack(panelTime / panelPopSeconds);
    w.setView(anim::scaledView(w, panelBody.position + panelBody.size / 2.f, scale));
}
}

void PlayState::drawPauseMenu() {
    auto& w = app->window;
    beginPanel(w, panelTime);
    drawPanel(assets::pausePanel, assets::pauseTitle, "PERMAINAN\nDIJEDA", pauseTitleArea);
    if (assets::texture(assets::buttonClose)) {
        assets::drawButton(w, font, assets::buttonClose, closeRect, "X", hover(BtnClose));
    } else {
        ui::roundedRect(w, closeRect, 12.f, sf::Color(232, 56, 62));
        boldText(w, font, "X", closeRect.position + closeRect.size / 2.f, 40, .5f);
    }
    assets::drawButton(w, font, assets::buttonResume, resumeRect, "LANJUTKAN", hover(BtnResume), true);
    assets::drawButton(w, font, assets::buttonRestart, resetRect, "ULANGI PERTANDINGAN", hover(BtnReset));
    assets::drawButton(w, font, assets::buttonMenu, menuRect, "KEMBALI KE MENU", hover(BtnMenu));
    assets::drawButton(w, font, assets::buttonQuit, quitRect, "KELUAR GAME", hover(BtnQuit), false, true);
    SettingsPanel::drawGearButton(w, pauseSettingsRect, hover(BtnPauseSettings), elapsed);
    w.setView(w.getDefaultView());
}

namespace {
// Mahkota bawaan bila mahkota.png belum ada (koordinat dalam pecahan kotak mahkota).
void drawCrownFallback(sf::RenderTarget& target, const sf::FloatRect& area) {
    const auto at = [&](float x, float y) {
        return sf::Vector2f(area.position.x + x * area.size.x, area.position.y + y * area.size.y);
    };
    const sf::Color gold(250, 206, 10), goldDark(244, 190, 20), bar(245, 168, 30);
    const float tris[5][6] = {
        {0.06f, 0.50f, 0.17f, 0.92f, 0.32f, 0.74f},
        {0.27f, 0.28f, 0.20f, 0.80f, 0.46f, 0.74f},
        {0.506f, 0.10f, 0.37f, 0.80f, 0.64f, 0.80f},
        {0.74f, 0.28f, 0.55f, 0.74f, 0.81f, 0.80f},
        {0.95f, 0.50f, 0.69f, 0.74f, 0.84f, 0.92f}};
    for (int i = 0; i < 5; ++i) {
        sf::ConvexShape tri(3);
        tri.setPoint(0, at(tris[i][0], tris[i][1]));
        tri.setPoint(1, at(tris[i][2], tris[i][3]));
        tri.setPoint(2, at(tris[i][4], tris[i][5]));
        tri.setFillColor(i < 3 ? gold : goldDark);
        target.draw(tri);
    }
    sf::ConvexShape body(4);
    body.setPoint(0, at(0.17f, 0.70f));
    body.setPoint(1, at(0.84f, 0.70f));
    body.setPoint(2, at(0.84f, 0.92f));
    body.setPoint(3, at(0.17f, 0.92f));
    body.setFillColor(gold);
    target.draw(body);
    ui::rect(target, {at(0.505f, 0.70f), {0.335f * area.size.x, 0.22f * area.size.y}}, goldDark);
    const float tips[5][3] = {{0.506f, 0.085f, 0.047f}, {0.266f, 0.253f, 0.036f}, {0.736f, 0.253f, 0.036f},
                              {0.038f, 0.473f, 0.036f}, {0.967f, 0.473f, 0.036f}};
    for (const auto& t : tips) {
        const float r = t[2] * area.size.x;
        sf::CircleShape ball(r);
        ball.setOrigin({r, r});
        ball.setPosition(at(t[0], t[1]));
        ball.setFillColor(gold);
        target.draw(ball);
        sf::CircleShape shine(r * 0.3f);
        shine.setOrigin({r * 0.3f, r * 0.3f});
        shine.setPosition(at(t[0], t[1]) + sf::Vector2f(r * 0.35f, -r * 0.3f));
        shine.setFillColor(sf::Color(255, 245, 190));
        target.draw(shine);
    }
    ui::rect(target, {at(0.12f, 0.935f), {0.76f * area.size.x, 0.035f * area.size.y}}, bar);
}
}

void PlayState::drawResult() {
    auto& w = app->window;
    beginPanel(w, panelTime);
    drawPanel(assets::resultPanel, assets::resultTitle, "PERTANDINGAN\nSELESAI", resultTitleArea);

    // Mahkota muncul sedikit setelah panel (pop dari bawah), lalu melayang naik-turun pelan.
    const float pop = anim::easeOutBack((panelTime - 0.12f) / 0.45f);
    const float bob = 4.f * std::sin(elapsed * 2.2f);
    const sf::Vector2f pivot(crownArea.position.x + crownArea.size.x / 2.f,
                             crownArea.position.y + crownArea.size.y);
    const sf::FloatRect crownBox({pivot.x - crownArea.size.x * pop / 2.f, pivot.y - crownArea.size.y * pop + bob},
                                 crownArea.size * pop);
    if (pop <= 0.01f) {
        // belum muncul
    } else if (const sf::Texture* tex = assets::texture(assets::crown)) {
        // Mahkota emas (tanpa pendar) dibuat sebesar mungkin di dalam crownArea,
        // rata tengah dan rata bawah, dengan rasio gambar tetap.
        const auto size = sf::Vector2f(tex->getSize());
        const sf::Vector2f gold(size.x * assets::crownGoldWidth, size.y * assets::crownGoldHeight);
        const float scale = std::min(crownBox.size.x / gold.x, crownBox.size.y / gold.y);
        const sf::Vector2f goldPos(crownBox.position.x + (crownBox.size.x - gold.x * scale) / 2.f,
                                   crownBox.position.y + crownBox.size.y - gold.y * scale);
        assets::drawStretched(w, *tex, {{goldPos.x - size.x * assets::crownGoldLeft * scale,
                                         goldPos.y - size.y * assets::crownGoldTop * scale},
                                        size * scale});
    } else {
        drawCrownFallback(w, crownBox);
    }

    if (const sf::Texture* tex = assets::texture(winnerId == 2 ? assets::winnerP2 : assets::winnerP1)) {
        assets::drawStretched(w, *tex, winnerArea);
    } else {
        ui::roundedRect(w, winnerArea, 12.f, sf::Color(0, 79, 114));
        boldText(w, font, "PEMENANG : PEMAIN " + std::to_string(winnerId),
                 winnerArea.position + winnerArea.size / 2.f, 24, .5f);
    }
    assets::drawButton(w, font, assets::buttonReplay, replayRect, "MAIN LAGI", hover(BtnReplay), true);
    assets::drawButton(w, font, assets::buttonMenu, resultMenuRect, "KEMBALI KE MENU", hover(BtnResultMenu));
    w.setView(w.getDefaultView());
}

// ---------------------------------------------------------------------
//  Garis bidik: dari bola putih sampai tumbukan pertama, lingkaran bayangan
//  bola putih di titik tumbukan, lalu arah bola sasaran dan arah pantulan
//  bola putih. Bila yang kena lebih dulu bantalan, garis berhenti di bantalan.
//  Bola yang tidak boleh dikenai lebih dulu (lawan / bola 8) diberi tanda merah.
// ---------------------------------------------------------------------
namespace {
const sf::Color guideColor(255, 255, 255, 225);
constexpr float guideThickness = 2.5f;

void guideLine(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to,
               sf::Color color = guideColor, float thickness = guideThickness) {
    const sf::Vector2f d = to - from;
    const float length = std::sqrt(d.x * d.x + d.y * d.y);
    if (length < 0.5f) return;
    sf::RectangleShape line({length, thickness});
    line.setOrigin({0.f, thickness / 2.f});
    line.setPosition(from);
    line.setRotation(sf::radians(std::atan2(d.y, d.x)));
    line.setFillColor(color);
    target.draw(line);
}

void ghostCircle(sf::RenderTarget& target, sf::Vector2f center, float radius) {
    sf::CircleShape ghost(radius - 1.f);
    ghost.setOrigin({radius - 1.f, radius - 1.f});
    ghost.setPosition(center);
    ghost.setFillColor(sf::Color(255, 255, 255, 40));
    ghost.setOutlineThickness(2.f);
    ghost.setOutlineColor(guideColor);
    target.draw(ghost);
}

float dot(sf::Vector2f a, sf::Vector2f b) { return a.x * b.x + a.y * b.y; }
}

void PlayState::drawAimGuide() {
    auto& w = app->window;
    const Ball& cueBall = balls.front();
    const float r = cueBall.radius;
    const sf::Vector2f start = cueBall.position;
    const sf::Vector2f dir = cue.aimDirection();
    constexpr float objectLineLength = 130.f;   // garis arah bola sasaran (tumbukan lurus)
    constexpr float cueLineLength = 90.f;       // garis arah pantulan bola putih
    const sf::Color forbidden(255, 70, 70, 235);

    // 1) Bola pertama di jalur: pusat bola putih berjarak 2r dari pusat bola itu.
    float bestT = 1e9f;
    const Ball* target = nullptr;
    for (std::size_t i = 1; i < balls.size(); ++i) {
        if (!balls[i].isActive) continue;
        const sf::Vector2f f = start - balls[i].position;
        const float b = dot(f, dir);
        const float c = dot(f, f) - (r + balls[i].radius) * (r + balls[i].radius);
        const float disc = b * b - c;
        if (c < 0.f || disc < 0.f) continue;
        const float t = -b - std::sqrt(disc);
        if (t > 0.f && t < bestT) { bestT = t; target = &balls[i]; }
    }

    // 2) Bantalan: pusat bola putih berhenti sejauh r dari tepi felt.
    const sf::FloatRect& bounds = table.bounds;
    float wallT = 1e9f;
    if (dir.x > 1e-4f) wallT = std::min(wallT, (bounds.position.x + bounds.size.x - r - start.x) / dir.x);
    if (dir.x < -1e-4f) wallT = std::min(wallT, (bounds.position.x + r - start.x) / dir.x);
    if (dir.y > 1e-4f) wallT = std::min(wallT, (bounds.position.y + bounds.size.y - r - start.y) / dir.y);
    if (dir.y < -1e-4f) wallT = std::min(wallT, (bounds.position.y + r - start.y) / dir.y);
    wallT = std::max(wallT, 0.f);

    if (!target || bestT > wallT) {
        // Mengarah ke bantalan: cukup garis lurus sampai bantalan, tanpa garis pantulan.
        const sf::Vector2f wallPoint = start + dir * wallT;
        guideLine(w, start + dir * r, wallPoint - dir * r);
        ghostCircle(w, wallPoint, r);
        return;
    }

    const sf::Vector2f ghost = start + dir * bestT;
    if (!ruleManager.isLegalFirstTarget(target->id, target->type)) {
        // Bola lawan, atau bola 8 sebelum kelompok sendiri habis: tanda merah (foul bila dipukul).
        guideLine(w, start + dir * r, ghost - dir * r, forbidden);
        sf::CircleShape ring(target->radius + 3.f);
        ring.setOrigin({target->radius + 3.f, target->radius + 3.f});
        ring.setPosition(target->position);
        ring.setFillColor(sf::Color(255, 70, 70, 60));
        ring.setOutlineThickness(3.f);
        ring.setOutlineColor(forbidden);
        w.draw(ring);
        sf::CircleShape ghostShape(r - 1.f);
        ghostShape.setOrigin({r - 1.f, r - 1.f});
        ghostShape.setPosition(ghost);
        ghostShape.setFillColor(sf::Color(255, 70, 70, 50));
        ghostShape.setOutlineThickness(2.5f);
        ghostShape.setOutlineColor(forbidden);
        w.draw(ghostShape);
        const float k = r * 0.62f;   // garis miring "dilarang" di dalam lingkaran bayangan
        guideLine(w, ghost + sf::Vector2f(-k, -k), ghost + sf::Vector2f(k, k), forbidden, 3.f);
        return;
    }

    guideLine(w, start + dir * r, ghost - dir * r);
    ghostCircle(w, ghost, r);
    // Arah bola sasaran: dari pusat bayangan ke pusat bola sasaran.
    sf::Vector2f n = target->position - ghost;
    n = n / std::sqrt(dot(n, n));
    const float straight = std::clamp(dot(dir, n), 0.f, 1.f);   // 1 = tumbukan lurus
    guideLine(w, target->position + n * target->radius,
              target->position + n * (target->radius + objectLineLength * std::max(straight, .25f)));
    // Arah bola putih setelah tumbukan: tegak lurus arah bola sasaran.
    sf::Vector2f tangent = dir - n * dot(dir, n);
    const float sideAmount = std::sqrt(std::max(dot(tangent, tangent), 0.f));
    if (sideAmount > 0.05f) {
        tangent = tangent / sideAmount;
        guideLine(w, ghost + tangent * r, ghost + tangent * (r + cueLineLength * sideAmount),
                  sf::Color(255, 255, 255, 150), 2.f);
    }
}

void PlayState::render() {
    drawBackground();
    table.render(app->window);
    drawRack();
    for (auto& ball : balls) ball.render(app->window, font);
    // Bola yang sedang masuk lubang: bergeser ke pusat lubang sambil mengecil dan memudar.
    for (const auto& sink : sinking) {
        const float k = anim::clamp01(sink.age / sinkSeconds);
        sf::Vector2f pocket = sink.position;
        float best = 1e9f;
        for (const auto& p : table.pockets) {
            const sf::Vector2f d = p - sink.position;
            const float dist = d.x * d.x + d.y * d.y;
            if (dist < best) { best = dist; pocket = p; }
        }
        const sf::Vector2f pos = sink.position + (pocket - sink.position) * anim::easeOutCubic(k);
        drawBallIcon(sink.id, pos, cfg::ballRadius * (1.f - 0.55f * k),
                     static_cast<std::uint8_t>(255.f * (1.f - k)));
    }
    if (isBallInHand && !isPaused && !showResult) {
        const bool valid = canPlaceCueBall(mousePosition);
        sf::CircleShape ghost(balls.front().radius);
        ghost.setOrigin({balls.front().radius, balls.front().radius});
        ghost.setPosition(mousePosition);
        ghost.setFillColor(valid ? sf::Color(173, 239, 229, 120)
                                 : sf::Color(255, 90, 90, 140));
        ghost.setOutlineThickness(2.f);
        ghost.setOutlineColor(valid ? ui::mint : sf::Color(255, 105, 105));
        app->window.draw(ghost);
    }
    drawHud();
    cue.playerId = ruleManager.activePlayerIndex;
    if (!isPaused && !isBallInHand && !showResult && cue.isAiming) {
        drawAimGuide();
        cue.render(app->window);
    }
    if (showResult) drawResult();
    else if (settings.isOpen()) settings.draw(app->window, font, app->audio);
    else if (isPaused) drawPauseMenu();
}
