#pragma once

#include <memory>
#include "commands/ICommand.h"

// Шаблонный класс управления игрой
// TInputReader - класс, отвечающий за считывание и преобразование ввода
template<typename TInputReader>
class GameController {
private:
    TInputReader inputReader;
    Game* game;

public:
    explicit GameController(Game* gameInstance) : game(gameInstance) {}

    // Загрузка конфигурации управления
    void loadConfiguration(const std::string& configFile) {
        inputReader.loadKeybindings(configFile);
    }

    // Основной метод получения и обработки команды
    std::unique_ptr<ICommand> getNextCommand() {
        return inputReader.getCommand();
    }

    // Получение символа (для UI)
    char getChar() {
        return inputReader.getChar();
    }

    // Выполнение команды
    void executeCommand(std::unique_ptr<ICommand> command) {
        if (command && game) {
            command->execute(*game);
        }
    }
};
