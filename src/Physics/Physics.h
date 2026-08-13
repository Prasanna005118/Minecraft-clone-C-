#pragma once

class Player;
class World;

class Physics {
public:
    void update(Player& player, const World& world, float deltaTime);
};
