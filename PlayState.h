#pragma once
#include "State.h"
#include "Table.h"
#include "Ball.h"
#include "Cue.h"
#include "PhysicsEngine.h"
#include "RuleManager.h"
#include "Anim.h"
#include "SettingsPanel.h"
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <string>
#include <vector>

class PlayState : public State {
private:
    Table table;
    std::vector<Ball> balls;
    Cue cue;
    PhysicsEngine physics;
    RuleManager ruleManager;
    sf::Font font;
    bool isBallInHand = false;
    bool shotInProgress = false;
    bool isPaused = false;
    bool isCharging = false;
    bool mouseWasPressed = false;
    bool pauseWasPressed = false;
    float holdSeconds = 0.f;
    sf::Vector2f mousePosition{};
    bool showResult = false;          // pertandingan selesai: panel hasil tampil di atas meja
    int winnerId = 0;
    std::vector<int> railBalls;       // urutan bola yang masuk, ditampilkan di rel kanan

    // ---- Animasi ----
    struct SinkingBall { int id; sf::Vector2f position; float age; };
    anim::Hover hover;                // nilai hover halus tiap tombol
    float elapsed = 0.f;              // waktu sejak state dibuat (untuk denyut)
    float turnTimeLeft = 30.f;        // sisa waktu giliran (detik)
    bool isDraggingPower = false;     // power diatur dengan menarik stik di samping meja (seperti 8 Ball Pool)
    float dragStartY = 0.f;
    float shownPower = 0.f;           // power yang digambar di jalur (halus, kembali ke 0 saat dilepas)
    float rackTimer = 0.f;            // animasi rak di awal pertandingan
    float panelTime = 10.f;           // sejak panel jeda / hasil dibuka
    float turnTime = 10.f;            // sejak giliran berganti
    int lastActivePlayer = 1;
    std::vector<float> railAge;       // umur animasi jatuh tiap bola di rel
    std::vector<SinkingBall> sinking; // bola yang sedang masuk lubang

    // ---- Pengaturan volume ----
    SettingsPanel settings;
    bool settingsFromPause = false;   // panel dibuka dari menu jeda: kembali ke menu jeda saat ditutup
    void openSettings(bool fromPause);
    void closeSettings();
    void playImpactSounds();

    bool rackIntroDone() const;
    void openPause();

    bool canPlaceCueBall(sf::Vector2f position) const;
    void takeCueBallInHand();
    void placeCueBall(sf::Vector2f position);
    bool isInsideTable(sf::Vector2f position) const;
    void cancelCharge();
    void drawHud();
    void drawBackground();
    void drawRack();
    void drawPowerMeter();
    void drawBallReturn();
    void drawStatusText();
    void drawPlayerHeader(const Player& player, bool active);
    void drawBadge(int playerId, const sf::FloatRect& area, bool active);
    void drawBallIcon(int id, sf::Vector2f center, float radius, std::uint8_t alpha = 255);
    void drawPauseButton();
    void drawAimGuide();
    void drawTurnTimer(const sf::FloatRect& badge, int playerId);
    bool turnClockRunning() const;
    sf::Vector2f railPoint(float distance) const;
    float railPathLength() const;
    void drawPauseMenu();
    void drawResult();
    void drawPanel(const std::string& file, const std::string& titleFile, const std::string& titleText,
                   const sf::FloatRect& titleArea);

public:
    explicit PlayState(GameApp* app);
    void handleInput() override;
    void update(float dt) override;
    void render() override;
    void resetMatch();
};
