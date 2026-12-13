#pragma once
#include "Ball.h"
#include "Table.h"
#include "Config.h"
#include <vector>

struct ShotResult {
    int firstContactId = -1;
    std::vector<int> pocketedBallIds;
    bool cueBallPocketed = false;
    bool railAfterContact = false;
    bool isSimulationRunning = false;
};

class PhysicsEngine {
private:
    ShotResult currentResult;
    std::vector<float> impacts;   // laju tumbukan bola-bola sejak takeImpacts() terakhir (untuk suara)
    void pocketBall(Ball& ball);
public:
    static constexpr float fullChargeSeconds = cfg::fullChargeSeconds;
    static float chargeForHold(float seconds);
    static float shotSpeedForHold(float seconds);
    static float shotSpeedForPower(float power);   // power 0..1
    // Mengembalikan false jika arah tidak valid / bola putih tidak tersedia.
    bool shoot(Ball& cueBall, sf::Vector2f direction, float heldSeconds);
    bool shootWithPower(Ball& cueBall, sf::Vector2f direction, float power);
    void beginShot();
    void update(std::vector<Ball>& balls, const Table& table, float dt);
    void resolveBallBallCollision(Ball& a, Ball& b);
    void resolveBallTableCollision(Ball& ball, const Table& table);
    bool areAllBallsStopped(const std::vector<Ball>& balls) const;
    ShotResult getShotResult();
    // Mengambil (dan mengosongkan) daftar laju tumbukan bola dengan bola, px/s.
    std::vector<float> takeImpacts();
};
