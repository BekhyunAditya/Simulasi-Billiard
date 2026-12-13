#pragma once
#include "Player.h"
#include "PhysicsEngine.h"
#include <string>
#include <vector>

class RuleManager {
public:
    Player player1;
    Player player2;
    int activePlayerIndex;
    bool isFoul;
    bool isGameOver;
    int winnerId;
    bool tableOpen;                  // true sampai ada bola sah pertama yang menentukan kelompok
    std::string lastMessage;         // pesan untuk HUD dan layar hasil
    std::vector<int> pocketedIds;    // semua bola objek (1-7, 9-15) yang sudah masuk

    RuleManager();
    void processShotResult(const ShotResult& result);
    void switchTurn();
    void timeOut();                  // waktu giliran habis: foul, lawan dapat ball in hand
    bool isLegalFirstTarget(int ballId, BallType type) const;  // boleh dikenai lebih dulu?
    bool isReadyForEight() const;    // pemain aktif sudah menghabiskan kelompoknya
    Player& getActivePlayer();
    const Player& getActivePlayer() const;

private:
    Player& ownerOfGroup(BallType group);
    void assignGroups(BallType shooterGroup);
};
