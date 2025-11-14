#pragma once

#include <cctype>
#include <iostream>
#include <memory>
#include <termios.h>
#include <unistd.h>
#include <cstdlib>
#include <ctime>

#include "Colors.h"
#include "Field.h"
#include "InputManager.h"
#include "LevelManager.h"
#include "exceptions/GameException.h"

#include "systems/AISystem.h"
#include "systems/CollisionSystem.h"
#include "systems/RenderSystem.h"
#include "systems/AttackSystem.h"
#include "systems/TargetingSystem.h"
#include "systems/SaveSystem.h"

#include "objects/Player.h"
#include "objects/Enemy.h"
#include "objects/SlowCell.h"
#include "objects/StaticObject.h"

#include "spells/SpellFactory.h"

enum class GameState {
    MAIN_MENU,
    PLAYING,
    LEVEL_COMPLETE,
    UPGRADE_MENU,
    GAME_OVER,
    GAME_WIN,
    PAUSED,
    QUIT
};

class Game {
private:
    bool running;
    GameState state;

    // world
    std::unique_ptr<Field> field;
    std::unique_ptr<Player> player;
    LevelManager levelManager;

    // terminal
    struct termios oldSettings;

    // systems
    InputManager inputManager;
    CollisionSystem collisionSystem;
    AISystem aiSystem;
    TargettingSystem targettingSystem;
    std::unique_ptr<AttackSystem> attackSystem;
    std::unique_ptr<RenderSystem> renderSystem;
    SaveSystem saveSystem;

    // spells
    std::vector<std::unique_ptr<ISpell>> spellChoices;
    bool isChoosingSpell = false;
    bool isUpgrading = false;

    int step = 0;

public:
    Game() : running(true), state(GameState::MAIN_MENU) {
        std::srand(std::time(nullptr));
        initTerminal();
    }

    ~Game() {
        restoreTerminal();
    }

