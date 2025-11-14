#include "Game.h"
#include "Colors.h"

void  Game::showMainMenu() {
    renderSystem->clearScreen();
    showMainMenuScreen();
    handleMainMenuKb();
}

void Game::showMainMenuScreen() {
    std::cout << TermColors::MAGENTA;
    std::cout << "╔════════════════════════════════════╗\n";
    std::cout << "║            2D RPG GAME             ║\n";
    std::cout << "╚════════════════════════════════════╝\n";
    std::cout << "\033[0m";

    const char* asciiArt = R"(
               __
           _  |@@|
          / \ \--/ __
          ) O|----|  |   __
         / / \ }{ /\ )_ / _\
         )/  /\__/\ \__O (__
        |/  (--/\--)    \__/
        /   _)(  )(_
           `---''---`
        )";

    std::cout << asciiArt << '\n';
    std::cout << "1. New Game\n";

    if (saveSystem.saveExists()) {
        std::cout << "2. Load Game\n";
    }

    std::cout << "Q. Quit\n\n";
    std::cout << "Choose an option: ";
}

void Game::handleMainMenuKb() {
    char ch = inputManager.getChar();

    switch (ch) {
        case '1':
            initNewGame();
            break;
        case '2':
            if (saveSystem.saveExists()) {
                loadGame();
            }
            break;
        case 'q':
        case 'Q':
            state = GameState::QUIT;
            break;
        default:
            break;
    }
}

void Game::showUpgradeMenuScreen() {
    std::cout << TermColors::MAGENTA;
    std::cout << "╔════════════════════════════════════╗\n";
    std::cout << "║      UPGRADE YOUR CHARACTER        ║\n";
    std::cout << "╚════════════════════════════════════╝\n";
    std::cout << "\033[0m\n";

    std::cout << "Choose an upgrade:\n";
    std::cout << "1. Increase Max Health (+20)\n";
    std::cout << "2. Increase Melee Damage (+10)\n";
    std::cout << "3. Increase Ranged Damage (+15)\n";
    std::cout << "4. Increase Range (+1)\n";
    std::cout << "5. Upgrade Random Spell (if available)\n";
    std::cout << "\nYour choice: ";
}

bool Game::handleUpgradeMenuKb() {
    char ch = inputManager.getChar();

    switch (ch) {
        case '1':
            player->upgradeHealth(20);
            std::cout << "\n\033[32mHealth upgraded!\033[0m\n";
            return true;
        case '2':
            player->upgradeDamage(10);
            std::cout << "\n\033[32mMelee damage upgraded!\033[0m\n";
            return true;
        case '3':
            player->upgradeRangeDamage(15);
            std::cout << "\n\033[32mRanged damage upgraded!\033[0m\n";
            return true;
        case '4':
            player->upgradeRange(1);
            std::cout << "\n\033[32mRange upgraded!\033[0m\n";
            return true;
        case '5':
            upgradeRandomSpell();
            return true;
        default:
            std::cout << "\n\033[31mInvalid choice!\033[0m\n";
            sleep(1);
            return false;
    }

}

void Game::showUpgradeMenu() {
    renderSystem->clearScreen();
    showUpgradeMenuScreen();
    while (!handleUpgradeMenuKb()) {}
    sleep(1);
    initLevel();
    state = GameState::PLAYING;
}

void Game::showGameOverScreen() {
    std::cout << TermColors::RED;
    std::cout << "╔════════════════════════════════════╗\n";
    std::cout << "║          GAME OVER!                ║\n";
    std::cout << "╚════════════════════════════════════╝\n";
    std::cout << "\033[0m\n";
    std::cout << "You survived " << levelManager.getCurrentLevel() << " levels.\n";
    std::cout << "\n1. Restart\n";
    std::cout << "2. Main Menu\n";
    std::cout << "Q. Quit\n";
}

void Game::handleGameOverKb() {
    char ch = inputManager.getChar();

    switch (ch) {
        case '1':
            initNewGame();
            break;
        case '2':
            state = GameState::MAIN_MENU;
            break;
        case 'q':
        case 'Q':
            state = GameState::QUIT;
            running = false;
            break;
        default:
            state = GameState::MAIN_MENU;
            break;
    }
}

void Game::handleGameOver() {
    renderSystem->clearScreen();
    showGameOverScreen();
    handleGameOverKb();
}

void Game::handleGameWin() {
    renderSystem->clearScreen();
    showGameWinScreen();
    inputManager.getChar();
    state = GameState::MAIN_MENU;
}

void Game::showGameWinScreen() {
    std::cout << TermColors::GREEN;
    std::cout << "╔════════════════════════════════════╗\n";
    std::cout << "║       CONGRATULATIONS!             ║\n";
    std::cout << "║        YOU WIN!                    ║\n";
    std::cout << "╚════════════════════════════════════╝\n";
    std::cout << "\033[0m\n";

}

void Game::showError(const std::string& message) {
    renderSystem->clearScreen();
    showErrorScreen(message);
    inputManager.getChar();
}

void Game::showErrorScreen(const std::string message) {
    std::cout << TermColors::RED;
    std::cout << "╔════════════════════════════════════╗\n";
    std::cout << "║            ERROR!                  ║\n";
    std::cout << "╚════════════════════════════════════╝\n";
    std::cout << "\033[0m\n";
    std::cout << message << "\n\n";
    std::cout << "Press any key to continue...\n";
}

void Game::handleLevelComplete() {
    renderSystem->clearScreen();
    showLevelCompleteScreen();
    inputManager.getChar();

    levelManager.nextLevel();
    player->restoreHealth();
    player->removeHalfSpells();

    state = GameState::UPGRADE_MENU;
}

void Game::showLevelCompleteScreen() {
    std::cout << TermColors::GREEN;
    std::cout << "╔════════════════════════════════════╗\n";
    std::cout << "║      LEVEL COMPLETED!              ║\n";
    std::cout << "╚════════════════════════════════════╝\n";
    std::cout << "\033[0m\n";
    std::cout << "Level " << levelManager.getCurrentLevel() << " completed!\n";
    std::cout << "\nPress any key to continue...\n";

}

void Game::showSpellChoice() {
    isChoosingSpell = true;
    spellChoices = SpellFactory::createThreeRandomSpells();

    renderSystem->clearScreen();
    std::cout << TermColors::YELLOW;
    std::cout << "╔════════════════════════════════════╗\n";
    std::cout << "║          LEVEL UP!                 ║\n";
    std::cout << "║      Choose a new spell:           ║\n";
    std::cout << "╚════════════════════════════════════╝\n";
    std::cout << "\033[0m\n";

    for (size_t i = 0; i < spellChoices.size(); i++) {
        std::cout << i << ". " << spellChoices[i]->getName() 
            << " (Range: " << spellChoices[i]->getRange()
            << ", Damage: " << spellChoices[i]->getDamage() << ")\n";
    }

    std::cout << "\nPress 0, 1, or 2 to choose\n";
}

bool Game::processSpellChoice(char ch) {
    if (!std::isdigit(ch)) return false;

    int choice = ch - '0';
    if (choice < 0 || choice >= static_cast<int>(spellChoices.size())) return false;

    Hand& hand = player->getHand();
    if (!hand.isFull()) {
        hand.addSpell(std::move(spellChoices[choice]));
    }

    spellChoices.clear();
    isChoosingSpell = false;
    return true;
}

