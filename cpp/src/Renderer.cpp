#include "Renderer.h"
#include "AssetManager.h"
#include <SDL2/SDL_ttf.h>
#include <cmath>
#include <random>

static std::random_device rd;
static std::mt19937 gen(rd());
static TTF_Font* font = nullptr;

Renderer::Renderer(Game* game) : game(game) {
    // Initialize SDL_ttf and load a font
    if (TTF_Init() == -1) {
        SDL_Log("TTF_Init failed: %s", TTF_GetError());
    } else {
        // Try to load a system font
        const char* fontPaths[] = {
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/TTF/DejaVuSans.ttf",
            "/System/Library/Fonts/Helvetica.ttc",
            "C:\\Windows\\Fonts\\arial.ttf"
        };
        
        for (const char* path : fontPaths) {
            font = TTF_OpenFont(path, 24);
            if (font) {
                SDL_Log("Loaded font: %s", path);
                break;
            }
        }
        
        if (!font) {
            SDL_Log("Failed to load any font: %s", TTF_GetError());
        }
    }
}

void Renderer::render() {
    switch (game->state) {
        case GameState::TITLE:
            renderTitle();
            break;
        case GameState::TABLE:
            renderTable();
            break;
        case GameState::DRIVE:
            renderDrive();
            break;
        case GameState::CRASHED:
            renderCrashed();
            break;
        case GameState::BOJACK_FADE:
            renderBojackFade();
            break;
        case GameState::AFTERMATH:
            renderAftermath();
            break;
    }
}

void Renderer::renderTitle() {
    int w = game->getWidth();
    int h = game->getHeight();
    float s = game->scale;
    
    drawRect(0, 0, w, h, {20, 20, 40, 255});
    drawText("BoJack: Spiraling Out", w / 2, h * 0.25, 48 * s, {255, 255, 255, 255}, true);
    drawText("A game about bad choices", w / 2, h * 0.4, 24 * s, {180, 180, 180, 255}, true);
    drawText("Press ENTER to start", w / 2, h * 0.65, 32 * s, {255, 200, 100, 255}, true);
    drawText("Press ESC to quit", w / 2, h * 0.75, 20 * s, {150, 150, 150, 255}, true);
}

void Renderer::renderTable() {
    int w = game->getWidth();
    int h = game->getHeight();
    float s = game->scale;
    
    // Use LivingRoom background like JS version
    SDL_Texture* livingRoom = game->assetManager->getTexture("living_room");
    if (livingRoom) {
        drawTexture(livingRoom, 0, 0, w, h);
    } else {
        drawRect(0, 0, w, h, {42, 26, 26, 255});
    }
    
    // Centered table with scaling
    int tableW = 400 * s;
    int tableH = 200 * s;
    int tableX = (w - tableW) / 2;
    int tableY = h / 2 - tableH / 2 + 50 * s;
    
    SDL_Texture* table = game->assetManager->getTexture("table_substances");
    if (table) {
        drawTexture(table, tableX, tableY, tableW, tableH);
    }
    
    drawText("Choose Your Poison", w / 2, 50 * s, 36 * s, {255, 255, 255, 255}, true);
    
    // Substance bottles/containers on table - centered and scaled
    int bottleSize = 60 * s;
    int spacing = 90 * s;
    int startX = w / 2 - spacing * 1.5;
    int row1Y = tableY + 30 * s;
    int row2Y = tableY + 110 * s;
    
    const std::vector<std::tuple<std::string, std::string, int, int, int>> substances = {
        {"whiskey_bottle", "1: Whiskey", startX, row1Y, 0},
        {"beer_bottle", "2: Beer", startX + spacing, row1Y, 1},
        {"vodka_bottle", "3: Vodka", startX + spacing * 2, row1Y, 2},
        {"weed_baggie", "4: Weed", startX, row2Y, 3},
        {"salvia_leaves", "5: Salvia", startX + spacing, row2Y, 4},
        {"cocaine_baggie", "6: Cocaine", startX + spacing * 2, row2Y, 5}
    };
    
    for (const auto& [assetName, label, x, y, index] : substances) {
        // Draw hover highlight
        if (game->hoveredSubstance == index) {
            // Glowing border effect
            SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(game->sdlRenderer, 255, 215, 0, 180);  // Gold glow
            for (int i = 0; i < 4; i++) {
                SDL_Rect rect = {
                    (int)(x - (5 + i) * s),
                    (int)(y - (5 + i) * s),
                    (int)(bottleSize + (i * 2 * s)),
                    (int)(bottleSize + (i * 2 * s))
                };
                SDL_RenderDrawRect(game->sdlRenderer, &rect);
            }
            SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_NONE);
        }
        
        SDL_Texture* tex = game->assetManager->getTexture(assetName);
        if (tex) {
            drawTexture(tex, x, y, bottleSize, bottleSize);
        }
        
        // Draw label when hovering
        if (game->hoveredSubstance == index) {
            drawText(label.c_str(), x + bottleSize / 2, y + bottleSize + 10 * s, 14 * s, {255, 255, 255, 255}, true);
        }
    }
    
    drawText("ESC to return", w / 2, h - 50 * s, 18 * s, {150, 150, 150, 255}, true);
}

