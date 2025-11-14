#pragma once

#include <random>
#include "Config.h"
#include "Field.h"
#include "objects/Enemy.h"
#include "objects/Tower.h"
#include "objects/DamageTower.h"
#include "objects/StaticObject.h"
#include "objects/SlowCell.h"

class LevelManager {
private:
    int currentLevel;
    std::mt19937 rng;

public:
    LevelManager() : currentLevel(1) {
        rng.seed(std::random_device{}());
    }

    int getCurrentLevel() const { return currentLevel; }
    
    void nextLevel() { currentLevel++; }
    
    void setLevel(int level) { currentLevel = level; }

    // Generate field size based on level
    std::pair<int, int> getFieldSize() const {
        int baseWidth = 20;
        int baseHeight = 15;
        int levelBonus = (currentLevel - 1) * 3;
        return {baseWidth + levelBonus, baseHeight + levelBonus};
    }

    // Initialize level with enemies and obstacles
    void initializeLevel(Field& field) {
        // Clear existing objects (but keep player)
        // Field will be recreated in Game class
        
        int numEnemies = 2 + currentLevel * 2;
        int numWalls = 3 + currentLevel;
        int numTowers = std::min(1 + currentLevel / 2, 3);
        int numSlowCells = currentLevel / 2;

        // Generate enemies with increased stats
        int enemyHealthBonus = (currentLevel - 1) * 10;
        int enemyDamageBonus = (currentLevel - 1) * 3;
        
        std::uniform_int_distribution<> xDist(field.getWidth() / 2, field.getWidth() - 2);
        std::uniform_int_distribution<> yDist(1, field.getHeight() - 2);

        for (int i = 0; i < numEnemies; i++) {
            int x = xDist(rng);
            int y = yDist(rng);
            
            // Ensure enemy doesn't spawn on existing object
            while (field.getObjectAt(x, y) != nullptr) {
                x = xDist(rng);
                y = yDist(rng);
            }
            
            int health = 30 + enemyHealthBonus;
            int damage = 5 + enemyDamageBonus;
            
            field.addObject(std::make_unique<Enemy>(x, y, Config::Enemy::SPRITE, Config::Enemy::COLOR, health, damage, 1, 10));
        }

        // Generate walls
        std::uniform_int_distribution<> wallXDist(2, field.getWidth() / 3);
        std::uniform_int_distribution<> wallYDist(2, field.getHeight() - 3);
        
        for (int i = 0; i < numWalls; i++) {
            int x = wallXDist(rng);
            int y = wallYDist(rng);
            
            if (field.getObjectAt(x, y) == nullptr) {
                field.addObject(std::make_unique<Wall>(x, y));
            }
        }

        // Generate towers
        std::uniform_int_distribution<> towerXDist(field.getWidth() * 2 / 3, field.getWidth() - 2);
        std::uniform_int_distribution<> towerYDist(2, field.getHeight() - 3);
        
        for (int i = 0; i < numTowers; i++) {
            int x = towerXDist(rng);
            int y = towerYDist(rng);
            
            if (field.getObjectAt(x, y) == nullptr) {
                if (i % 2 == 0) {
                    field.addObject(std::make_unique<Tower>(x, y));
                } else {
                    field.addObject(std::make_unique<DamageTower>(x, y));
                }
            }
        }

        // Generate slow cells
        std::uniform_int_distribution<> slowXDist(3, field.getWidth() / 2);
        std::uniform_int_distribution<> slowYDist(3, field.getHeight() - 4);
        
        for (int i = 0; i < numSlowCells; i++) {
            int x = slowXDist(rng);
            int y = slowYDist(rng);
            
            if (field.getObjectAt(x, y) == nullptr) {
                field.addObject(std::make_unique<SlowCell>(x, y));
            }
        }
    }

    // Get level difficulty multiplier
    float getDifficultyMultiplier() const {
        return 1.0f + (currentLevel - 1) * 0.3f;
    }

    // Check if player completed level
    bool isLevelCompleted(const Field& field) const {
        return !field.hasEnemies();
    }
};
