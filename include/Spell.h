#pragma once 

#include <string>

class Player;
class Field;

enum class SpellType {
    DIRECT_DAMAGE,
    //AREA_DAMAGE,
    //HEAL,
    SPELL_TYPE_COUNT,
};

class Spell {
protected:
    std::string name;
    int range;
    int damage;
    SpellType type;
public:
    Spell(std::string name, int range, int damage, SpellType type) 
        : name(name), range(range), damage(damage), type(type) {}
    virtual ~Spell() = default;
    virtual bool use(Field& field, Player* caster, int targetX, int targetY) = 0;

    std::string getName() { return name; }
    int getRange() { return range; }
    int getDamage() { return damage; }
    SpellType getType() { return type; }

    bool isInRange(int casterX, int casterY, int targetX, int targetY) {
        int dx = targetX - casterX;
        int dy = targetY - casterY;
        return (dx * dx + dy * dy) <= (range * range);
    }
};