void Renderer::renderDrive() {
    int w = game->getWidth();
    int h = game->getHeight();
    
    // Sky/background
    SDL_Texture* sky = game->assetManager->getTexture("sky");
    if (sky) {
        drawTexture(sky, 0, 0, w, h);
    } else {
        drawRect(0, 0, w, h, {100, 150, 200, 255});
    }
    
    // Draw road FIRST
    renderRoad();
    
    // Draw game objects
    for (auto& obstacle : game->obstacles) {
        renderGameObject(obstacle);
    }
    
    for (auto& memory : game->memories) {
        renderGameObject(memory);
    }
    
    for (auto& coin : game->coins) {
        renderGameObject(coin);
    }
    
    for (auto& spill : game->oilSpills) {
        renderGameObject(spill);
    }
    
    // Draw player car
    SDL_Texture* carTex = game->assetManager->getTexture("car_bojack");
    if (carTex) {
        float s = game->scale;
        int carW = 50 * s;
        int carH = 80 * s;
        drawTexture(carTex, game->car.x - carW/2, game->car.y - carH/2, carW, carH);
    }
    
    // Apply substance visual effects LAST (on top of everything including car)
    applySubstanceVisuals();
    
    // Apply whiskey blackout effect if active
    if (game->selectedSubstance == SubstanceType::WHISKEY && game->inBlackout) {
        Uint32 elapsed = SDL_GetTicks() - game->lastBlackoutTime;
        float fadeProgress = 0.0f;
        
        if (elapsed < 1000) {
            // Fade in to black (0-1 second)
            fadeProgress = elapsed / 1000.0f;
        } else if (elapsed < 4000) {
            // Stay dark (1-4 seconds)
            fadeProgress = 1.0f;
        } else {
            // Fade out (4-5 seconds)
            fadeProgress = 1.0f - (elapsed - 4000) / 1000.0f;
        }
        
        // Dark overlay with alpha based on fade
        int alpha = (int)(fadeProgress * 180);  // Max 180 alpha for darkening effect
        drawRect(0, 0, w, h, {0, 0, 0, (Uint8)alpha});
    }
    
    // Draw HUD (should be on top of effects)
    renderHUD();
}

void Renderer::renderRoad() {
    int w = game->getWidth();
    int h = game->getHeight();
    
    // Road background - dark base (like JS: '#293647')
    drawRect(0, 0, w, h, {41, 54, 71, 255});
    
    SDL_Texture* laneTexture = game->assetManager->getTexture("lane_texture");
    
    if (laneTexture) {
        // Get texture dimensions
        int texW, texH;
        SDL_QueryTexture(laneTexture, nullptr, nullptr, &texW, &texH);
        
        // Scrolling offset
        float scrollOffset = fmod(game->roadOffset * 3.0f, (float)texH);
        
        // Road takes up 80% of screen width, centered
        float totalRoadWidth = w * 0.8f;
        float roadStartX = w * 0.1f;
        
        // Calculate lane positions and widths
        std::vector<std::pair<float, float>> lanePositions;
        
        if (game->selectedSubstance == SubstanceType::BEER) {
            // Dynamic lane widths (beer effect)
            float totalWidthMultiplier = 0;
            for (int i = 0; i < game->currentLanes; i++) {
                totalWidthMultiplier += game->laneWidths[i];
            }
            
            float currentX = roadStartX;
            for (int i = 0; i < game->currentLanes; i++) {
                float normalizedWidth = (game->laneWidths[i] / totalWidthMultiplier) * totalRoadWidth;
                lanePositions.push_back({currentX, normalizedWidth});
                currentX += normalizedWidth;
            }
        } else {
            // Normal equal lane widths
            float laneWidth = totalRoadWidth / game->currentLanes;
            for (int i = 0; i < game->currentLanes; i++) {
                lanePositions.push_back({roadStartX + i * laneWidth, laneWidth});
            }
        }
        
        // Draw each lane with scrolling texture
        for (int lane = 0; lane < game->currentLanes; lane++) {
            auto [laneX, laneWidth] = lanePositions[lane];
            
            // Salvia effect: fading lanes
            float alpha = (game->selectedSubstance == SubstanceType::SALVIA) 
                ? game->laneVisibility[lane] : 1.0f;
            
            SDL_SetTextureAlphaMod(laneTexture, (Uint8)(alpha * 255));
            
            // Draw texture tiles vertically to fill the lane with scrolling
            for (int y = -texH; y < h + texH; y += texH) {
                SDL_Rect srcRect = {0, 0, texW, texH};
                SDL_Rect dstRect = {(int)laneX, y - (int)scrollOffset, (int)laneWidth, texH};
                SDL_RenderCopy(game->sdlRenderer, laneTexture, &srcRect, &dstRect);
            }
            
            SDL_SetTextureAlphaMod(laneTexture, 255);
        }
    } else {
        // Fallback: simple gray road
        drawRect(w * 0.1f, 0, w * 0.8f, h, {51, 51, 51, 255});
        
        // Simple lane dividers
        float laneWidth = (w * 0.8f) / game->currentLanes;
        for (int i = 1; i < game->currentLanes; i++) {
            float xPos = w * 0.1f + i * laneWidth;
            for (int y = -20; y < h + 20; y += 40) {
                float offsetY = fmod(game->roadOffset, 40.0f);
                drawRect((int)xPos - 2, y - (int)offsetY, 4, 20, {255, 255, 255, 255});
            }
        }
    }
}

