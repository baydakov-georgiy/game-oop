#pragma once

#include "GameObject.h"
#include "Player.h"
#include "Enemy.h"
#include <vector>
#include <memory>

class Field {
    int width;
    int height;
    Player* player;
    std::vector<std::unique_ptr<GameObject>> objects;

public:
    Field(int width, int height)
        : width(width), height(height), player(nullptr) {}

    // Deep copy
    Field(const Field& other)
        : width(other.width), height(other.height), player(other.player) {
        objects.reserve(other.objects.size());
        for (const auto& obj : other.objects) {
            objects.push_back(obj->clone());
        }
    }

    // Move
    Field(Field&& other) noexcept
        : width(other.width), height(other.height), 
          player(other.player), objects(std::move(other.objects)) {
        other.width = 0;
        other.height = 0;
        other.player = nullptr;
    }

    // Copy = 
    Field& operator=(const Field& other) {
        if (this != &other) {
            width = other.width;
            height = other.height;
            player = other.player;
            
            objects.clear();
            objects.reserve(other.objects.size());
            for (const auto& obj : other.objects) {
                objects.push_back(obj->clone());
            }
        }
        return *this;
    }

    // Move =
    Field& operator=(Field&& other) noexcept {
        if (this != &other) {
            width = other.width;
            height = other.height;
            player = other.player;
            objects = std::move(other.objects);
            
            other.width = 0;
            other.height = 0;
            other.player = nullptr;
        }
        return *this;
    }

    // Getters
    int getWidth() { return width; }
    int getHeight() { return height; }
    Player* getPlayer() { return player; }
    const std::vector<std::unique_ptr<GameObject>>& getObjects() const {
        return objects;
    }

    // Setters
    void setPlayer(Player* p) { player = p; }

    void addObject(std::unique_ptr<GameObject> obj) {
        objects.push_back(std::move(obj));
    }

    bool isInBounds(int x, int y) {
        return x >= 0 && x < width && y >= 0 && y < height;
    }

    GameObject* getObjectAt(int x, int y) {
        for (const auto& obj : objects) {
            if (obj->getX() == x && obj->getY() == y) {
                return obj.get();
            }
        }
        return nullptr;
    }

    void removeDeadEnemies() {
        for (int i = objects.size() - 1; i >= 0; --i) {
            if (!objects[i]->hasTag(ObjectTag::TAG_ENEMY) && !objects[i]->hasTag(ObjectTag::TAG_TOWER)) continue;

            Enemy* enemy = static_cast<Enemy*>(objects[i].get());
            if (!enemy->isAlive()) {
                objects.erase(objects.begin() + i);
            }
        }
    }

    bool hasEnemies() {
        for (int i = 0; i < objects.size(); i++) {
            if (objects[i]->hasTag(ObjectTag::TAG_ENEMY) || objects[i]->hasTag(ObjectTag::TAG_TOWER)) {
                return true;
            }
        }
        return false;
    }
};
