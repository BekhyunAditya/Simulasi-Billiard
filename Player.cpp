#include "Player.h"

Player::Player(int id, std::string name, BallType group)
    : id(id), name(name), group(group) {}

void Player::addPocketedBall(int ballId) {
    pocketedBalls.push_back(ballId);
}

bool Player::isGroupCleared() const {
    return group != UNASSIGNED && pocketedBalls.size() >= 7;
}
