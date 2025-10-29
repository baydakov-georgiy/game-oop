#pragma once

#include "Spell.h"
#include "Field.h"
#include "Player.h"
#include "Enemy.h"
#include "GameObject.h"
#include "Trap.h"

class TrapSpell : public Spell {
    std::string name = "Trap";
    int range = 3;
    int damage = 50;
    int areaSize = 1;
    SpellType type = SpellType::TRAP;
    
public:
    bool use(Field& field, Player* caster, int targetX, int targetY) override {
        if (!field.isInBounds(targetX, targetY)) {
            return false;
        }

        if (!isInRange(caster->getX(), caster->getY(), targetX, targetY)) {
            return false;
        }

        // Проверяем, можно ли разместить ловушку (клетка должна быть пустой)
        GameObject* existingObject = field.getObjectAt(targetX, targetY);
        if (existingObject) {
            return false;
        }

        // Создаем и размещаем ловушку
        field.addObject(std::make_unique<Trap>(targetX, targetY, damage));
        return true;
    }

    std::string getName() override { return name; }
    int getRange() override { return range; }
    int getDamage() override { return damage; }
    SpellType getType() override { return type; } 
    int getAreaSize() override { return areaSize; }

    bool isInRange(int casterX, int casterY, int targetX, int targetY) override {
        int dx = targetX - casterX;
        int dy = targetY - casterY;
        return (dx * dx + dy * dy) <= (range * range);
    }
};
