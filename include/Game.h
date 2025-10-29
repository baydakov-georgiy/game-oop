#include <cctype>
#include <iostream>
#include <memory>
#include <termios.h>
#include <unistd.h>
#include "AISystem.h"
#include "CollisionSystem.h"
#include "Field.h"
#include "InputManager.h"
#include "Player.h"
#include "Enemy.h"
#include "SlowCell.h"
#include "StaticObject.h"
#include "AttackSystem.h"
#include "TargetingSystem.h"
#include "SpellFactory.h"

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

    // render
    int cellSizeX = 2;
    int cellSizeY = 1;

    // spells
    std::vector<std::unique_ptr<Spell>> spellChoices;
    bool isChoosingSpell = false;

    int step = 0;

public:
    Game(int fieldWidth = 20, int fieldHeigt = 15) 
        : field(std::make_unique<Field>(fieldWidth, fieldHeigt)),
          player(std::make_unique<Player>(1, 1)) {
        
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
                Spell* spell = hand.getSpell(spellIndex);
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
        while (running) {
            step++;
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

            draw(); 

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

    void draw() {
        clearScreen();
        drawGrid();
        drawObjects();
        drawPlayer();
        drawUI();
        drawCursor();
    }

    void moveCursor(int x, int y) {
        std::cout << "\033[" << y << ";" << x << "H";
    }

    void clearScreen() {
        std::cout << "\033[2J\033[H";
    }

    void drawUI() {
        int y = field->getHeight() + 1;
        Player* player = field->getPlayer();
        moveCursor(0, y);
        std::cout << "HP: " << player->getHealth() << " / " << player->getMaxHealth();
        std::cout << " | Level: " << player->getLevel();
        std::cout << " | XP: " << player->getXP() << "/" << player->getXPToNextLevel() << std::endl;
        if (player->getAttackMode() == AttackMode::CLOSE_COMBAT) {
            std::cout << "Damage: " << player->getDamage() << std::endl;
        } else {
            std::cout << "Range Damage: " << player->getRangeDamage() << std::endl;
        }


        std::cout << "Spells\n";
        Hand& hand = player->getHand();
        int spellIndex = 0;
        for (const auto& spell : hand.getSpells()) {
            std::cout << spellIndex << ". " << spell->getName() << std::endl;
            spellIndex++;
        }
    }

    void drawCursor() {
        if (!targettingSystem.getIsActive()) return;

        int cursorX = targettingSystem.getCursorX();
        int cursorY = targettingSystem.getCursorY();

        bool canUse = false;
        Player *p = targettingSystem.getActivePlayer();
        Spell* spell = targettingSystem.getActiveSpell();

        if (spell) {
            canUse = spell->isInRange(p->getX(), p->getY(), cursorX, cursorY);
        } else if (p) {
            canUse = player->isInAttackRange(cursorX, cursorY);
        }

        if (targettingSystem.getTargettingMode() == TargettingMode::AREA_ATTACK && spell) {
            int areaSize = spell->getAreaSize();

            for (int dy = 0; dy < areaSize; dy++) {
                for (int dx = 0; dx < areaSize; dx++) {
                    int x = cursorX + dx;
                    int y = cursorY + dy;

                    if (!field->isInBounds(x, y)) continue;

                    int cellX = cellSizeX * x + 1;
                    int cellY = cellSizeY * y + 1;

                    moveCursor(cellX, cellY);

                    if (canUse) {
                        std::cout << "\033[43m"; // YELLOW
                    } else {
                        std::cout << "\033[41m"; // RED
                    }

                    std::cout << "  ";
                    std::cout << "\033[0m";
                }
            }
        } else {
            int cellX = cellSizeX * cursorX + 1;
            int cellY = cellSizeY * cursorY + 1;

            moveCursor(cellX, cellY);

            if (canUse) {
                std::cout << "\033[32m"; // GREEN
            } else {
                std::cout << "\033[31m"; // RED
            }

            std::cout << "X";
            std::cout << "\033[0m";
        }
    
    std::cout << "\033[0m" << std::endl;

    }

    void drawGrid() {
        int width = field->getWidth();
        int height = field->getHeight();
        for (int j = 0; j < height; j++) {
            for (int i = 0; i < width; i++) {
                bool inRange = false;
                bool inTargetArea = targettingSystem.isInTargetArea(i, j);

                if (targettingSystem.getIsActive()) {
                    Player* p = targettingSystem.getActivePlayer();
                    Spell* spell = targettingSystem.getActiveSpell();

                    if (spell) {
                        inRange = spell->isInRange(p->getX(), p->getY(), i, j);
                    } else if (p) {
                        inRange = player->isInAttackRange(i, j);
                    }
                }

                if (inTargetArea) {
                    std::cout << "\033[41m";
                }

                else if (inRange) {
                    std::cout << "\033[44m";
                }

                std::cout << ".";
                std::cout << "\033[0m" << " ";
            }
            std::cout << '\n';
        }
        std::cout << "\033[0m";
    }

    void drawPlayer() {
        Player* player = field->getPlayer();
        if (!player) return;

        int screenX = cellSizeX*player->getX() + 1;
        int screenY = cellSizeY*player->getY() + 1;

        moveCursor(screenX, screenY);
        std::cout << player->getColor() << player->getSprite() << "\033[0m";
        std::cout << std::endl;
    }

    void drawObjects() {
        for (auto& object : field->getObjects()) {
            int screenX = cellSizeX*object->getX() + 1;
            int screenY = cellSizeY*object->getY() + 1;
            moveCursor(screenX, screenY);
            std::cout << object->getColor() << object->getSprite() << "\033[0m";
            std::cout << std::endl;
        }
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
        
        clearScreen();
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
        clearScreen();
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
    }
};
