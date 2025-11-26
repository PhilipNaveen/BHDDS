#pragma once
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <string>
#include <memory>
#include <vector>
#include <map>

class AssetManager;
class Renderer;
class InputHandler;

enum class GameState {
    TITLE,
    TABLE,
    DRIVE,
    CRASHED,
    BOJACK_FADE,
    AFTERMATH
};

enum class SubstanceType {
    NONE,
    WHISKEY,
    BEER,
    VODKA,
    WEED,
    SALVIA,
    COCAINE
};

struct Car {
    float x, y;
    int lane;
    float targetX;
    float speed;
};

struct GameObject {
    float x, y;
    int lane;
    std::string type;
    float rotation = 0.0f;
};

struct Score {
    int crashes = 0;
    int memories = 0;
    float distance = 0.0f;
    int coins = 0;
};

class Game {
public:
    Game();
    ~Game();
    
    bool initialize();
    void run();
    void cleanup();
    
    // Game loop
    void update(float deltaTime);
    void render();
    void handleEvents();
    
    // State management
    void startDrive();
    void crash();
    void endDrive();
    
    // Getters
    SDL_Renderer* getSDLRenderer() const { return sdlRenderer; }
    int getWidth() const { return SCREEN_WIDTH; }
    int getHeight() const { return SCREEN_HEIGHT; }
    GameState getState() const { return state; }
    SubstanceType getSelectedSubstance() const { return selectedSubstance; }
    float getLanePosition(int lane);
    
    // Public game data
    Car car;
    std::vector<GameObject> obstacles;
    std::vector<GameObject> memories;
    std::vector<GameObject> coins;
    std::vector<GameObject> oilSpills;
    Score score;
    int currentLanes = 3;
    std::vector<float> laneWidths;
    std::vector<float> laneVisibility;
    float roadOffset = 0.0f;
    Uint32 driveStartTime = 0;
    Uint32 crashStartTime = 0;
    Uint32 fadeStartTime = 0;
    Uint32 lastLaneChange = 0;
    Uint32 lastBlackoutTime = 0;
    bool inBlackout = false;
    std::string selectedCrashQuote;
    std::string selectedCrashImage;
    
    GameState state = GameState::TITLE;
    SubstanceType selectedSubstance = SubstanceType::NONE;
    int hoveredSubstance = -1;  // -1 = none, 0-5 = substance index
    float scale = 1.0f;  // Display scale factor
    SDL_Renderer* sdlRenderer = nullptr;
    std::unique_ptr<AssetManager> assetManager;
    
private:
    int SCREEN_WIDTH = 800;
    int SCREEN_HEIGHT = 600;
    const int FPS = 60;
    
    SDL_Window* window = nullptr;
    
    bool running = true;
    
    std::unique_ptr<Renderer> renderer;
    std::unique_ptr<InputHandler> inputHandler;
    
    int cycle = 1;
    
    // Helper functions
    void spawnObstacle();
    void spawnMemory();
    void spawnCoin();
    void spawnOilSpill();
    void updateGameObjects(float deltaTime);
    void checkCollisions();
    void applySubstanceEffects(float deltaTime);
    bool checkCollision(const GameObject& obj1, const GameObject& obj2);
    bool checkCollision(const Car& car, const GameObject& obj);
};
