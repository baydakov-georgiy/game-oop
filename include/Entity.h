#pragma once

#include "GameObject.h"

class Entity : public GameObject {
protected:
    int health;
    int maxHealth;
    int damage;
    int speed;
    int canMove = 0;

public:
    Entity(int x, int y, char sprite, std::string color,
           int health, int damage, int speed = 1, ObjectTag tags = ObjectTag::TAG_NONE)
        : GameObject(x, y, sprite, color, true, tags),
        health(health), maxHealth(health), damage(damage),
        speed(speed) {}

    virtual ~Entity() = default;

    // Getters
    int getHealth() { return health; }
    int getMaxHealth() { return maxHealth; }
    int getDamage() { return damage; }
    int getSpeed() { return speed; }
    int getCanMove() { return canMove; }

    void setCanMove(int isCanMove) { canMove = isCanMove; }

    void takeDamage(int dmg) {
        health -= dmg;
        if (health < 0) health = 0;
    }

    virtual void move(int dx, int dy) {
        x += dx;
        y += dy;
    }

    bool isAlive() const { return health > 0; }
};
