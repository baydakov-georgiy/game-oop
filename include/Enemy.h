#pragma once

#include "Entity.h"
#include "GameObject.h"
#include <memory>

class Enemy : public Entity {
    int aggroRange;
public:
    Enemy(int x, int y, char sprite = 'E', std::string color = "\033[31m",
          int health = 30, int damage = 5, int speed = 1, int aggroRange = 10, ObjectTag tags = ObjectTag::TAG_ENEMY)
        : Entity(x, y, sprite, color, health, damage, speed, tags),
          aggroRange(aggroRange) {}
    
    int getAggroRange() const { return aggroRange; }

    void attack(Entity* target) {
        if (target && target->isAlive()) {
            target->takeDamage(damage);
        }
    }

    std::unique_ptr<GameObject> clone() const override {
        auto e = std::make_unique<Enemy>(
            x, y, sprite, color, health, damage, speed, aggroRange,
            static_cast<ObjectTag>(tags));
        e->setCanMove(this->canMove);
        return e;
    }
};