    void run() {
        try {
            while (running && state != GameState::QUIT) {
                switch (state) {
                    case GameState::MAIN_MENU:
                        showMainMenu();
                        break;
                    case GameState::PLAYING:
                        gameLoop();
                        break;
                    case GameState::LEVEL_COMPLETE:
                        handleLevelComplete();
                        break;
                    case GameState::UPGRADE_MENU:
                        showUpgradeMenu();
                        break;
                    case GameState::GAME_OVER:
                        handleGameOver();
                        break;
                    case GameState::GAME_WIN:
                        handleGameWin();
                        break;
                    default:
                        running = false;
                        break;
                }
            }
        } catch (const GameException& e) {
            showError(e.getFullMessage());
            handleGameOver();
        } catch (const std::exception& e) {
            showError(std::string("Unexpected error: ") + e.what());
            handleGameOver();
        }
    }

private:
    void initTerminal() {
        tcgetattr(STDIN_FILENO, &oldSettings);
        struct termios newSettings = oldSettings;
        newSettings.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newSettings);
    }

    void restoreTerminal() {
        if (renderSystem) {
            renderSystem->clearScreen();
        }
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
    }

    void initNewGame() {
        levelManager.setLevel(1);
        initLevel();
        state = GameState::PLAYING;
    }

    void initLevel() {
        auto [width, height] = levelManager.getFieldSize();
        
        field = std::make_unique<Field>(width, height);
        
        if (!player) {
            player = std::make_unique<Player>(1, 1);
        } else {
            player->setX(1);
            player->setY(1);
            player->restoreHealth();
        }
        
        field->setPlayer(player.get());
        
        if (!attackSystem) {
            attackSystem = std::make_unique<AttackSystem>(field.get(), player.get());
        } else {
            attackSystem->updateReferences(field.get(), player.get());
        }
        
        if (!renderSystem) {
            renderSystem = std::make_unique<RenderSystem>(field.get(), player.get(), targettingSystem);
        } else {
            renderSystem->updateReferences(field.get(), player.get());
        }
        
        levelManager.initializeLevel(*field);
    }

    void gameLoop() {
        while (running && state == GameState::PLAYING) {
            if (player->canLevelUp() && !isChoosingSpell) {
                player->levelUp();
                showSpellChoice();
            }

            if (isChoosingSpell) {
                char ch;
                do {
                    ch = inputManager.getChar();
                } while (!processSpellChoice(ch));
                continue;
            }

            renderSystem->draw();
            displayGameHint();

            if (!player->isAlive()) {
                state = GameState::GAME_OVER;
                break;
            }

            if (levelManager.isLevelCompleted(*field)) {
                state = GameState::LEVEL_COMPLETE;
                break;
            }

            Command cmd = inputManager.getCommand();
            
            bool playerActed = processCommand(cmd);

            if (!playerActed) continue;

            if (isUpdateField()) {
                updateGameWorld();
            }
        }
    }

    void displayGameHint() {
        renderSystem->moveCursor(0, field->getHeight() + 1);
        std::cout << '\n' << TermColors::GRAY_MAGENTA; 
        std::cout << "Level: " << levelManager.getCurrentLevel() 
                  << " | HP: " << player->getHealth() << "/" << player->getMaxHealth()
                  << " | XP: " << player->getXP() << "/" << player->getXPToNextLevel()
                  << " | Player Level: " << player->getLevel() << std::endl;
        if (player->getAttackMode() == AttackMode::CLOSE_COMBAT) {
            std::cout << "| Damage: " << player->getDamage() << std::endl;
        } else {
            std::cout << "| Range Damage: " << player->getRangeDamage() << std::endl;
        }
        std::cout << "Spells: \n";
        Hand& hand = player->getHand();
        int spellIndex = 0;
        for (const auto& spell : hand.getSpells()) {
            std::cout << spellIndex << ". " << spell->getName() << std::endl;
            spellIndex++;
        }
        std::cout << "\n[W/A/S/D] Move | [Space] Attack | [E] Toggle Attack Mode | [C] Cast Spell";
        std::cout << "\n[F] Save | [L] Load | [Q] Quit\033[0m\n";
    }

    bool processCommand(Command cmd) {
        if (targettingSystem.getIsActive()) {
            return processTargetting(cmd);
        }

        if (cmd == Command::SAVE_GAME) {
            saveGame();
            return false;
        }

        if (cmd == Command::LOAD_GAME) {
            loadGame();
            return false;
        }

        int dx = 0;
        int dy = 0;

        if (player->getCanMove() != 0 && player->getCanMove() < 2) {
            player->setCanMove(player->getCanMove() + 1);
        } else {
            player->setCanMove(0);
        }

        switch(cmd) {
            case Command::MOVE_DOWN:
                dy++;
                break;
            case Command::MOVE_LEFT:
                dx--;
                break;
            case Command::MOVE_RIGHT:
                dx++;
                break;
            case Command::MOVE_UP:
                dy--;
                break;
            case Command::QUIT:
                state = GameState::QUIT;
                running = false;
                return false;
            case Command::CHANGE_ATTACK_MODE:
                player->toggleAttackMode();
                return false;
            case Command::ATTACK:
                if (player->getAttackMode() == AttackMode::CLOSE_COMBAT) {
                    Command newCmd = inputManager.getCommand();
                    return processCommand(newCmd);
                } else {
                    attackSystem->setAttackType(AttackType::RANGE);
                    targettingSystem.startRangedAttack(player.get());
                }
                return false;
            case Command::CAST_SPELL: {
                Hand& hand = player->getHand();
                int spellIndex = hand.getSize();
                char ch;
                while (spellIndex >= hand.getSize()) {
                    ch = inputManager.getChar();
                    if (ch == 27) return false; // ESC
                    if (std::isdigit(ch)) {
                        spellIndex = ch - '0';
                    }
                }
                ISpell* spell = hand.getSpell(spellIndex);
                attackSystem->setActiveSpellIndex(spellIndex);
                attackSystem->setAttackType(AttackType::SPELL);
                targettingSystem.startCastSpell(player.get(), spell);
                return false;
            }
            case Command::NONE:
            default:
                return false;
        }

        collisionSystem.tryMovePlayer(*field, dx, dy);
        return true;
    }

    bool processTargetting(Command cmd) {
        switch(cmd) {
            case Command::MOVE_UP:
                targettingSystem.moveCursor(0, -1, *field);
                break;
            case Command::MOVE_DOWN:
                targettingSystem.moveCursor(0, 1, *field);
                break;
            case Command::MOVE_LEFT:
                targettingSystem.moveCursor(-1, 0, *field);
                break;
            case Command::MOVE_RIGHT:
                targettingSystem.moveCursor(1, 0, *field);
                break;
            case Command::CONFIRM:
                if (targettingSystem.confirm()) {
                    return attackSystem->executeAttack(
                            targettingSystem.getCursorX(),
                            targettingSystem.getCursorY());
                }
                break;
            case Command::CANCEL:
                targettingSystem.cancel();
                return false;
            case Command::QUIT:
                running = false;
                break;
            default:
                return false;
        }
        return true;
    }

    bool isUpdateField() {
        return !targettingSystem.getIsActive();
    }

    void updateGameWorld() {
        // Phase 1: Allies turn (if any - not implemented yet)
        
        // Phase 2: Enemies turn
        aiSystem.updateEnemies(*field, collisionSystem);
        
        // Phase 3: Enemy towers turn (damage player if in range)
        updateTowers();
        
        // Phase 4: Remove dead entities
        field->removeDeadEnemies();
        
        // Phase 5: Award XP for kills
        // Simplified: enemies die and player gets XP
    }

    void updateTowers() {
        for (auto& obj : field->getObjects()) {
            if (obj->getTags() & ObjectTag::TAG_TOWER) {
                Entity* tower = dynamic_cast<Entity*>(obj.get());
                if (tower && tower->isAlive()) {
                    int dx = player->getX() - tower->getX();
                    int dy = player->getY() - tower->getY();
                    int distSq = dx*dx + dy*dy;
                    
                    // Tower range is about 5 tiles
                    if (distSq <= 25) {
                        player->takeDamage(tower->getDamage());
                    }
                }
            }
        }
    }


    // UI Screens
    void  showMainMenu();
    void showMainMenuScreen();
    void handleMainMenuKb();

    void showUpgradeMenu();
    void showUpgradeMenuScreen();
    bool handleUpgradeMenuKb();

    void handleGameOver();
    void showGameOverScreen();
    void handleGameOverKb();
    
    void handleGameWin();
    void showGameWinScreen();

    void handleLevelComplete();
    void showLevelCompleteScreen();

    void showError(const std::string& message);
    void showErrorScreen(const std::string message);

    // TODO: CHNAGE UPGRADE
    void upgradeRandomSpell() {
        Hand& hand = player->getHand();
        if (hand.isEmpty()) {
            std::cout << "\n\033[31mNo spells to upgrade!\033[0m\n";
            return;
        }
        
        int index = rand() % hand.getSize();
        ISpell* spell = hand.getSpell(index);
        
        if (spell) {
            // Create upgraded version of the spell
            int newRange = spell->getRange() + 1;
            int newDamage = spell->getDamage() + 10;
            int newArea = spell->getAreaSize();
            
            auto upgradedSpell = SpellFactory::createSpell(
                spell->getType(), newRange, newDamage, newArea
            );
            
            hand.removeSpell(index);
            hand.addSpell(std::move(upgradedSpell));
            
            std::cout << "\n\033[32mSpell upgraded!\033[0m\n";
        }
    }

    void saveGame() {
        try {
            saveSystem.save(field.get(), player.get(), levelManager.getCurrentLevel());
            renderSystem->clearScreen();
            std::cout << "\033[32mGame saved successfully!\033[0m\n";
            sleep(1);
        } catch (const GameException& e) {
            renderSystem->clearScreen();
            std::cout << "\033[31mFailed to save: " << e.getFullMessage() << "\033[0m\n";
            sleep(2);
        }
    }

    void loadGame() {
        try {
            // First, get save info to know the correct field dimensions
            auto saveInfo = saveSystem.getSaveInfo();
            
            // Create field with correct dimensions from save file
            field = std::make_unique<Field>(saveInfo.fieldWidth, saveInfo.fieldHeight);
            
            if (!player) {
                player = std::make_unique<Player>(1, 1);
            }
            
            // Now load the full game state
            int loadedLevel = saveInfo.level;
            saveSystem.load(field.get(), player.get(), loadedLevel);
            levelManager.setLevel(loadedLevel);
            
            field->setPlayer(player.get());
            
            // Update or create attack system
            if (!attackSystem) {
                attackSystem = std::make_unique<AttackSystem>(field.get(), player.get());
            } else {
                attackSystem->updateReferences(field.get(), player.get());
            }
            
            // Update or create render system
            if (!renderSystem) {
                renderSystem = std::make_unique<RenderSystem>(field.get(), player.get(), targettingSystem);
            } else {
                renderSystem->updateReferences(field.get(), player.get());
            }
            
            std::cout << "\033[2J\033[H"; // Clear screen
            std::cout << "\033[32mGame loaded successfully!\033[0m\n";
            sleep(1);
            
            state = GameState::PLAYING;
            
        } catch (const FileNotFoundException& e) {
            renderSystem->clearScreen();
            std::cout << "\033[31mSave file not found!\033[0m\n";
            sleep(2);
            state = GameState::MAIN_MENU;
        } catch (const GameException& e) {
            renderSystem->clearScreen();
            std::cout << "\033[31mFailed to load: " << e.getFullMessage() << "\033[0m\n";
            sleep(2);
            state = GameState::MAIN_MENU;
        }
    }

};