void Renderer::renderGameObject(const GameObject& obj) {
    SDL_Texture* tex = game->assetManager->getTexture(obj.type);
    if (!tex) return;
    
    float s = game->scale;
    int w = 40 * s, h = 40 * s;
    if (obj.type == "coin") {
        w = h = 20 * s;
        drawTextureRotated(tex, obj.x - w/2, obj.y - h/2, w, h, obj.rotation);
    } else {
        drawTexture(tex, obj.x - w/2, obj.y - h/2, w, h);
    }
}

void Renderer::renderHUD() {
    int w = game->getWidth();
    float s = game->scale;
    
    // Semi-transparent overlay
    drawRect(0, 0, w, 80 * s, {0, 0, 0, 150});
    
    // Stats
    drawText("Distance: " + std::to_string((int)game->score.distance), 20 * s, 20 * s, 18 * s, {255, 255, 255, 255});
    drawText("Crashes: " + std::to_string(game->score.crashes), 20 * s, 45 * s, 18 * s, {255, 100, 100, 255});
    drawText("Memories: " + std::to_string(game->score.memories), 200 * s, 20 * s, 18 * s, {100, 200, 255, 255});
    drawText("Coins: " + std::to_string(game->score.coins), 200 * s, 45 * s, 18 * s, {255, 215, 0, 255});
    
    drawText("ESC to quit", w - 150 * s, 35 * s, 16 * s, {200, 200, 200, 255});
}

void Renderer::renderCrashed() {
    int w = game->getWidth();
    int h = game->getHeight();
    
    Uint32 elapsed = SDL_GetTicks() - game->crashStartTime;
    
    // Red crash screen with WASTED text (fades after 2 seconds)
    float crashAlpha = std::max(0.0f, 1.0f - (elapsed - 2000) / 1000.0f);
    drawRect(0, 0, w, h, {102, 0, 0, (Uint8)(crashAlpha * 255)});
    
    // Crash text with fade
    if (crashAlpha > 0) {
        Uint8 textAlpha = (Uint8)(crashAlpha * 255);
        drawText("WASTED", w / 2, h / 2 - 30, 48, {255, 0, 0, textAlpha}, true);
        drawText("A bender's end starts when you go full send", w / 2, h / 2 + 20, 20, {255, 255, 255, textAlpha}, true);
    }
}

void Renderer::renderBojackFade() {
    int w = game->getWidth();
    int h = game->getHeight();
    
    // Black background
    drawRect(0, 0, w, h, {0, 0, 0, 255});
    
    // Show ONE crash image for the entire duration (already selected in Game::crash())
    SDL_Texture* crashScene = game->assetManager->getTexture(game->selectedCrashImage);
    if (crashScene) {
        // Stretch to fill entire screen like JS version
        drawTexture(crashScene, 0, 0, w, h);
    }
    
    // Display the crash quote in a dark overlay at bottom
    if (!game->selectedCrashQuote.empty()) {
        drawRect(0, h - 150, w, 150, {0, 0, 0, 200});
        drawText(game->selectedCrashQuote, w / 2, h - 75, 20, {255, 255, 255, 255}, true);
    }
}

