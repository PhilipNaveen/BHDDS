#pragma once
#include "Game.h"
#include <SDL2/SDL.h>

class InputHandler {
public:
    InputHandler(Game* game);
    
    void handleEvent(const SDL_Event& event);
    
private:
    Game* game;
    
    void handleKeyDown(SDL_Keycode key);
    void handleDriveInput(SDL_Keycode key);
    void handleMouseClick(int x, int y);
    void handleMouseMotion(int x, int y);
    void selectSubstance(int index);
};
