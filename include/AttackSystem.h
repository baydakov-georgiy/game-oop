#pragma once

#include "Enemy.h"
#include "Field.h"
#include "GameObject.h"

class AttackSystem {
    Field *field;
    Player *player;
public:
    AttackSystem(Field* _field, Player* _player)
        : field(_field), player(_player) {}
    
    void takeDamageToCell(int dmg, int cellX, int cellY) {
        if (!field->isInBounds(cellX, cellY)) return;
        GameObject* object = field->getObjectAt(cellX, cellY);
        if (object && object->isEnemy()) {
            Enemy* enemy = static_cast<Enemy*>(object);
            enemy->takeDamage(dmg);
        }
    }

    void takeDamageToRadius(int dmg, int radius, int centerX, int centerY) {
        for (auto& obj : field->getObjects()) {
            if (!obj->isEnemy()) continue;
            int x = obj->getX();
            int y = obj->getY();
            if (x >= centerX - radius && x <= centerX + radius
                    && y >= centerY - radius && y <= centerY + radius) {
                Enemy* enemy = static_cast<Enemy*>(obj.get());
                enemy->takeDamage(dmg);
            }
        }
    }
};
