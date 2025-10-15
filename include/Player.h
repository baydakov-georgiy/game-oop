#pragma once

#include "Entity.h"
#include "GameObject.h"

enum AttackMode {
    CLOSE_COMBAT,
    RANGED_COMBAT,
};

class Player: public Entity {
private:
    int xp;
    int level;
    AttackMode attackMode = CLOSE_COMBAT;
    int rangeDamage;
    int range;

public:
    Player(int x, int y)
        : Entity(x, y, 'P', "\033[32m", 100, 10, 1, ObjectTag::TAG_PLAYER),
          xp(0), level(1), rangeDamage(100), range(5) {}


    int getRangeDamage() { return rangeDamage; }
    int getRange() { return range; }
    AttackMode getAttackMode() { return attackMode; }

    void attack(Entity* target) {
        if (target && target->isAlive()) {
            switch (attackMode) {
            default:
            case AttackMode::CLOSE_COMBAT:
                target->takeDamage(damage);
                break;
            case AttackMode::RANGED_COMBAT:
                target->takeDamage(rangeDamage);
                break;
            }
        }
    }

    void toggleAttackMode() {
        if (attackMode == CLOSE_COMBAT) {
            attackMode = RANGED_COMBAT;
        } else {
            attackMode = CLOSE_COMBAT;
        }
    }

    std::unique_ptr<GameObject> clone() const override {
        auto p = std::make_unique<Player>(x, y);
        p->health = this->health;
        p->maxHealth = this->maxHealth;
        p->damage = this->damage;
        p->speed = this->speed;
        p->attackMode = this->attackMode;
        p->rangeDamage = this->rangeDamage;
        p->range = this->range;
        p->canMove = this->canMove;
        return p;
    }
};
