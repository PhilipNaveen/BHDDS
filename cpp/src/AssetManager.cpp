#include "AssetManager.h"
#include <iostream>

AssetManager::AssetManager(SDL_Renderer* renderer) : renderer(renderer) {}

AssetManager::~AssetManager() {
    for (auto& pair : textures) {
        SDL_DestroyTexture(pair.second);
    }
    textures.clear();
}

bool AssetManager::loadAllAssets() {
    // Substance assets
    loadTexture("assets/substances/whiskey.png", "whiskey");
    loadTexture("assets/substances/beer.png", "beer");
    loadTexture("assets/substances/vodka.png", "vodka");
    loadTexture("assets/substances/weed.png", "weed");
    loadTexture("assets/substances/salvia.png", "salvia");
    loadTexture("assets/substances/cocaine.png", "cocaine");
    
    // Substance bottles/containers for table
    loadTexture("assets/substances/whiskey_bottle.png", "whiskey_bottle");
    loadTexture("assets/substances/beer_bottle.png", "beer_bottle");
    loadTexture("assets/substances/vodka_bottle.png", "vodka_bottle");
    loadTexture("assets/substances/weed_baggie.png", "weed_baggie");
    loadTexture("assets/substances/salvia_leaves.png", "salvia_leaves");
    loadTexture("assets/substances/cocaine_baggie.png", "cocaine_baggie");
    
    // Vehicle assets
    loadTexture("assets/vehicles/bojack_car.png", "car_bojack");
    loadTexture("assets/vehicles/car.png", "car");
    loadTexture("assets/vehicles/blue_sedan.png", "car_blue");
    loadTexture("assets/vehicles/green_truck.png", "car_green");
    loadTexture("assets/vehicles/white_suv.png", "car_white");
    loadTexture("assets/vehicles/black_sports.png", "car_black");
    loadTexture("assets/vehicles/silver_sedan.png", "car_silver");
    
    // Character assets
    loadTexture("assets/characters/bojack.png", "bojack_face");
    
    // Obstacle assets
    loadTexture("assets/obstacles/obstacle_memory.png", "obstacle_memory");
    loadTexture("assets/obstacles/obstacle_paparazzi.png", "obstacle_paparazzi");
    loadTexture("assets/obstacles/obstacle_ghost.png", "obstacle_ghost");
    
    // Collectibles
    loadTexture("assets/collectibles/memory_good.png", "memory_good");
    loadTexture("assets/collectibles/memory_bad.png", "memory_bad");
    loadTexture("assets/collectibles/coin.png", "coin");
    
    // Background assets
    loadTexture("assets/backgrounds/road.png", "road");
    loadTexture("assets/backgrounds/lane_texture.png", "lane_texture");
    loadTexture("assets/backgrounds/water_background.png", "sky");
    loadTexture("assets/backgrounds/LivingRoom.png", "living_room");
    
    // Furniture/Environment
    loadTexture("assets/furniture/table.png", "table_substances");
    loadTexture("assets/furniture/table.png", "table_empty");
    
    // Crash scenes (only 3 exist, note capital C)
    loadTexture("assets/crash_scenes/Crash1.png", "crash1");
    loadTexture("assets/crash_scenes/Crash2.png", "crash2");
    loadTexture("assets/crash_scenes/Crash3.png", "crash3");
    
    return true; // In production, check if critical assets failed
}

bool AssetManager::loadTexture(const std::string& path, const std::string& name) {
    SDL_Surface* surface = IMG_Load(path.c_str());
    if (!surface) {
        std::cerr << "Failed to load image " << path << ": " << IMG_GetError() << std::endl;
        return false;
    }
    
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    
    if (!texture) {
        std::cerr << "Failed to create texture from " << path << ": " << SDL_GetError() << std::endl;
        return false;
    }
    
    textures[name] = texture;
    return true;
}

SDL_Texture* AssetManager::getTexture(const std::string& name) {
    auto it = textures.find(name);
    if (it != textures.end()) {
        return it->second;
    }
    return nullptr;
}
