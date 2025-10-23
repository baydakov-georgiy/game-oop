#pragma once

#include "Spell.h"
#include "Field.h"
#include "Player.h"
#include "Enemy.h"
#include "GameObject.h"

class DirectDamageSpell : public Spell {
public:
    DirectDamageSpell(const std::string name = "DirectDamage", int range = 5, int damage = 30)
        : Spell(name, range, damage, SpellType::DIRECT_DAMAGE) {}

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
};
