#pragma once

#include "GameObject.h"
#include <memory>

class Wall : public GameObject {
public:
    Wall(int x, int y, char sprite = '#', std::string color = "\033[37m")
        : GameObject(x, y, sprite, color, true) {}

    std::unique_ptr<GameObject> clone() const override {
        return std::make_unique<Wall>(x, y, sprite, color);
    }
};
