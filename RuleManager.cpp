#include "RuleManager.h"
#include <algorithm>

namespace {
BallType groupOf(int id) {
    if (id >= 1 && id <= 7) return SOLID;
    if (id >= 9 && id <= 15) return STRIPE;
    return EIGHT;
}

bool isObjectBall(int id) {
    return (id >= 1 && id <= 7) || (id >= 9 && id <= 15);
}

std::string groupName(BallType group) {
    return group == SOLID ? "SOLID (1-7)" : "STRIPE (9-15)";
}

// Mengembalikan alasan foul, atau string kosong jika pukulan sah.
std::string foulReason(const ShotResult& r, bool open, bool readyForEight,
                       BallType shooterGroup, bool objectPocketed) {
    if (r.cueBallPocketed) return "FOUL: bola putih masuk lubang (scratch).";
    if (r.firstContactId < 0) return "FOUL: bola putih tidak mengenai bola objek.";
    if (readyForEight && r.firstContactId != 8)
        return "FOUL: harus mengenai bola 8 terlebih dahulu.";
    if (open && r.firstContactId == 8)
        return "FOUL: saat meja terbuka, bola 8 tidak boleh disentuh lebih dulu.";
    if (!open && !readyForEight && groupOf(r.firstContactId) != shooterGroup)
        return "FOUL: bola pertama yang terkena bukan kelompok sendiri.";
    if (!objectPocketed && !r.railAfterContact)
        return "FOUL: setelah kontak tidak ada bola ke bantalan/lubang.";
    return "";
}
}

RuleManager::RuleManager():
    player1(1, "Pemain 1"),
    player2(2, "Pemain 2"),
    activePlayerIndex(1), isFoul(false),
    isGameOver(false), winnerId(0), tableOpen(true),
    lastMessage("Meja terbuka. Pemain 1 memulai: masukkan bola mana saja kecuali bola 8.") {}

void RuleManager::processShotResult(const ShotResult& result) {
    if (isGameOver) return;
    Player& shooter = getActivePlayer();
    const int shooterId = shooter.id;
    const bool wasOpen = tableOpen;
    const bool readyForEight = isReadyForEight(); // status SEBELUM pukulan
    bool eightPocketed = false;
    bool solidPocketed = false;
    bool stripePocketed = false;

    for (const int id : result.pocketedBallIds) {
        if (id == 8) eightPocketed = true;
        else if (id >= 1 && id <= 7) solidPocketed = true;
        else if (id >= 9 && id <= 15) stripePocketed = true;
    }
    const bool objectPocketed = eightPocketed || solidPocketed || stripePocketed;

    const std::string reason =
        foulReason(result, wasOpen, readyForEight, shooter.group, objectPocketed);
    isFoul = !reason.empty();

    if (eightPocketed) {
        isGameOver = true;
        // Bola 8 sah hanya jika kelompok sudah habis sebelum pukulan dan tidak foul.
        winnerId = (readyForEight && !isFoul) ? shooterId : 3 - shooterId;
        lastMessage = winnerId == shooterId
        ? "Bola 8 masuk secara sah. Pemain " + std::to_string(winnerId) + " menang!"
        : "Bola 8 masuk tidak sah. Pemain " + std::to_string(winnerId) + " menang!";
        return;
    }

    // Catat bola yang masuk. Saat meja terbuka hanya disimpan di pocketedIds;
    // daftar tiap pemain diisi ketika kelompok ditentukan.
    for (const int id : result.pocketedBallIds) {
        if (!isObjectBall(id)) continue;
        pocketedIds.push_back(id);
        if (!tableOpen) ownerOfGroup(groupOf(id)).addPocketedBall(id);
    }

    // Open table: pukulan sah yang memasukkan bola dari SATU kelompok saja
    // menentukan kelompok. Foul atau dua kelompok sekaligus = meja tetap terbuka.
    bool assigned = false;
    if (tableOpen && !isFoul && solidPocketed != stripePocketed) {
        assignGroups(solidPocketed ? SOLID : STRIPE);
        assigned = true;
    }

    const bool ownBallPocketed = shooter.group == UNASSIGNED
        ? (solidPocketed || stripePocketed)
        : (shooter.group == SOLID ? solidPocketed : stripePocketed);

    if (isFoul) {
        switchTurn();
        lastMessage = reason + " Ball in hand untuk Pemain " +
                      std::to_string(activePlayerIndex) + ".";
    } else if (ownBallPocketed) {
        if (assigned) {
            const Player& other = shooterId == 1 ? player2 : player1;
            lastMessage = "Pemain " + std::to_string(shooterId) + " memegang " +
                          groupName(shooter.group) + ", Pemain " + std::to_string(other.id) +
                          " memegang " + groupName(other.group) + ". Giliran lanjut.";
        } else {
            lastMessage = "Pukulan sah! Pemain " + std::to_string(shooterId) + " lanjut.";
        }
    } else {
        switchTurn();
        lastMessage = "Giliran berpindah ke Pemain " + std::to_string(activePlayerIndex) + ".";
    }
}

void RuleManager::switchTurn() {
    activePlayerIndex = activePlayerIndex == 1 ? 2 : 1;
}

void RuleManager::timeOut() {
    isFoul = true;
    switchTurn();
    lastMessage = "FOUL: waktu habis. Ball in hand untuk Pemain " +
                  std::to_string(activePlayerIndex) + ".";
}

// Sama dengan aturan "sasaran pertama" pada processShotResult():
// bola 8 hanya boleh dikenai lebih dulu setelah kelompok sendiri habis,
// dan setelah kelompok ditentukan, bola lawan tidak boleh dikenai lebih dulu.
bool RuleManager::isLegalFirstTarget(int ballId, BallType type) const {
    if (isReadyForEight()) return ballId == 8;
    if (ballId == 8) return false;
    const Player& shooter = getActivePlayer();
    return tableOpen || shooter.group == UNASSIGNED || type == shooter.group;
}

bool RuleManager::isReadyForEight() const {
    return !tableOpen && getActivePlayer().isGroupCleared();
}

Player& RuleManager::ownerOfGroup(BallType group) {
    return player1.group == group ? player1 : player2;
}

void RuleManager::assignGroups(BallType shooterGroup) {
    Player& shooter = getActivePlayer();
    Player& opponent = activePlayerIndex == 1 ? player2 : player1;
    shooter.group = shooterGroup;
    opponent.group = shooterGroup == SOLID ? STRIPE : SOLID;
    tableOpen = false;
    // Bola yang sudah masuk sebelum kelompok ditentukan ikut dihitung.
    player1.pocketedBalls.clear();
    player2.pocketedBalls.clear();
    for (const int id : pocketedIds) ownerOfGroup(groupOf(id)).addPocketedBall(id);
}

Player& RuleManager::getActivePlayer() {
    return activePlayerIndex == 1 ? player1 : player2;
}

const Player& RuleManager::getActivePlayer() const {
    return activePlayerIndex == 1 ? player1 : player2;
}
