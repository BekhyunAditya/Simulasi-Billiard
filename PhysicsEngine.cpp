#include "PhysicsEngine.h"
#include "Config.h"
#include <algorithm>
#include <cmath>

namespace {
float speedSquared(const sf::Vector2f& v) { return v.x * v.x + v.y * v.y; }
// Berhenti dinilai dari besar kecepatan (bukan per sumbu).
bool isStopped(const Ball& ball) {
    return speedSquared(ball.velocity) <= cfg::stopSpeed * cfg::stopSpeed;
}
}

float PhysicsEngine::chargeForHold(float seconds) {
    if (!std::isfinite(seconds)) return 0.f;
    return std::clamp(seconds / fullChargeSeconds, 0.f, 1.f);
}

float PhysicsEngine::shotSpeedForPower(float power) {
    // Power linear seperti 8 Ball Pool; power kecil tetap menghasilkan sentuhan pelan.
    power = std::isfinite(power) ? std::clamp(power, 0.f, 1.f) : 0.f;
    return cfg::minShotSpeed + (cfg::maxShotSpeed - cfg::minShotSpeed) * power;
}

float PhysicsEngine::shotSpeedForHold(float seconds) {
    // Klik singkat tetap menghasilkan pukulan pelan; tahan penuh = power 100%.
    return shotSpeedForPower(chargeForHold(seconds));
}

bool PhysicsEngine::shoot(Ball& cueBall, sf::Vector2f direction, float heldSeconds) {
    return shootWithPower(cueBall, direction, chargeForHold(heldSeconds));
}

bool PhysicsEngine::shootWithPower(Ball& cueBall, sf::Vector2f direction, float power) {
    const float squared = direction.x * direction.x + direction.y * direction.y;
    if (!cueBall.isActive || !std::isfinite(squared) || squared < .0001f)
        return false;
    beginShot();
    // Pukulan di tengah bola: bola mulai meluncur tanpa putaran.
    cueBall.velocity = direction * (shotSpeedForPower(power) / std::sqrt(squared));
    cueBall.rollVelocity = {0.f, 0.f};
    return true;
}

void PhysicsEngine::beginShot() {
    currentResult = ShotResult();
}

void PhysicsEngine::pocketBall(Ball& ball) {
    ball.isActive = false;
    ball.velocity = {0.f, 0.f};
    currentResult.pocketedBallIds.push_back(ball.id);
    if (ball.type == WHITE) currentResult.cueBallPocketed = true;
}

void PhysicsEngine::update(std::vector<Ball>& balls, const Table& table, float dt) {
    // Substep 240 Hz: kecepatan tertinggi hanya ~7 px per langkah (radius bola 17 px),
    // jadi bola tidak menembus bola lain.
    dt = std::clamp(dt, 0.f, cfg::maxFrameTime);
    while (dt > 1e-6f) {
        const float step = std::min(dt, cfg::physicsStep);
        dt -= step;

        // 1. Gerakkan semua bola.
        for (auto& ball : balls) {
            if (!ball.isActive) continue;
            ball.applyFriction(cfg::slidingFriction * cfg::gravity, cfg::rollingFriction * cfg::gravity, step);
            if (isStopped(ball) && speedSquared(ball.rollVelocity) <= cfg::stopSpeed * cfg::stopSpeed) {
                ball.velocity = {0.f, 0.f};
                ball.rollVelocity = {0.f, 0.f};
            }
            ball.update(step);
        }

        // 2. Tumbukan bola dengan bola.
        for (std::size_t i = 0; i < balls.size(); ++i) {
            for (std::size_t j = i + 1; j < balls.size(); ++j) {
                if (balls[i].isActive && balls[j].isActive)
                    resolveBallBallCollision(balls[i], balls[j]);
            }
        }

        // 3. Lubang dulu, baru bantalan. Cukup satu kali per langkah.
        for (auto& ball : balls) {
            if (!ball.isActive) continue;
            if (table.isBallInPocket(ball)) {
                pocketBall(ball);
                continue;
            }
            resolveBallTableCollision(ball, table);
        }
    }
    currentResult.isSimulationRunning = !areAllBallsStopped(balls);
}

void PhysicsEngine::resolveBallBallCollision(Ball& a, Ball& b) {
    const float dx = b.position.x - a.position.x;
    const float dy = b.position.y - a.position.y;
    const float squared = dx * dx + dy * dy;
    const float minDistance = a.radius + b.radius;
    if (squared > minDistance * minDistance) return;
    const float distance = std::sqrt(squared);
    const sf::Vector2f normal = distance > .0001f
        ? sf::Vector2f(dx / distance, dy / distance) : sf::Vector2f(1.f, 0.f);
    const float overlap = std::max(0.f, minDistance - distance);
    a.position -= normal * (overlap / 2.f);
    b.position += normal * (overlap / 2.f);

    const sf::Vector2f relativeVelocity = b.velocity - a.velocity;
    const float normalSpeed = relativeVelocity.x * normal.x + relativeVelocity.y * normal.y;
    if (normalSpeed < -.01f) {
        // Dua bola bermassa sama: impuls di arah normal dengan restitusi. Putaran
        // (rollVelocity) tidak ikut berubah, jadi bola putih bisa "follow" atau "stun"
        // dan bola sasaran meluncur dulu sebelum menggelinding, seperti biliar sungguhan.
        const float impulse = -(1.f + cfg::ballRestitution) * normalSpeed * .5f;
        a.velocity -= normal * impulse;
        b.velocity += normal * impulse;
        if (impacts.size() < 64) impacts.push_back(-normalSpeed);
        if (currentResult.firstContactId < 0) {
            if (a.type == WHITE) currentResult.firstContactId = b.id;
            else if (b.type == WHITE) currentResult.firstContactId = a.id;
        }
    }
}

void PhysicsEngine::resolveBallTableCollision(Ball& ball, const Table& table) {
    // Bantalan lurus memantulkan bola, kecuali di mulut lubang: di sana bola boleh
    // masuk kanal menuju lubang dan memantul di rahang lubang (lihat Table::constrainBall).
    sf::Vector2f normal;
    if (!table.constrainBall(ball.position, ball.radius, normal)) return;
    bool bounced = false;
    const float normalSpeed = ball.velocity.x * normal.x + ball.velocity.y * normal.y;
    if (normalSpeed < 0.f) {
        ball.velocity -= normal * ((1.f + cfg::cushionRestitution) * normalSpeed);
        bounced = true;
    }
    if (bounced) {
        ball.rollVelocity = ball.velocity;   // setelah bantalan bola kembali menggelinding
        if (currentResult.firstContactId >= 0) currentResult.railAfterContact = true;
    }
}

bool PhysicsEngine::areAllBallsStopped(const std::vector<Ball>& balls) const {
    for (const auto& ball : balls) {
        if (ball.isActive && (!isStopped(ball) ||
                              speedSquared(ball.rollVelocity) > cfg::stopSpeed * cfg::stopSpeed))
            return false;
    }
    return true;
}

std::vector<float> PhysicsEngine::takeImpacts() {
    std::vector<float> result;
    result.swap(impacts);
    return result;
}

ShotResult PhysicsEngine::getShotResult() {
    ShotResult result = currentResult;
    currentResult = ShotResult();
    return result;
}
