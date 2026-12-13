#include <cmath>
#include <iostream>
#include <stdexcept>
#include "RuleManager.h"
#include "PhysicsEngine.h"
#include "Config.h"

#define EXPECT(condition) do { if (!(condition)) throw std::runtime_error("Gagal: " #condition); } while (false)

ShotResult shot(int first, std::vector<int> pockets = {}, bool scratch = false, bool rail = false) {
    ShotResult s;
    s.firstContactId = first;
    s.pocketedBallIds = pockets;
    s.cueBallPocketed = scratch;
    s.railAfterContact = rail;
    return s;
}

// Meja sudah tertutup: Pemain 1 = solid, Pemain 2 = stripe.
void closeTable(RuleManager& r) {
    r.tableOpen = false;
    r.player1.group = SOLID;
    r.player2.group = STRIPE;
}

// Pemain 1 sudah memasukkan solid 1..count.
void giveSolids(RuleManager& r, int count) {
    for (int n = 1; n <= count; ++n) r.player1.addPocketedBall(n);
}

int main() {
    int checks = 0;
    const auto check = [&](bool ok, const char* name) {
        if (!ok) throw std::runtime_error(name);
        ++checks;
    };

    // ---- Open table ----
    {
        RuleManager r;
        EXPECT(r.activePlayerIndex == 1);
        check(r.tableOpen && r.player1.group == UNASSIGNED && r.player2.group == UNASSIGNED,
              "Meja terbuka di awal");
    }
    {
        RuleManager r;
        r.processShotResult(shot(1, {1}));
        check(!r.isFoul && !r.tableOpen && r.player1.group == SOLID && r.player2.group == STRIPE &&
                  r.activePlayerIndex == 1 && r.player1.pocketedBalls.size() == 1,
              "Solid pertama menentukan kelompok, giliran lanjut");
    }
    {
        RuleManager r;
        r.processShotResult(shot(9, {9}));
        check(!r.isFoul && r.player1.group == STRIPE && r.player2.group == SOLID &&
                  r.activePlayerIndex == 1 && r.player1.pocketedBalls.size() == 1,
              "Stripe pertama menentukan kelompok");
    }
    {
        RuleManager r;
        r.processShotResult(shot(1, {1, 9}));
        check(!r.isFoul && r.tableOpen && r.activePlayerIndex == 1 && r.pocketedIds.size() == 2,
              "Dua kelompok sekaligus: meja tetap terbuka");
    }
    {
        RuleManager r;
        r.processShotResult(shot(1, {0, 1}, true));
        check(r.isFoul && r.tableOpen && r.activePlayerIndex == 2 && r.pocketedIds.size() == 1,
              "Foul tidak menentukan kelompok");
    }
    {
        RuleManager r;
        r.processShotResult(shot(8, {}, false, true));
        check(r.isFoul && r.activePlayerIndex == 2, "Meja terbuka: sentuh bola 8 lebih dulu = foul");
    }
    {
        RuleManager r;
        r.processShotResult(shot(1, {1}));
        r.processShotResult(shot(1, {}, false, true));      // Pemain 1 tidak memasukkan bola
        r.processShotResult(shot(9, {9}));                  // Pemain 2 memasukkan stripe
        check(r.player2.pocketedBalls.size() == 1 && r.activePlayerIndex == 2,
              "Bola yang masuk dicatat ke pemilik kelompok");
    }

    // ---- Aturan umum ----
    { RuleManager r; r.processShotResult(shot(-1)); check(r.isFoul && r.activePlayerIndex == 2, "Miss = foul"); }
    { RuleManager r; r.processShotResult(shot(-1)); check(r.lastMessage.rfind("FOUL", 0) == 0, "Pesan foul tersedia untuk HUD"); }
    { RuleManager r; closeTable(r); r.processShotResult(shot(9, {9})); check(r.isFoul && r.activePlayerIndex == 2 && r.player2.pocketedBalls.size() == 1, "Salah grup"); }
    { RuleManager r; r.processShotResult(shot(1, {}, false, true)); check(!r.isFoul && r.activePlayerIndex == 2, "Rail sesudah kontak"); }
    { RuleManager r; r.processShotResult(shot(1)); check(r.isFoul && r.activePlayerIndex == 2, "Tanpa rail"); }
    { RuleManager r; closeTable(r); r.processShotResult(shot(1, {9})); check(!r.isFoul && r.activePlayerIndex == 2 && r.player2.pocketedBalls.size() == 1, "Bola lawan masuk sah"); }
    { RuleManager r; closeTable(r); r.processShotResult(shot(8, {8})); check(r.isGameOver && r.winnerId == 2, "Bola 8 terlalu dini"); }
    { RuleManager r; closeTable(r); giveSolids(r, 7); r.processShotResult(shot(8, {8})); check(r.isGameOver && r.winnerId == 1, "Bola 8 sah"); }
    { RuleManager r; closeTable(r); giveSolids(r, 7); r.processShotResult(shot(8, {0, 8}, true)); check(r.isGameOver && r.winnerId == 2, "Scratch bola 8"); }
    { RuleManager r; closeTable(r); giveSolids(r, 7); r.processShotResult(shot(2, {}, false, true)); check(r.isFoul && r.activePlayerIndex == 2, "Salah target bola 8"); }
    { RuleManager r; r.timeOut(); check(r.isFoul && r.activePlayerIndex == 2 && r.lastMessage.rfind("FOUL", 0) == 0, "Waktu habis = foul, giliran lawan"); }
    { RuleManager r; check(r.isLegalFirstTarget(1, SOLID) && r.isLegalFirstTarget(9, STRIPE) && !r.isLegalFirstTarget(8, EIGHT), "Meja terbuka: semua kecuali bola 8 boleh"); }
    { RuleManager r; closeTable(r); check(r.isLegalFirstTarget(3, SOLID) && !r.isLegalFirstTarget(12, STRIPE) && !r.isLegalFirstTarget(8, EIGHT), "Kelompok solid: stripe dan bola 8 terlarang"); }
    { RuleManager r; closeTable(r); giveSolids(r, 7); check(r.isLegalFirstTarget(8, EIGHT) && !r.isLegalFirstTarget(12, STRIPE), "Kelompok habis: hanya bola 8"); }
    { RuleManager r; closeTable(r); giveSolids(r, 6); r.processShotResult(shot(7, {7, 8})); check(r.isGameOver && r.winnerId == 2, "Bola 8 bersama bola terakhir = kalah"); }
    { RuleManager r; closeTable(r); r.processShotResult(shot(1, {1, 2, 3, 4, 5, 6, 7})); check(r.player1.isGroupCleared() && r.activePlayerIndex == 1, "Seluruh solid tercatat"); r.processShotResult(shot(8, {8})); check(r.isGameOver && r.winnerId == 1, "Lanjut bola 8"); }

    // ---- Fisika (posisi dihitung dari ukuran meja, bukan koordinat tetap) ----
    {
        Table table;
        PhysicsEngine engine;
        std::vector<Ball> balls;
        const float cy = table.bounds.position.y + table.bounds.size.y / 2.f;
        const float x0 = table.bounds.position.x + 100.f;
        balls.emplace_back(0, WHITE, sf::Vector2f(x0, cy));
        balls.emplace_back(1, SOLID, sf::Vector2f(x0 + 50.f, cy));
        balls[0].velocity = {360.f, 0.f};
        engine.beginShot();
        for (int i = 0; i < 800; ++i) engine.update(balls, table, .01f);
        check(engine.areAllBallsStopped(balls) && engine.getShotResult().firstContactId == 1,
              "Fisika tumbukan dan berhenti");
    }
    {
        Table table;
        PhysicsEngine engine;
        std::vector<Ball> balls;
        const sf::Vector2f pocket = table.pockets[1];   // lubang tengah atas
        balls.emplace_back(0, WHITE, sf::Vector2f(pocket.x, pocket.y + 14.f));
        balls[0].velocity = {0.f, -37.f};
        engine.beginShot();
        engine.update(balls, table, .1f);
        check(engine.getShotResult().cueBallPocketed, "Deteksi scratch");
    }
    {
        // Momentum searah sumbu x bertahan setelah tumbukan (selisih hanya dari gesekan).
        Table table;
        PhysicsEngine engine;
        std::vector<Ball> balls;
        const float cy = table.bounds.position.y + table.bounds.size.y / 2.f;
        const float x0 = table.bounds.position.x + 300.f;
        balls.emplace_back(0, WHITE, sf::Vector2f(x0, cy));
        balls.emplace_back(1, SOLID, sf::Vector2f(x0 + 2.f * cfg::ballRadius + 8.f, cy));
        balls[0].velocity = {300.f, 0.f};
        engine.beginShot();
        // Gesekan meja adalah gaya luar, jadi momentum dicek tepat di langkah tumbukan:
        // selisihnya hanya gesekan satu langkah simulasi.
        float before = 0.f, after = 0.f;
        for (int i = 0; i < 240 && balls[1].velocity.x <= 0.f; ++i) {
            before = balls[0].velocity.x + balls[1].velocity.x;
            engine.update(balls, table, cfg::physicsStep);
            after = balls[0].velocity.x + balls[1].velocity.x;
        }
        const float frictionPerStep = 2.f * cfg::slidingFriction * cfg::gravity * cfg::physicsStep;
        check(balls[1].velocity.x > 0.f && std::abs(after - before) <= frictionPerStep + 1.f &&
                  std::abs(balls[0].velocity.y + balls[1].velocity.y) < .01f,
              "Momentum bertahan saat tumbukan");
    }
    {
        // Bola yang dipukul meluncur dulu, lalu menggelinding di 5/7 laju awal.
        Ball ball(0, WHITE, {500.f, 500.f});
        ball.velocity = {700.f, 0.f};
        for (int i = 0; i < 240; ++i)
            ball.applyFriction(cfg::slidingFriction * cfg::gravity, 0.f, cfg::physicsStep);
        check(std::abs(ball.velocity.x - 500.f) < 1.f && std::abs(ball.rollVelocity.x - ball.velocity.x) < .01f,
              "Meluncur lalu menggelinding (5/7 laju)");
    }
    {
        // Bola cepat memantul di bantalan dan tidak pernah keluar dari meja.
        Table table;
        PhysicsEngine engine;
        std::vector<Ball> balls;
        const float cy = table.bounds.position.y + table.bounds.size.y / 2.f;
        const float left = table.bounds.position.x + cfg::ballRadius;
        const float right = table.bounds.position.x + table.bounds.size.x - cfg::ballRadius;
        balls.emplace_back(0, WHITE, sf::Vector2f(table.bounds.position.x + 200.f, cy));
        balls[0].velocity = {cfg::maxShotSpeed, 0.f};
        engine.beginShot();
        bool inside = true;
        for (int i = 0; i < 300; ++i) {
            engine.update(balls, table, .016f);
            const float x = balls[0].position.x;
            inside = inside && x >= left - .01f && x <= right + .01f;
        }
        check(inside && balls[0].isActive, "Bola memantul di bantalan dan tetap di dalam meja");
    }
    {
        // Bola dari tengah meja yang diarahkan ke pusat tiap lubang masuk ke lubang itu
        // (lewat mulut lubang, bukan terpantul bantalan).
        Table table;
        const sf::Vector2f center = table.bounds.position + table.bounds.size / 2.f;
        bool all = true;
        for (const sf::Vector2f pocket : table.pockets) {
            PhysicsEngine engine;
            std::vector<Ball> balls;
            balls.emplace_back(1, SOLID, center);
            const sf::Vector2f d = pocket - center;
            balls[0].velocity = d / std::sqrt(d.x * d.x + d.y * d.y) * 900.f;
            balls[0].rollVelocity = balls[0].velocity;
            engine.beginShot();
            for (int i = 0; i < 600 && balls[0].isActive; ++i) engine.update(balls, table, .01f);
            all = all && !balls[0].isActive;
        }
        check(all, "Bola masuk ke keenam lubang lewat mulut lubang");
    }
    {
        // Bola menyusuri bantalan atas menuju lubang sudut kiri atas ikut masuk (rahang lubang).
        Table table;
        PhysicsEngine engine;
        std::vector<Ball> balls;
        balls.emplace_back(1, SOLID, sf::Vector2f(table.bounds.position.x + 300.f,
                                                  table.bounds.position.y + cfg::ballRadius));
        balls[0].velocity = {-700.f, 0.f};
        balls[0].rollVelocity = balls[0].velocity;
        engine.beginShot();
        for (int i = 0; i < 600 && balls[0].isActive; ++i) engine.update(balls, table, .01f);
        const ShotResult result = engine.getShotResult();
        check(!balls[0].isActive && result.pocketedBallIds.size() == 1, "Bola menyusuri bantalan masuk lubang sudut");
    }

    // ---- Power ----
    check(PhysicsEngine::chargeForHold(-.2f) == 0.f, "Power minimum");
    check(std::abs(PhysicsEngine::chargeForHold(cfg::fullChargeSeconds / 2.f) - .5f) < .001f, "Setengah charge");
    check(std::abs(PhysicsEngine::shotSpeedForPower(1.f) - cfg::maxShotSpeed) < .01f &&
              std::abs(PhysicsEngine::shotSpeedForPower(0.f) - cfg::minShotSpeed) < .01f, "Power tarik: 0% dan 100%");
    check(PhysicsEngine::chargeForHold(6.f) == 1.f, "Power maksimum dibatasi");
    check(PhysicsEngine::shotSpeedForHold(1.8f) > PhysicsEngine::shotSpeedForHold(.2f),
          "Pukulan tahan lebih lama lebih kuat");
    {
        PhysicsEngine engine;
        Ball cueBall(0, WHITE, {260.f, 350.f});
        check(engine.shoot(cueBall, {10.f, 0.f}, .9f) && cueBall.velocity.x > 400.f &&
                  std::abs(cueBall.velocity.y) < .001f, "Pukulan mouse terarah dan ternormalisasi");
        check(!engine.shoot(cueBall, {0.f, 0.f}, .5f), "Arah nol ditolak");
        cueBall.isActive = false;
        check(!engine.shoot(cueBall, {1.f, 0.f}, .5f), "Bola putih tidak aktif tidak dipukul");
    }
    std::cout << "OK: " << checks << " pemeriksaan aturan, power tahan mouse, dan fisika lulus.\n";
    return 0;
}
