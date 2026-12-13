#pragma once
#include "Ball.h"
#include <string>
#include <vector>

class Player {
public:
    int id;
    std::string name;
    BallType group;                  // UNASSIGNED selama meja masih terbuka
    std::vector<int> pocketedBalls;  // bola kelompok pemain ini yang sudah masuk

    Player(int id, std::string name, BallType group = UNASSIGNED);
    void addPocketedBall(int ballId);
    bool isGroupCleared() const;
};
