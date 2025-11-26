#include "Game.h"
#include <iostream>

int main(int argc, char* argv[]) {
    Game game;
    
    if (!game.initialize()) {
        std::cerr << "Failed to initialize game" << std::endl;
        return 1;
    }
    
    std::cout << "BoJack: Spiraling Out - C++ Edition" << std::endl;
    std::cout << "Starting game..." << std::endl;
    
    game.run();
    
    std::cout << "Game exited cleanly" << std::endl;
    return 0;
}
