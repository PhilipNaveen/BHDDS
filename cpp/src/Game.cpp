#include "Game.h"
#include "AssetManager.h"
#include "Renderer.h"
#include "InputHandler.h"
#include <iostream>
#include <cmath>
#include <random>

static std::random_device rd;
static std::mt19937 gen(rd());

Game::Game() {
    car = {400.0f, 500.0f, 1, 400.0f, 1.0f};
}

Game::~Game() {
    cleanup();
}

bool Game::initialize() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // Get display dimensions for fullscreen
    SDL_DisplayMode displayMode;
    if (SDL_GetCurrentDisplayMode(0, &displayMode) == 0) {
        SCREEN_WIDTH = displayMode.w;
        SCREEN_HEIGHT = displayMode.h;
        // Calculate scale factor (base resolution is 800x600)
        float scaleX = SCREEN_WIDTH / 800.0f;
        float scaleY = SCREEN_HEIGHT / 600.0f;
        scale = std::min(scaleX, scaleY);  // Use smaller scale to maintain aspect ratio
    }
    
    window = SDL_CreateWindow("BoJack: Spiraling Out",
                              SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED,
                              SCREEN_WIDTH, SCREEN_HEIGHT,
                              SDL_WINDOW_FULLSCREEN_DESKTOP);
    
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    sdlRenderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!sdlRenderer) {
        std::cerr << "Renderer creation failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    int imgFlags = IMG_INIT_PNG;
    if (!(IMG_Init(imgFlags) & imgFlags)) {
        std::cerr << "SDL_image initialization failed: " << IMG_GetError() << std::endl;
        return false;
    }
    
    // Initialize subsystems
    assetManager = std::make_unique<AssetManager>(sdlRenderer);
    if (!assetManager->loadAllAssets()) {
        std::cerr << "Failed to load assets" << std::endl;
        return false;
    }
    
    renderer = std::make_unique<Renderer>(this);
    inputHandler = std::make_unique<InputHandler>(this);
    
    // Initialize lane arrays
    laneWidths.resize(5, SCREEN_WIDTH / 3.0f);
    laneVisibility.resize(5, 1.0f);
    
    return true;
}

void Game::run() {
    const int frameDelay = 1000 / FPS;
    Uint32 frameStart;
    int frameTime;
    
    while (running) {
        frameStart = SDL_GetTicks();
        
        handleEvents();
        float deltaTime = frameTime / 1000.0f;
        update(deltaTime);
        render();
        
        frameTime = SDL_GetTicks() - frameStart;
        if (frameDelay > frameTime) {
            SDL_Delay(frameDelay - frameTime);
            frameTime = frameDelay;
        }
    }
}

void Game::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running = false;
        } else {
            inputHandler->handleEvent(event);
        }
    }
}

void Game::update(float deltaTime) {
    if (state == GameState::DRIVE) {
        updateGameObjects(deltaTime);
        applySubstanceEffects(deltaTime);
        checkCollisions();
        
        // Update road scrolling
        roadOffset += (2.0f + car.speed * 3.0f) * deltaTime * 60.0f;
        score.distance += car.speed * deltaTime * 60.0f;
        
    } else if (state == GameState::CRASHED) {
        Uint32 elapsed = SDL_GetTicks() - crashStartTime;
        if (elapsed > 3000) {  // 3 seconds for crash screen
            state = GameState::BOJACK_FADE;
            fadeStartTime = SDL_GetTicks();
        }
    } else if (state == GameState::BOJACK_FADE) {
        Uint32 elapsed = SDL_GetTicks() - fadeStartTime;
        if (elapsed > 3000) {  // 3 seconds for bojack fade (total 6 seconds)
            state = GameState::AFTERMATH;
        }
    }
}

void Game::updateGameObjects(float deltaTime) {
    // Spawn objects randomly
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    if (dis(gen) < 0.03) spawnObstacle();  // Reduced from 0.06
    if (dis(gen) < 0.005) spawnMemory();
    if (dis(gen) < 0.02) spawnCoin();  // Reduced from 0.03
    // Oil spills disabled - no asset available
    // if (selectedSubstance == SubstanceType::COCAINE && dis(gen) < 0.01) {
    //     spawnOilSpill();
    // }
    
    // Update car position
    float targetX = getLanePosition(car.lane);
    car.x += (targetX - car.x) * 0.15f;
    
    // Update obstacles
    for (auto it = obstacles.begin(); it != obstacles.end();) {
        it->y += (3.5f + car.speed * 2.0f) * deltaTime * 60.0f;  // Slower obstacles
        if (it->y > SCREEN_HEIGHT + 50) {
            it = obstacles.erase(it);
        } else {
            ++it;
        }
    }
    
    // Update memories
    for (auto it = memories.begin(); it != memories.end();) {
        it->y += (4.0f + car.speed * 2.0f) * deltaTime * 60.0f;
        if (it->y > SCREEN_HEIGHT + 20) {
            it = memories.erase(it);
        } else {
            ++it;
        }
    }
    
    // Update coins
    for (auto it = coins.begin(); it != coins.end();) {
        it->y += (4.0f + car.speed * 2.0f) * deltaTime * 60.0f;
        it->rotation += 0.2f * deltaTime * 60.0f;
        if (it->y > SCREEN_HEIGHT + 20) {
            it = coins.erase(it);
        } else {
            ++it;
        }
    }
    
    // Update oil spills
    for (auto it = oilSpills.begin(); it != oilSpills.end();) {
        it->y += (3.0f + car.speed * 2.0f) * deltaTime * 60.0f;
        if (it->y > SCREEN_HEIGHT + 30) {
            it = oilSpills.erase(it);
        } else {
            ++it;
        }
    }
}

