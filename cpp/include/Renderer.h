#pragma once
#include "Game.h"
#include <SDL2/SDL.h>
#include <string>

class Renderer {
public:
    Renderer(Game* game);
    
    void render();
    
private:
    Game* game;
    
    // State rendering
    void renderTitle();
    void renderTable();
    void renderDrive();
    void renderCrashed();
    void renderBojackFade();
    void renderAftermath();
    
    // Drive screen helpers
    void renderRoad();
    void renderGameObject(const GameObject& obj);
    void renderHUD();
    void applySubstanceVisuals();
    
    // Primitive drawing
    void drawText(const std::string& text, int x, int y, int size, SDL_Color color, bool centered = false);
    void drawRect(int x, int y, int w, int h, SDL_Color color);
    void drawTexture(SDL_Texture* texture, int x, int y, int w, int h);
    void drawTextureRotated(SDL_Texture* texture, int x, int y, int w, int h, float angle);
};
