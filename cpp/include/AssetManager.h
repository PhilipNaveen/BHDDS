#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <string>
#include <map>
#include <memory>

class AssetManager {
public:
    AssetManager(SDL_Renderer* renderer);
    ~AssetManager();
    
    bool loadAllAssets();
    SDL_Texture* getTexture(const std::string& name);
    
private:
    SDL_Renderer* renderer;
    std::map<std::string, SDL_Texture*> textures;
    
    bool loadTexture(const std::string& name, const std::string& path);
};