void Renderer::renderAftermath() {
    int w = game->getWidth();
    int h = game->getHeight();
    
    drawRect(0, 0, w, h, {20, 10, 10, 255});
    
    drawText("The Aftermath", w / 2, 100, 42, {255, 255, 255, 255}, true);
    
    int y = 200;
    drawText("Distance Traveled: " + std::to_string((int)game->score.distance), w / 2, y, 24, {200, 200, 200, 255}, true);
    y += 50;
    drawText("Total Crashes: " + std::to_string(game->score.crashes), w / 2, y, 24, {255, 100, 100, 255}, true);
    y += 50;
    drawText("Memories Collected: " + std::to_string(game->score.memories), w / 2, y, 24, {100, 200, 255, 255}, true);
    y += 50;
    drawText("Coins Collected: " + std::to_string(game->score.coins), w / 2, y, 24, {255, 215, 0, 255}, true);
    
    drawText("Press ENTER to return to title", w / 2, 500, 20, {150, 150, 150, 255}, true);
}

void Renderer::applySubstanceVisuals() {
    Uint32 elapsed = SDL_GetTicks() - game->driveStartTime;
    int w = game->getWidth();
    int h = game->getHeight();
    
    switch (game->selectedSubstance) {
        case SubstanceType::WHISKEY: {
            // CSS: blur(1px) sepia(30%) saturate(150%)
            // Dusty, hazy Wild West sepia look with heavy grain
            float intensity = std::min(elapsed / 2000.0f, 0.5f);
            
            // Deep orange/brown desert dust overlay
            drawRect(0, 0, w, h, {180, 100, 30, 90}); // Desert orange haze
            
            // Additional brown sepia layer
            drawRect(0, 0, w, h, {139, 69, 19, 70}); // Brown sepia
            
            // Dark vignette edges for dusty haze effect
            drawRect(0, 0, w, h, {60, 40, 20, (Uint8)(intensity * 100)});
            
            // Film grain effect - random noise dots
            SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_BLEND);
            std::uniform_int_distribution<> noiseDist(0, 255);
            for (int i = 0; i < 200; i++) {
                int x = noiseDist(gen) % w;
                int y = noiseDist(gen) % h;
                int brightness = 180 + (noiseDist(gen) % 75);
                SDL_SetRenderDrawColor(game->sdlRenderer, brightness, brightness - 30, brightness - 60, 100);
                SDL_RenderDrawPoint(game->sdlRenderer, x, y);
            }
            SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_NONE);
            break;
        }
        
        case SubstanceType::BEER: {
            // CSS: blur(0.5px) sepia(15%) saturate(120%) brightness(85%) hue-rotate(25deg)
            // Yellow-brown hazy overlay (beer goggles)
            drawRect(0, 0, w, h, {210, 180, 50, 65}); // Hazy yellow-brown
            
            // Darken slightly for brightness(85%)
            drawRect(0, 0, w, h, {0, 0, 0, 40});
            break;
        }
        
        case SubstanceType::VODKA: {
            // CSS: blur(0.8px) contrast(130%) brightness(115%) saturate(80%) sepia(5%)
            // Random blackouts + washed out look
            std::uniform_real_distribution<> dis(0.0, 1.0);
            if (dis(gen) < 0.005) {
                drawRect(0, 0, w, h, {0, 0, 0, 255});
            }
            // Desaturated, high contrast look
            drawRect(0, 0, w, h, {220, 220, 220, 35}); // Washed out white
            break;
        }
        
        case SubstanceType::WEED: {
            // CSS: blur(0.7px) hue-rotate(75deg) saturate(140%) sepia(20%) contrast(110%)
            // Strong green hue with waves
            drawRect(0, 0, w, h, {50, 200, 80, 80}); // Saturated green tint
            
            // Wavy distortion lines
            SDL_SetRenderDrawColor(game->sdlRenderer, 0, 255, 0, 70);
            SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_BLEND);
            for (int i = 0; i < 5; i++) {
                int y = (h / 5) * i;
                float offset = std::sin(elapsed / 500.0f + i) * 20;
                SDL_RenderDrawLine(game->sdlRenderer, 0, y + offset, w, y + offset);
            }
            SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_NONE);
            break;
        }
        
        case SubstanceType::SALVIA: {
            // CSS: blur(1.2px) hue-rotate(270deg) saturate(180%) contrast(140%) sepia(25%)
            // INTENSE psychedelic rotating rainbow gradient
            float hue = (elapsed / 50.0f); // Faster rotation
            
            // Multiple layered color waves
            int r1 = (int)(127 + 127 * std::sin(hue * 0.15f));
            int g1 = (int)(127 + 127 * std::sin(hue * 0.15f + 2.094f)); // 2π/3
            int b1 = (int)(127 + 127 * std::sin(hue * 0.15f + 4.189f)); // 4π/3
            drawRect(0, 0, w, h, {(Uint8)r1, (Uint8)g1, (Uint8)b1, 100});
            
            // Second layer with different phase
            int r2 = (int)(127 + 127 * std::cos(hue * 0.1f));
            int g2 = (int)(127 + 127 * std::cos(hue * 0.1f + 2.094f));
            int b2 = (int)(127 + 127 * std::cos(hue * 0.1f + 4.189f));
            drawRect(0, 0, w, h, {(Uint8)r2, (Uint8)g2, (Uint8)b2, 70});
            
            // Radial gradient effect
            for (int radius = 0; radius < 5; radius++) {
                int r = (int)(127 + 127 * std::sin(hue * 0.2f + radius));
                int g = (int)(127 + 127 * std::sin(hue * 0.2f + radius + 2.094f));
                int b = (int)(127 + 127 * std::sin(hue * 0.2f + radius + 4.189f));
                drawRect(w/4 + radius * 40, h/4, w/2 - radius * 80, h/2, {(Uint8)r, (Uint8)g, (Uint8)b, 30});
            }
            break;
        }
        
        case SubstanceType::COCAINE: {
            // CSS: blur(0.4px) contrast(160%) brightness(130%) saturate(90%) sepia(8%)
            // High contrast bright white flash effect
            drawRect(0, 0, w, h, {255, 255, 255, 50}); // Bright overexposed
            
            // Screen shake jitter (visual offset lines)
            std::uniform_int_distribution<> jitter(-2, 2);
            int offsetX = jitter(gen);
            int offsetY = jitter(gen);
            if (offsetX != 0 || offsetY != 0) {
                SDL_SetRenderDrawColor(game->sdlRenderer, 255, 255, 255, 100);
                SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_BLEND);
                SDL_RenderDrawLine(game->sdlRenderer, offsetX, offsetY, w + offsetX, offsetY);
                SDL_RenderDrawLine(game->sdlRenderer, offsetX, h/2 + offsetY, w + offsetX, h/2 + offsetY);
                SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_NONE);
            }
            break;
        }
        
        default:
            break;
    }
}

