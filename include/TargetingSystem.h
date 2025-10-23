#include "Player.h"
#include "Field.h"

enum class TargettingMode {
    NONE,
    RANGED_ATTACK,
    SPELL_CAST,
};

class TargettingSystem {
    bool isActive;
    int cursorX;
    int cursorY;
    int maxRange;
    TargettingMode mode;
public:
    TargettingSystem() : isActive(false), cursorX(0), cursorY(0), maxRange(0), mode(TargettingMode::NONE) {}
    bool getIsActive() { return isActive; }
    int getCursorX() { return cursorX; }
    int getCursorY() { return cursorY; }
    int getMaxRange() { return maxRange; }
    TargettingMode getTargettingMode() { return mode; }

    void startRangedAttack(Player* player) {
        isActive = true;        
        mode = TargettingMode::RANGED_ATTACK;

        cursorX = player->getX();
        cursorY = player->getY();
    }

    void moveCursor(int dx, int dy, const Field& field) {
        if(!isActive) return;

        int newX = cursorX + dx;
        int newY = cursorY + dy;

        if (field.isInBounds(newX, newY)) {
            cursorX = newX;
            cursorY = newY;
        }
    }

    bool confirm() {
        if (!isActive) return false;
        isActive = false;
        return true;
    }

    void cancel() {
        isActive = false;
        mode = TargettingMode::NONE;
    }
};