void Game::spawnObstacle() {
    std::uniform_int_distribution<> laneDist(0, currentLanes - 1);
    int lane = laneDist(gen);
    
    const std::vector<std::string> types = {"obstacle_memory", "obstacle_paparazzi", "obstacle_ghost"};
    std::uniform_int_distribution<> typeDist(0, types.size() - 1);
    
    GameObject obj;
    obj.x = getLanePosition(lane);
    obj.y = -50;
    obj.lane = lane;
    obj.type = types[typeDist(gen)];
    
    obstacles.push_back(obj);
}

void Game::spawnMemory() {
    std::uniform_int_distribution<> laneDist(0, currentLanes - 1);
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    int lane = laneDist(gen);
    bool isGood = dis(gen) < 0.5;
    
    GameObject obj;
    obj.x = getLanePosition(lane);
    obj.y = -30;
    obj.lane = lane;
    obj.type = isGood ? "memory_good" : "memory_bad";
    
    memories.push_back(obj);
}

void Game::spawnCoin() {
    std::uniform_int_distribution<> laneDist(0, currentLanes - 1);
    std::uniform_real_distribution<> offsetDist(-50.0, 50.0);
    
    int lane = laneDist(gen);
    
    GameObject obj;
    obj.x = getLanePosition(lane) + offsetDist(gen);
    obj.y = -20;
    obj.lane = lane;
    obj.type = "coin";
    obj.rotation = 0;
    
    coins.push_back(obj);
}

void Game::spawnOilSpill() {
    std::uniform_int_distribution<> laneDist(0, currentLanes - 1);
    int lane = laneDist(gen);
    
    GameObject obj;
    obj.x = getLanePosition(lane);
    obj.y = -40;
    obj.lane = lane;
    obj.type = "oil";
    
    oilSpills.push_back(obj);
}

void Game::checkCollisions() {
    // Check obstacle collisions
    for (auto& obstacle : obstacles) {
        if (checkCollision(car, obstacle)) {
            crash();
            return;
        }
    }
    
    // Check memory collisions
    for (auto it = memories.begin(); it != memories.end();) {
        if (checkCollision(car, *it)) {
            score.memories += (it->type == "memory_good") ? 10 : -5;
            it = memories.erase(it);
        } else {
            ++it;
        }
    }
    
    // Check coin collisions
    for (auto it = coins.begin(); it != coins.end();) {
        if (checkCollision(car, *it)) {
            score.coins++;
            it = coins.erase(it);
        } else {
            ++it;
        }
    }
    
    // Check oil spill collisions
    for (auto it = oilSpills.begin(); it != oilSpills.end();) {
        if (checkCollision(car, *it)) {
            std::uniform_real_distribution<> dis(-100.0, 100.0);
            car.x += dis(gen);
            it = oilSpills.erase(it);
        } else {
            ++it;
        }
    }
}

bool Game::checkCollision(const GameObject& obj1, const GameObject& obj2) {
    return std::abs(obj1.x - obj2.x) < 25 && std::abs(obj1.y - obj2.y) < 25;
}

bool Game::checkCollision(const Car& car, const GameObject& obj) {
    return std::abs(car.x - obj.x) < 25 && std::abs(car.y - obj.y) < 25;  // Smaller hitbox
}