// Utility drawing functions
void Renderer::drawRect(int x, int y, int w, int h, SDL_Color color) {
    SDL_SetRenderDrawColor(game->sdlRenderer, color.r, color.g, color.b, color.a);
    SDL_Rect rect = {x, y, w, h};
    if (color.a < 255) {
        SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_BLEND);
    }
    SDL_RenderFillRect(game->sdlRenderer, &rect);
    SDL_SetRenderDrawBlendMode(game->sdlRenderer, SDL_BLENDMODE_NONE);
}

void Renderer::drawTexture(SDL_Texture* texture, int x, int y, int w, int h) {
    if (!texture) return;
    SDL_Rect destRect = {x, y, w, h};
    SDL_RenderCopy(game->sdlRenderer, texture, nullptr, &destRect);
}

void Renderer::drawTextureRotated(SDL_Texture* texture, int x, int y, int w, int h, float angle) {
    if (!texture) return;
    SDL_Rect destRect = {x, y, w, h};
    SDL_RenderCopyEx(game->sdlRenderer, texture, nullptr, &destRect, angle, nullptr, SDL_FLIP_NONE);
}

void Renderer::drawText(const std::string& text, int x, int y, int size, SDL_Color color, bool centered) {
    if (!font || text.empty()) return;
    
    // Render text to surface
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), color);
    if (!surface) {
        return;
    }
    
    // Create texture from surface
    SDL_Texture* texture = SDL_CreateTextureFromSurface(game->sdlRenderer, surface);
    if (!texture) {
        SDL_FreeSurface(surface);
        return;
    }
    
    // Get text dimensions
    int w = surface->w;
    int h = surface->h;
    SDL_FreeSurface(surface);
    
    // Adjust position if centered
    if (centered) {
        x -= w / 2;
    }
    
    // Render the text texture
    SDL_Rect destRect = {x, y, w, h};
    SDL_RenderCopy(game->sdlRenderer, texture, nullptr, &destRect);
    
    SDL_DestroyTexture(texture);
}
