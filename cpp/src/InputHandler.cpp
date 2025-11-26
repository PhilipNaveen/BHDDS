#include "InputHandler.h"
#include "Game.h"

InputHandler::InputHandler(Game* game) : game(game) {}

void InputHandler::handleEvent(const SDL_Event& event) {
    if (event.type == SDL_KEYDOWN) {
        handleKeyDown(event.key.keysym.sym);
    } else if (event.type == SDL_MOUSEBUTTONDOWN) {
        handleMouseClick(event.button.x, event.button.y);
    } else if (event.type == SDL_MOUSEMOTION) {
        handleMouseMotion(event.motion.x, event.motion.y);
    }
}

void InputHandler::handleKeyDown(SDL_Keycode key) {
    switch (game->state) {
        case GameState::TITLE:
            if (key == SDLK_RETURN || key == SDLK_SPACE) {
                game->state = GameState::TABLE;
            } else if (key == SDLK_ESCAPE) {
                SDL_Event quitEvent;
                quitEvent.type = SDL_QUIT;
                SDL_PushEvent(&quitEvent);
            }
            break;
            
        case GameState::TABLE:
            if (key == SDLK_ESCAPE) {
                game->state = GameState::TITLE;
            } else if (key >= SDLK_1 && key <= SDLK_6) {
                selectSubstance(key - SDLK_1);
                game->startDrive();
            }
            break;
            
        case GameState::DRIVE:
            handleDriveInput(key);
            break;
            
        case GameState::AFTERMATH:
            if (key == SDLK_RETURN || key == SDLK_SPACE) {
                game->state = GameState::TITLE;
                game->score = {0, 0, 0.0f, 0};
            }
            break;
            
        default:
            break;
    }
}

void InputHandler::handleDriveInput(SDL_Keycode key) {
    Uint32 currentTime = SDL_GetTicks();
    
    // Lane changes
    if ((key == SDLK_LEFT || key == SDLK_a) && game->car.lane > 0) {
        if (currentTime - game->lastLaneChange > 200) {
            game->car.lane--;
            game->lastLaneChange = currentTime;
        }
    } else if ((key == SDLK_RIGHT || key == SDLK_d) && game->car.lane < game->currentLanes - 1) {
        if (currentTime - game->lastLaneChange > 200) {
            game->car.lane++;
            game->lastLaneChange = currentTime;
        }
    }
    
    // Speed control
    if (key == SDLK_UP || key == SDLK_w) {
        game->car.speed = std::min(game->car.speed + 0.1f, 2.0f);
    } else if (key == SDLK_DOWN || key == SDLK_s) {
        game->car.speed = std::max(game->car.speed - 0.1f, 0.2f);
    }
    
    // Quit
    if (key == SDLK_ESCAPE) {
        game->endDrive();
    }
}

void InputHandler::handleMouseClick(int x, int y) {
    if (game->state == GameState::TABLE) {
        // Check substance bottle clicks - scaled and centered
        int w = game->getWidth();
        int h = game->getHeight();
        float s = game->scale;
        
        int bottleSize = 60 * s;
        int spacing = 90 * s;
        int startX = w / 2 - spacing * 1.5;
        int tableY = h / 2 - (200 * s) / 2 + 50 * s;
        int row1Y = tableY + 30 * s;
        int row2Y = tableY + 110 * s;
        
        const std::vector<std::tuple<int, int, int>> substances = {
            {startX, row1Y, 0},  // whiskey
            {startX + spacing, row1Y, 1},  // beer
            {startX + spacing * 2, row1Y, 2},  // vodka
            {startX, row2Y, 3},  // weed
            {startX + spacing, row2Y, 4},  // salvia
            {startX + spacing * 2, row2Y, 5}   // cocaine
        };
        
        for (const auto& [sx, sy, index] : substances) {
            int hitArea = 30 * s;
            if (x >= sx - hitArea && x <= sx + bottleSize + hitArea &&
                y >= sy - hitArea && y <= sy + bottleSize + hitArea) {
                selectSubstance(index);
                game->startDrive();
                return;
            }
        }
    } else if (game->state == GameState::AFTERMATH) {
        game->state = GameState::TITLE;
        game->score = {0, 0, 0.0f, 0};
    }
}

void InputHandler::handleMouseMotion(int x, int y) {
    if (game->state == GameState::TABLE) {
        // Check substance bottle hover - scaled and centered
        int w = game->getWidth();
        int h = game->getHeight();
        float s = game->scale;
        
        int bottleSize = 60 * s;
        int spacing = 90 * s;
        int startX = w / 2 - spacing * 1.5;
        int tableY = h / 2 - (200 * s) / 2 + 50 * s;
        int row1Y = tableY + 30 * s;
        int row2Y = tableY + 110 * s;
        
        const std::vector<std::tuple<int, int, int>> substances = {
            {startX, row1Y, 0},  // whiskey
            {startX + spacing, row1Y, 1},  // beer
            {startX + spacing * 2, row1Y, 2},  // vodka
            {startX, row2Y, 3},  // weed
            {startX + spacing, row2Y, 4},  // salvia
            {startX + spacing * 2, row2Y, 5}   // cocaine
        };
        
        game->hoveredSubstance = -1;
        for (const auto& [sx, sy, index] : substances) {
            int hitArea = 30 * s;
            if (x >= sx - hitArea && x <= sx + bottleSize + hitArea &&
                y >= sy - hitArea && y <= sy + bottleSize + hitArea) {
                game->hoveredSubstance = index;
                return;
            }
        }
    } else {
        game->hoveredSubstance = -1;
    }
}

void InputHandler::selectSubstance(int index) {
    switch (index) {
        case 0: game->selectedSubstance = SubstanceType::WHISKEY; break;
        case 1: game->selectedSubstance = SubstanceType::BEER; break;
        case 2: game->selectedSubstance = SubstanceType::VODKA; break;
        case 3: game->selectedSubstance = SubstanceType::WEED; break;
        case 4: game->selectedSubstance = SubstanceType::SALVIA; break;
        case 5: game->selectedSubstance = SubstanceType::COCAINE; break;
        default: game->selectedSubstance = SubstanceType::NONE; break;
    }
}