void Game::applySubstanceEffects(float deltaTime) {
    Uint32 elapsed = SDL_GetTicks() - driveStartTime;
    
    switch (selectedSubstance) {
        case SubstanceType::WHISKEY: {
            // Blur increases over time (handled by renderer with alpha)
            float drift = std::sin(elapsed / 1000.0f) * 20.0f;
            car.x += drift * 0.01f * deltaTime * 60.0f;
            
            // Blackout every 30 seconds for 5 seconds
            Uint32 currentTime = SDL_GetTicks();
            if (!inBlackout && (currentTime - lastBlackoutTime) > 30000) {
                inBlackout = true;
                lastBlackoutTime = currentTime;
            } else if (inBlackout && (currentTime - lastBlackoutTime) > 5000) {
                inBlackout = false;
                lastBlackoutTime = currentTime;
            }
            break;
        }
        
        case SubstanceType::BEER: {
            // Dynamic lane widths
            float baseWidth = SCREEN_WIDTH / (float)currentLanes;
            for (int i = 0; i < currentLanes; i++) {
                laneWidths[i] = baseWidth * (0.8f + 0.4f * std::sin(elapsed / 800.0f + i));
            }
            break;
        }
        
        case SubstanceType::VODKA: {
            // Random blackouts (handled in renderer)
            break;
        }
        
        case SubstanceType::WEED: {
            // Ghosting effect (handled in renderer)
            break;
        }
        
        case SubstanceType::SALVIA: {
            // Dynamic lane count
            float lanePhase = std::sin(elapsed / 3000.0f) * 1.5f + 3.5f;
            int targetLanes = (int)lanePhase;
            currentLanes = std::max(2, std::min(5, targetLanes));
            
            // Fade lanes
            for (int i = 0; i < 5; i++) {
                float targetVis = (i < currentLanes) ? 1.0f : 0.0f;
                laneVisibility[i] += (targetVis - laneVisibility[i]) * 0.02f;
            }
            
            // Keep car in valid lane
            if (car.lane >= currentLanes) {
                car.lane = currentLanes - 1;
            }
            break;
        }
        
        case SubstanceType::COCAINE: {
            // Jittery movement
            std::uniform_real_distribution<> dis(-2.0, 2.0);
            car.x += dis(gen) * deltaTime * 60.0f;
            break;
        }
        
        default:
            break;
    }
}

void Game::startDrive() {
    state = GameState::DRIVE;
    driveStartTime = SDL_GetTicks();
    
    // Reset game objects
    obstacles.clear();
    memories.clear();
    coins.clear();
    oilSpills.clear();
    
    // Reset car
    car.lane = 1;
    car.x = SCREEN_WIDTH / 2.0f;
    car.y = SCREEN_HEIGHT - 100.0f;
    
    // Reset blackout timer for whiskey
    lastBlackoutTime = SDL_GetTicks();
    inBlackout = false;
    
    // Setup lanes based on substance
    if (selectedSubstance == SubstanceType::VODKA) {
        currentLanes = 4;
    } else {
        currentLanes = 3;
    }
    
    float baseWidth = SCREEN_WIDTH / (float)currentLanes;
    for (int i = 0; i < 5; i++) {
        laneWidths[i] = baseWidth;
        laneVisibility[i] = (i < currentLanes) ? 1.0f : 0.0f;
    }
    
    roadOffset = 0.0f;
    lastLaneChange = 0;
}

void Game::crash() {
    state = GameState::CRASHED;
    crashStartTime = SDL_GetTicks();
    score.crashes++;
    
    // Select ONE random crash image to show during bojack_fade
    const std::vector<std::string> crashImages = {"crash1", "crash2", "crash3"};
    std::uniform_int_distribution<> imageDist(0, crashImages.size() - 1);
    selectedCrashImage = crashImages[imageDist(gen)];
    
    // Select random crash quote
    const std::vector<std::string> quotes = {
        "The bar closes at 2 a.m., but the morgue never does.",
        "A DUI is just the lucky version of vehicular homicide.",
        "You'll sober up. The family you hit never will.",
        "Cops can take your license. The crash will take everything else.",
        "You didn't 'make a mistake.' You played Russian roulette.",
        "Every drunk driver gets home safe — until they don't."
    };
    
    std::uniform_int_distribution<> dist(0, quotes.size() - 1);
    selectedCrashQuote = quotes[dist(gen)];
}

void Game::endDrive() {
    state = GameState::AFTERMATH;
}

float Game::getLanePosition(int lane) {
    float pos = 0;
    for (int i = 0; i < lane; i++) {
        pos += laneWidths[i];
    }
    return pos + laneWidths[lane] * 0.5f;
}

void Game::render() {
    SDL_SetRenderDrawColor(sdlRenderer, 0, 0, 0, 255);
    SDL_RenderClear(sdlRenderer);
    
    renderer->render();
    
    SDL_RenderPresent(sdlRenderer);
}

void Game::cleanup() {
    assetManager.reset();
    renderer.reset();
    inputHandler.reset();
    
    if (sdlRenderer) {
        SDL_DestroyRenderer(sdlRenderer);
        sdlRenderer = nullptr;
    }
    
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    
    IMG_Quit();
    SDL_Quit();
}
