#include "Hand.h"
#include "DirectDamageSpell.h"
#include "AreaDamageSpell.h"
#include "Field.h"
#include "Player.h"
#include <random>

bool Hand::addSpell(std::unique_ptr<Spell> spell) {
    if (isFull()) return false;
    spells.push_back(std::move(spell));
    return true;
}

bool Hand::useSpell(int index, Field& field, Player* caster, int targetX, int targetY) {
    if (!isIndexInRange(index)) return false;
    bool result = spells[index]->use(field, caster, targetX, targetY);
    if (result) {
        removeSpell(index);
    }
    return result;
}

void Hand::removeSpell(int index) {
    if (isIndexInRange(index)) {
        spells.erase(spells.begin() + index);
    }
}

void Hand::addRandomSpell() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(
        0,
        static_cast<int>(SpellType::SPELL_TYPE_COUNT) - 1
    );
    
    SpellType type = static_cast<SpellType>(dis(gen));
    
    switch(type) {
        case SpellType::DIRECT_DAMAGE:
            addSpell(std::make_unique<DirectDamageSpell>());
            break;
        case SpellType::AREA_DAMAGE:
            addSpell(std::make_unique<AreaDamageSpell>());
            break;
#if 0
        case SpellType::HEAL:
            // addSpell(std::make_unique<HealSpell>());
            break;
#endif
        case SpellType::SPELL_TYPE_COUNT:
            break;
    }
}
