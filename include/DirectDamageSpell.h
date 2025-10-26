#pragma once

#include "Spell.h"
#include "Field.h"
#include "Player.h"
#include "Enemy.h"
#include "GameObject.h"

class DirectDamageSpell : public Spell {
    std::string name = "DirectDamage";
    int range = 5;
    int damage = 10;
    SpellType type = SpellType::DIRECT_DAMAGE;
public:
    bool use(Field& field, Player* caster, int targetX, int targetY) override {
        if (!field.isInBounds(targetX, targetY)) {
            return false;
        }

        if (!isInRange(caster->getX(), caster->getY(), targetX, targetY)) {
            return false;
        }

        GameObject* target = field.getObjectAt(targetX, targetY);
        if (!target || (!target->hasTag(ObjectTag::TAG_ENEMY) 
                        && !target->hasTag(ObjectTag::TAG_TOWER))) {
            return false;
        }

        Enemy* enemy = static_cast<Enemy*>(target);
        enemy->takeDamage(damage);
        return true;
    }

    virtual std::string getName() override { return name; }
    virtual int getRange() override { return range; }
    virtual int getDamage() override { return damage; }
    virtual SpellType getType() override { return type; } 

    bool isInRange(int casterX, int casterY, int targetX, int targetY) override {
        int dx = targetX - casterX;
        int dy = targetY - casterY;
        return (dx * dx + dy * dy) <= (range * range);
    }
};
