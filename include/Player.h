#pragma once

#include "Entity.h"
#include "GameObject.h"
#include "Hand.h"

enum AttackMode {
    CLOSE_COMBAT,
    RANGED_COMBAT,
};

class Player: public Entity {
private:
    Hand hand;
    int xp;
    int level;
    AttackMode attackMode = CLOSE_COMBAT;
    int rangeDamage;
    int range;

public:
    Player(int x, int y)
        : Entity(x, y, 'P', "\033[32m", 100, 10, 1, ObjectTag::TAG_PLAYER),
          hand(5), xp(0), level(1), rangeDamage(100), range(4) {}


    int getRangeDamage() { return rangeDamage; }
    int getRange() { return range; }
    AttackMode getAttackMode() { return attackMode; }
    Hand& getHand() { return hand; }

    bool isInAttackRange(int cellX, int cellY) {
        int dx = abs(cellX - x);
        int dy = abs(cellY - y);
        return dx*dx + dy*dy <= range * range;
    }

    bool castSpell(int spellIndex, Field& field, int targetX, int targetY);
    void attack(Entity* target);
    void toggleAttackMode();
    std::unique_ptr<GameObject> clone() const override;
};
