#pragma once

#include <memory>

// Шаблонный класс визуализации игры
// TRenderer - класс, отвечающий за способ отрисовки игры
template<typename TRenderer>
class RenderingSystem {
private:
    std::unique_ptr<TRenderer> renderer;

public:
    template<typename... Args>
    RenderingSystem(Args&&... args) 
        : renderer(std::make_unique<TRenderer>(std::forward<Args>(args)...)) {}

    // Обновление ссылок на объекты игры
    void updateReferences(Field* field, Player* player) {
        if (renderer) {
            renderer->updateReferences(field, player);
        }
    }

    // Отрисовка игры
    void draw() {
        if (renderer) {
            renderer->render();
        }
    }

    // Очистка экрана
    void clearScreen() {
        if (renderer) {
            renderer->clearScreen();
        }
    }

    // Перемещение курсора (для UI элементов)
    void moveCursor(int x, int y) {
        if (renderer) {
            renderer->moveCursor(x, y);
        }
    }

    // Получение доступа к рендереру (если нужно)
    TRenderer* getRenderer() {
        return renderer.get();
    }
};
