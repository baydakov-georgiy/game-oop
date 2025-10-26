#pragma once

#include "Spell.h"
#include "Field.h"
#include "Player.h"
#include "Enemy.h"
#include "GameObject.h"

class AreaDamageSpell : public Spell {
    std::string name = "AreaDamage";
    int range = 5;
    int area = 2;
    int damage = 100;
    SpellType type = SpellType::AREA_DAMAGE;
public:
    bool use(Field& field, Player* caster, int targetX, int targetY) override {
        for (auto& obj : field.getObjects()) {
            if (!obj->isEnemy()) continue;
            int x = obj->getX();
            int y = obj->getY();
            if (x >= targetX - area && x <= targetX + area 
                    && y >= targetY - area && y <= targetY + area) {
                Enemy* enemy = static_cast<Enemy*>(obj.get());
                enemy->takeDamage(damage);
            }
        }
        return true;
    }

    virtual std::string getName() override { return name; }
    virtual int getRange() override { return range; }
    virtual int getDamage() override { return damage; }
    virtual SpellType getType() override { return type; } 
    virtual int getArea() { return area; }

    bool isInRange(int casterX, int casterY, int targetX, int targetY) override {
        int dx = targetX - casterX;
        int dy = targetY - casterY;
        return (dx * dx + dy * dy) <= (range * range);
    }
};
