#include "Field.h"

GameObject* Field::getObjectAt(int x, int y) {
    for (const auto& obj : objects) {
        if (obj->getX() == x && obj->getY() == y) {
            return obj.get();
        }
    }
    return nullptr;
}

void Field::removeDeadEnemies() {
    for (int i = objects.size() - 1; i >= 0; --i) {
        if (!objects[i]->hasTag(ObjectTag::TAG_ENEMY) && !objects[i]->hasTag(ObjectTag::TAG_TOWER)) continue;

        Enemy* enemy = static_cast<Enemy*>(objects[i].get());
        if (!enemy->isAlive()) {
            objects.erase(objects.begin() + i);
        }
    }
}

bool Field::hasEnemies() {
    for (int i = 0; i < objects.size(); i++) {
        if (objects[i]->hasTag(ObjectTag::TAG_ENEMY) || objects[i]->hasTag(ObjectTag::TAG_TOWER)) {
            return true;
        }
    }
    return false;
}
