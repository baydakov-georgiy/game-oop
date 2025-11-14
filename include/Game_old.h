#include <cctype>
#include <iostream>
#include <memory>
#include <termios.h>
#include <unistd.h>

#include "Field.h"
#include "InputManager.h"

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

class Game {
    // game state
    bool running;

    // game world
    std::unique_ptr<Field> field;
    std::unique_ptr<Player> player;

    // terminal
    struct termios oldSettings;

    // systems
    InputManager inputManager;
    CollisionSystem collisionSystem;
    AISystem aiSystem;
    TargettingSystem targettingSystem;
    AttackSystem* attackSystem;
    RenderSystem renderSystem;
    SaveSystem saveSystem;

    // spells
    std::vector<std::unique_ptr<ISpell>> spellChoices;
    bool isChoosingSpell = false;

    int step = 0;

public:
    Game(int fieldWidth = 20, int fieldHeigt = 15) 
        : field(std::make_unique<Field>(fieldWidth, fieldHeigt)),
          player(std::make_unique<Player>(1, 1)),
          renderSystem(field.get(), player.get(), targettingSystem) {
        
        field->setPlayer(player.get());
        attackSystem = new AttackSystem(field.get(), player.get());
        initLevel();
        initTerminal();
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


    bool proccessCommand(Command cmd) {
        if (targettingSystem.getIsActive()) {
            return processTargetting(cmd);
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
                running = false;
                break;
            case Command::CHANGE_ATTACK_MODE:
                player->toggleAttackMode();
                break;
            case Command::ATTACK:
                if (player->getAttackMode() == AttackMode::CLOSE_COMBAT) {
                    Command newCmd = inputManager.getCommand();
                    proccessCommand(newCmd);
                } else {
                    attackSystem->setAttackType(AttackType::RANGE);
                    targettingSystem.startRangedAttack(player.get());
                }
                break;
            case Command::CAST_SPELL: {
                Hand& hand = player->getHand();
                int spellIndex = hand.getSize();
                char ch;
                while (spellIndex >= hand.getSize()) {
                    ch = inputManager.getChar();
                    if (ch == 27) return false; // IF ESC
                    if (std::isdigit(ch)) {
                        spellIndex = ch - '0';
                    }
                }
                ISpell* spell = hand.getSpell(spellIndex);
                attackSystem->setActiveSpellIndex(spellIndex);
                attackSystem->setAttackType(AttackType::SPELL);
                targettingSystem.startCastSpell(player.get(), spell);
                break;
            }
            case Command::NONE:
            default:
                return false;
        }

        collisionSystem.tryMovePlayer(*field, dx, dy);
        return true;
    }

    bool isUpdateField() {
        return !targettingSystem.getIsActive();
    }

    void run() {
        //saveSystem.save(field.get(), player.get());
        while (running) {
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

            renderSystem.draw(); 

            if (!player->isAlive()) {
                gameOver();
                break;
            }

            if (!field->hasEnemies()) {
                gameWin();
                break;
            }

            Command cmd = inputManager.getCommand();
            bool success = proccessCommand(cmd);

            if (!success) continue;

            if (isUpdateField()) {
                aiSystem.updateEnemies(*field, collisionSystem);
                field->removeDeadEnemies();
            }
        }
    }

    void initLevel() {
        field->addObject(std::make_unique<Wall>(2, 3));
        field->addObject(std::make_unique<Wall>(2, 4));
        field->addObject(std::make_unique<Wall>(2, 5));

        field->addObject(std::make_unique<Enemy>(15, 10));
        field->addObject(std::make_unique<Enemy>(13, 1));

        field->addObject(std::make_unique<Tower>(18, 13));
        field->addObject(std::make_unique<DamageTower>(10, 5));
        field->addObject(std::make_unique<SlowCell>(4, 4));
    }

    void gameOver() {
        std::cout << "\033[2J\033[H";
        std::cout << "\033[31m";
        std::cout << "╔════════════════════════════╗\n";
        std::cout << "║         GAME OVER!         ║\n";
        std::cout << "╚════════════════════════════╝\n";
        std::cout << "\033[0m";
        
        char c;
        read(STDIN_FILENO, &c, 1);
    }

    void gameWin() {
        std::cout << "\033[2J\033[H";
        std::cout << "\033[32m";
        std::cout << "╔════════════════════════════╗\n";
        std::cout << "║          GAME WIN!         ║\n";
        std::cout << "╚════════════════════════════╝\n";
        std::cout << "\033[0m";
        
        char c;
        read(STDIN_FILENO, &c, 1);
    }

    ~Game() {
        restoreTerminal();
    }

    void showSpellChoice() {
        isChoosingSpell = true;
        spellChoices = SpellFactory::createThreeRandomSpells();
        
        renderSystem.clearScreen();
        std::cout << "\033[33m"; // YELLOW
        std::cout << "╔════════════════════════════╗\n";
        std::cout << "║      LEVEL UP!             ║\n";
        std::cout << "║  Choose a new spell:       ║\n";
        std::cout << "╚════════════════════════════╝\n";
        std::cout << "\033[0m\n";
        
        for (int i = 0; i < spellChoices.size(); i++) {
            std::cout << i << ". " << spellChoices[i]->getName() 
                      << " (Range: " << spellChoices[i]->getRange()
                      << ", Damage: " << spellChoices[i]->getDamage() << ")\n";
        }
        
        std::cout << "\nPress 0, 1, or 2 to choose\n";
    }

    bool processSpellChoice(char ch) {
        if (!std::isdigit(ch)) return false;
        
        int choice = ch - '0';
        if (choice < 0 || choice >= spellChoices.size()) return false;
        
        Hand& hand = player->getHand();
        if (!hand.isFull()) {
            hand.addSpell(std::move(spellChoices[choice]));
        }
        
        spellChoices.clear();
        isChoosingSpell = false;
        return true;
    }

private:
    void initTerminal() {
        tcgetattr(STDIN_FILENO, &oldSettings);
        struct termios newSettings = oldSettings;
        newSettings.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &newSettings);
    }

    void restoreTerminal() {
        renderSystem.clearScreen();
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
    }
};
