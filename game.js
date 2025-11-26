// BoJack: Spiraling Out - Game Logic
class Game {
    constructor() {
        this.canvas = document.getElementById('gameCanvas');
        this.ctx = this.canvas.getContext('2d');
        this.width = this.canvas.width;
        this.height = this.canvas.height;
        
        // Game state - START AT TITLE TO WAIT FOR ASSETS
        this.state = 'title'; // title, table, drive, crashed, bojack_fade, aftermath
        this.selectedSubstance = null;
        this.cycle = 1;
        this.score = { crashes: 0, memories: 0, distance: 0, coins: 0 };
        
        // Crash sequence timing
        this.crashStartTime = 0;
        this.fadeStartTime = 0;
        
        // Assets
        this.assets = {};
        this.assetsLoaded = false; // Enable asset loading again
        this.loadAssets();
        
        // Game objects
        this.substances = this.initSubstances();
        this.car = { 
            x: this.width / 2, 
            y: this.height - 100, 
            lane: 1, 
            targetX: this.width / 2,
            speed: 0 
        };
        this.obstacles = [];
        this.memories = [];
        this.coins = [];
        this.oilSpills = []; // For cocaine
        this.roadOffset = 0;
        
        // Lane system
        this.currentLanes = 3;
        this.laneWidths = []; // For beer effect
        this.laneVisibility = []; // For salvia effect
        this.lastLaneChange = 0; // For whiskey sensitivity
        
        // Substance effects
        this.effects = {
            whiskey: { blur: 0, drift: 0, speed: 0.7, slippery: true },
            beer: { repetitive: true, speed: 0.8, laneWarp: 0 },
            vodka: { blackouts: [], speed: 2.1, lanes: 4 }, // 3x normal speed
            weed: { warp: 0, speed: 0.6, ghosting: false },
            salvia: { psychedelic: 0, speed: 0.9, dynamicLanes: true, minLanes: 2, maxLanes: 5 },
            cocaine: { jitter: 0, speed: 1.5, hallucinations: [], lanes: 2, oilSpills: true }
        };
        
        // Game timing
        this.lastTime = 0;
        this.driveStartTime = 0;
        this.driveDuration = 30000; // 30 seconds
        
        this.setupEventListeners();
        
        // Don't hide title screen until assets are loaded
        
        this.gameLoop();
    }
    
    loadAssets() {
        const assetList = {
            // Substances
            'whiskey': 'substances/whiskey.png',
            'beer': 'substances/beer.png',
            'vodka': 'substances/vodka.png',
            'weed': 'substances/weed.png',
            'salvia': 'substances/salvia.png',
            'cocaine': 'substances/cocaine.png',
            'whiskey_bottle': 'substances/whiskey_bottle.png',
            'beer_bottle': 'substances/beer_bottle.png',
            'vodka_bottle': 'substances/vodka_bottle.png',
            'weed_baggie': 'substances/weed_baggie.png',
            'salvia_leaves': 'substances/salvia_leaves.png',
            'cocaine_baggie': 'substances/cocaine_baggie.png',
            
            // Vehicles
            'car': 'vehicles/car.png',
            'bojack_car': 'vehicles/bojack_car.png',
            'blue_sedan': 'vehicles/blue_sedan.png',
            'white_suv': 'vehicles/white_suv.png',
            'black_sports': 'vehicles/black_sports.png',
            'silver_sedan': 'vehicles/silver_sedan.png',
            'green_truck': 'vehicles/green_truck.png',
            
            // Characters
            'bojack': 'characters/bojack.png',
            
            // Obstacles
            'obstacle_memory': 'obstacles/obstacle_memory.png',
            'obstacle_paparazzi': 'obstacles/obstacle_paparazzi.png',
            'obstacle_ghost': 'obstacles/obstacle_ghost.png',
            
            // Collectibles
            'coin': 'collectibles/coin.png',
            'memory_good': 'collectibles/memory_good.png',
            'memory_bad': 'collectibles/memory_bad.png',
            
            // Backgrounds
            'road': 'backgrounds/road.png',
            'lane_texture': 'backgrounds/lane_texture.png',
            'water_background': 'backgrounds/water_background.png',
            'LivingRoom': 'backgrounds/LivingRoom.png',
            
            // Furniture
            'table': 'furniture/table.png',
            'couch': 'furniture/couch.png',
            'tv': 'furniture/tv.png',
            'lamp': 'furniture/lamp.png',
            'bookshelf': 'furniture/bookshelf.png',
            'empty_bottle': 'furniture/empty_bottle.png',
            'picture_frame': 'furniture/picture_frame.png',
            
            // Environment
            'building_small': 'environment/building_small.png',
            'building_tall': 'environment/building_tall.png',
            'tree_oak': 'environment/tree_oak.png',
            'tree_pine': 'environment/tree_pine.png',
            'bridge_support': 'environment/bridge_support.png',
            
            // Crash Scenes
            'Crash1': 'crash_scenes/Crash1.png',
            'Crash2': 'crash_scenes/Crash2.png',
            'Crash3': 'crash_scenes/Crash3.png'
        };
        
        const assetNames = Object.keys(assetList);
        let loadedCount = 0;
        assetNames.forEach(name => {
            const img = new Image();
            img.onload = () => {
                loadedCount++;
                console.log(`Loaded asset: ${name} (${loadedCount}/${assetNames.length})`);
                if (name === 'lane_texture') {
                    console.log(`Lane texture dimensions: ${img.width}x${img.height}`);
                }
                if (loadedCount === assetNames.length) {
                    this.assetsLoaded = true;
                    console.log('All assets loaded!');
                    // Now hide title screen and go to table
                    document.getElementById('title-screen').classList.remove('active');
                    this.state = 'table';
                }
            };
            img.onerror = () => {
                console.error(`Failed to load asset: ${name} from ${assetList[name]}`);
                loadedCount++;
                if (loadedCount === assetNames.length) {
                    this.assetsLoaded = true;
                    console.log('Asset loading completed (some may have failed)');
                    // Go to table even if some assets failed
                    document.getElementById('title-screen').classList.remove('active');
                    this.state = 'table';
                }
            };
            img.src = `assets/${assetList[name]}`;
            this.assets[name] = img;
        });
    }
    
    initSubstances() {
        // Position substances well within table bounds and with good spacing
        // Table is at (200, 250) with size 400x200, so table area is (200-600, 250-450)
        // Leave more margin from table edges
        return {
            whiskey: { 
                x: 230, y: 290, available: true, 
                dialogue: "Another night, another bottle. What's the worst that could happen?",
                name: "Whiskey"
            },
            beer: { 
                x: 330, y: 290, available: true,
                dialogue: "Beer. The thinking man's drink. Or the not-thinking man's drink.",
                name: "Beer"
            },
            vodka: { 
                x: 430, y: 290, available: true,
                dialogue: "Vodka. Clear, clean, and it makes everything else disappear too.",
                name: "Vodka"
            },
            weed: { 
                x: 530, y: 290, available: true,
                dialogue: "Maybe tonight I'll see the world differently. Or at least care less.",
                name: "Weed"
            },
            salvia: { 
                x: 280, y: 370, available: true,
                dialogue: "Why not? Reality is overrated anyway.",
                name: "Salvia"
            },
            cocaine: { 
                x: 430, y: 370, available: true,
                dialogue: "Fast times, fast cars, fast regrets.",
                name: "Cocaine"
            }
        };
    }
    
    setupEventListeners() {
        this.canvas.addEventListener('click', (e) => this.handleClick(e));
        this.canvas.addEventListener('mousemove', (e) => this.handleMouseMove(e));
        document.addEventListener('keydown', (e) => this.handleKeyDown(e));
        
        // Title screen click
        document.getElementById('title-screen').addEventListener('click', () => {
            if (this.state === 'title' && this.assetsLoaded) {
                this.state = 'table';
                document.getElementById('title-screen').classList.remove('active');
            }
        });
    }
    
    handleMouseMove(e) {
        if (this.state !== 'table') return;
        
        const rect = this.canvas.getBoundingClientRect();
        const scaleX = this.canvas.width / rect.width;
        const scaleY = this.canvas.height / rect.height;
        const x = (e.clientX - rect.left) * scaleX;
        const y = (e.clientY - rect.top) * scaleY;
        
        // Reset all hover states and check for hover
        let anyHovered = false;
        for (const [key, substance] of Object.entries(this.substances)) {
            if (substance.available) {
                const hovering = x >= substance.x - 20 && x <= substance.x + 60 &&
                               y >= substance.y - 20 && y <= substance.y + 80;
                substance.hovered = hovering;
                
                if (hovering) {
                    anyHovered = true;
                    console.log(`DEBUG: Hovering over ${key}`);
                }
            } else {
                substance.hovered = false;
            }
        }
        
        // Set cursor based on whether any substance is hovered
        this.canvas.style.cursor = anyHovered ? 'pointer' : 'default';
    }
    
    handleClick(e) {
        const rect = this.canvas.getBoundingClientRect();
        const scaleX = this.canvas.width / rect.width;
        const scaleY = this.canvas.height / rect.height;
        const x = (e.clientX - rect.left) * scaleX;
        const y = (e.clientY - rect.top) * scaleY;
        
        console.log(`Click at (${x}, ${y}) - Game state: ${this.state} - Assets loaded: ${this.assetsLoaded}`);
        
        if (this.state === 'table') {
            console.log('In table state, checking substances...');
            console.log('Available substances:', Object.keys(this.substances));
            
            // Check substance clicks with very generous hit area
            for (const [key, substance] of Object.entries(this.substances)) {
                console.log(`Checking ${key}: available=${substance.available}, x=${substance.x}, y=${substance.y}`);
                console.log(`Click bounds: x=${x} (${substance.x - 30}-${substance.x + 70}), y=${y} (${substance.y - 30}-${substance.y + 90})`);
                
                if (substance.available && 
                    x >= substance.x - 30 && x <= substance.x + 70 &&
                    y >= substance.y - 30 && y <= substance.y + 90) {
                    console.log(`HIT! Selected substance: ${key}`);
                    this.selectSubstance(key);
                    return; // Exit early
                }
            }
            console.log('No substance hit detected - trying anywhere on table area...');
            
            // DEBUG: Check if clicking anywhere on the table area
            if (x >= 200 && x <= 600 && y >= 250 && y <= 450) {
                console.log('Click is within table area but no substance hit');
            } else {
                console.log('Click is outside table area');
            }
        } else if (this.state === 'aftermath') {
            // Return to table
            this.returnToTable();
        }
    }
    
    handleKeyDown(e) {
        if (this.state === 'drive') {
            switch (e.code) {
                case 'ArrowLeft':
                case 'KeyA':
                    this.moveCar(-1);
                    break;
                case 'ArrowRight':
                case 'KeyD':
                    this.moveCar(1);
                    break;
            }
        }
    }
    
    selectSubstance(substance) {
        console.log(`selectSubstance called with: ${substance}`);
        this.selectedSubstance = substance;
        console.log(`Selected substance set to: ${this.selectedSubstance}`);
        
        // For now, skip dialogue and go straight to drive for testing
        console.log('Starting drive immediately...');
        this.startDrive();
        
        // Original dialogue version (commented out for debugging)
        // this.showDialogue(this.substances[substance].dialogue, () => {
        //     this.startDrive();
        // });
    }
    
    startDrive() {
        console.log('startDrive called');
        console.log('Selected substance:', this.selectedSubstance);
        
        this.state = 'drive';
        this.driveStartTime = Date.now();
        
        // Set lane count based on substance
        this.setupSubstanceLanes();
        
        this.car = { 
            x: this.width / 2, 
            y: this.height - 100, 
            lane: Math.floor(this.currentLanes / 2), // Start in middle lane
            targetX: this.width / 2,
            speed: this.effects[this.selectedSubstance].speed 
        };
        this.obstacles = [];
        this.memories = [];
        this.coins = [];
        this.oilSpills = [];
        this.roadOffset = 0;
        this.score = { crashes: 0, memories: 0, distance: 0, coins: 0 };
        this.lastLaneChange = 0;
        
        console.log('Game state changed to:', this.state);
        console.log('Car speed set to:', this.car.speed);
        console.log('Lane count:', this.currentLanes);
        
        // Apply visual filter
        this.canvas.className = `filter-${this.selectedSubstance}`;
        console.log('Applied CSS filter:', this.canvas.className);
    }
    
    setupSubstanceLanes() {
        const effect = this.effects[this.selectedSubstance];
        
        if (effect.lanes) {
            this.currentLanes = effect.lanes;
        } else if (effect.dynamicLanes) {
            this.currentLanes = 3; // Start with 3 for salvia
        } else {
            this.currentLanes = 3; // Default
        }
        
        // Initialize lane systems
        this.laneWidths = [];
        this.laneVisibility = [];
        for (let i = 0; i < 5; i++) { // Max possible lanes
            this.laneWidths[i] = 1.0;
            this.laneVisibility[i] = i < this.currentLanes ? 1.0 : 0.0;
        }
    }
    
    moveCar(direction) {
        const currentTime = Date.now();
        const effect = this.effects[this.selectedSubstance];
        
        // Whiskey: slippery, sensitive controls
        if (this.selectedSubstance === 'whiskey') {
            // Prevent rapid lane changes (slippery)
            if (currentTime - this.lastLaneChange < 300) return;
            
            // More sensitive - sometimes move 2 lanes
            if (Math.random() < 0.3) {
                direction *= 2;
            }
        }
        
        // Vodka: slower lane changes due to high speed
        if (this.selectedSubstance === 'vodka') {
            if (currentTime - this.lastLaneChange < 500) return;
        }
        
        const newLane = Math.max(0, Math.min(this.currentLanes - 1, this.car.lane + direction));
        if (newLane !== this.car.lane) {
            this.car.lane = newLane;
            this.car.targetX = this.getLanePosition(newLane);
            this.lastLaneChange = currentTime;
        }
    }
    
    getLanePosition(lane) {
        // Use dynamic lane positions if available (for beer effect)
        if (this.lanePositions && this.lanePositions[lane]) {
            return this.lanePositions[lane].x + this.lanePositions[lane].width / 2;
        }
        
        // Fallback to normal calculation
        const totalRoadWidth = this.width * 0.8;
        const roadStartX = this.width * 0.1;
        const laneWidth = totalRoadWidth / this.currentLanes;
        return roadStartX + laneWidth * lane + laneWidth / 2;
    }
    
    renderEnvironment() {
        // Choose environment based on substance or cycle
        const environmentType = this.getEnvironmentType();
        
        // Left side environment
        this.renderEnvironmentSide('left', environmentType);
        
        // Right side environment  
        this.renderEnvironmentSide('right', environmentType);
    }
    
    getEnvironmentType() {
        // Different environments for different substances/moods
        if (this.selectedSubstance === 'cocaine' || this.selectedSubstance === 'vodka') {
            return 'city'; // Urban, high-intensity substances
        } else if (this.selectedSubstance === 'weed' || this.selectedSubstance === 'salvia') {
            return 'forest'; // Natural, psychedelic substances
        } else if (this.selectedSubstance === 'whiskey' || this.selectedSubstance === 'beer') {
            return 'bridge'; // Darker, more contemplative substances
        }
        return 'city'; // Default
    }
    
    renderLivingRoom() {
        // Couch in background (left side)
        if (this.assets.couch && this.assets.couch.complete) {
            this.ctx.drawImage(this.assets.couch, 50, 150);
        }
        
        // TV (center back)
        if (this.assets.tv && this.assets.tv.complete) {
            this.ctx.drawImage(this.assets.tv, 340, 120);
        }
        
        // Bookshelf (right side)
        if (this.assets.bookshelf && this.assets.bookshelf.complete) {
            this.ctx.drawImage(this.assets.bookshelf, 680, 100);
        }
        
        // Lamp (corner)
        if (this.assets.lamp && this.assets.lamp.complete) {
            this.ctx.drawImage(this.assets.lamp, 100, 80);
        }
        
        // Empty bottles scattered around
        if (this.assets.empty_bottle && this.assets.empty_bottle.complete) {
            // Multiple empty bottles in different positions
            this.ctx.drawImage(this.assets.empty_bottle, 150, 220);
            this.ctx.drawImage(this.assets.empty_bottle, 320, 240); 
            this.ctx.drawImage(this.assets.empty_bottle, 580, 200);
        }
        
        // Broken picture frame
        if (this.assets.picture_frame && this.assets.picture_frame.complete) {
            this.ctx.drawImage(this.assets.picture_frame, 400, 80);
        }
        
        // Room lighting effects
        // Dim lamp glow
        const gradient = this.ctx.createRadialGradient(120, 50, 10, 120, 50, 80);
        gradient.addColorStop(0, 'rgba(255, 255, 200, 0.3)');
        gradient.addColorStop(1, 'rgba(255, 255, 200, 0)');
        this.ctx.fillStyle = gradient;
        this.ctx.fillRect(80, 30, 80, 80);
        
        // TV glow (if it were on)
        const tvGradient = this.ctx.createRadialGradient(400, 160, 5, 400, 160, 60);
        tvGradient.addColorStop(0, 'rgba(100, 150, 255, 0.2)');
        tvGradient.addColorStop(1, 'rgba(100, 150, 255, 0)');
        this.ctx.fillStyle = tvGradient;
        this.ctx.fillRect(340, 120, 120, 80);
    }

    renderEnvironmentSide(side, environmentType) {
        const sideWidth = this.width * 0.1; // Each side is 10% of screen width
        const startX = side === 'left' ? 0 : this.width * 0.9;
        
        if (environmentType === 'city') {
            // Render buildings
            this.renderBuildings(startX, sideWidth, side);
        } else if (environmentType === 'forest') {
            // Render trees
            this.renderTrees(startX, sideWidth, side);
        } else if (environmentType === 'bridge') {
            // Render water and bridge supports
            this.renderBridge(startX, sideWidth, side);
        }
    }
    
    renderBuildings(startX, width, side) {
        const buildingTypes = ['building_small', 'building_tall'];
        const scrollOffset = (this.roadOffset * 1.5) % 200; // Slower parallax
        
        for (let y = -200; y < this.height + 200; y += 150) {
            const buildingType = buildingTypes[Math.floor((y + startX) / 150) % buildingTypes.length];
            
            if (this.assets[buildingType] && this.assets[buildingType].complete) {
                const buildingY = y - scrollOffset;
                const buildingX = side === 'left' ? startX - 20 : startX;
                this.ctx.drawImage(this.assets[buildingType], buildingX, buildingY);
            } else {
                // Fallback building rectangles
                this.ctx.fillStyle = '#555';
                this.ctx.fillRect(startX, y - scrollOffset, width, 100);
                
                // Windows
                for (let row = 0; row < 5; row++) {
                    for (let col = 0; col < 2; col++) {
                        if (Math.random() > 0.5) {
                            this.ctx.fillStyle = '#ff9';
                            this.ctx.fillRect(startX + col * 20 + 10, y - scrollOffset + row * 15 + 10, 8, 10);
                        }
                    }
                }
            }
        }
    }
    
    renderTrees(startX, width, side) {
        const treeTypes = ['tree_oak', 'tree_pine'];
        const scrollOffset = (this.roadOffset * 1.2) % 100; // Slower parallax
        
        for (let y = -100; y < this.height + 100; y += 80) {
            const treeType = treeTypes[Math.floor((y + startX) / 80) % treeTypes.length];
            
            if (this.assets[treeType] && this.assets[treeType].complete) {
                const treeY = y - scrollOffset;
                const treeX = side === 'left' ? startX : startX + width - 40;
                this.ctx.drawImage(this.assets[treeType], treeX, treeY);
            } else {
                // Fallback tree shapes
                this.ctx.fillStyle = '#8B4513';
                this.ctx.fillRect(startX + width/2 - 3, y - scrollOffset + 40, 6, 20);
                this.ctx.fillStyle = '#228B22';
                this.ctx.beginPath();
                this.ctx.arc(startX + width/2, y - scrollOffset + 30, 15, 0, 2 * Math.PI);
                this.ctx.fill();
            }
        }
    }
    
    renderBridge(startX, width, side) {
        // Water background
        if (this.assets.water_background && this.assets.water_background.complete) {
            const waterY = this.height * 0.6; // Water in lower part of screen
            this.ctx.drawImage(this.assets.water_background, startX, waterY, width, this.height * 0.4);
        } else {
            // Fallback water
            this.ctx.fillStyle = '#1e5099';
            this.ctx.fillRect(startX, this.height * 0.6, width, this.height * 0.4);
        }
        
        // Bridge supports
        const scrollOffset = (this.roadOffset * 0.8) % 400; // Very slow parallax
        
        for (let y = -300; y < this.height; y += 300) {
            if (this.assets.bridge_support && this.assets.bridge_support.complete) {
                const supportY = y - scrollOffset;
                this.ctx.drawImage(this.assets.bridge_support, startX + width/2 - 20, supportY);
            } else {
                // Fallback bridge support
                this.ctx.fillStyle = '#999';
                this.ctx.fillRect(startX + width/2 - 5, y - scrollOffset, 10, 200);
            }
        }
    }
    
    update(deltaTime) {
        if (this.state === 'drive') {
            this.updateDrive(deltaTime);
        }
    }
    
    updateDrive(deltaTime) {
        const elapsed = Date.now() - this.driveStartTime;
        
        // Check if drive is over
        if (elapsed >= this.driveDuration) {
            this.endDrive();
            return;
        }
        
        // Apply substance effects first
        this.applySubstanceEffects(elapsed);
        
        // Smooth car movement (Subway Surfers style) - FASTER
        let moveSpeed = 0.8 * deltaTime;
        
        // Vodka: slower movement due to high speed
        if (this.selectedSubstance === 'vodka') {
            moveSpeed *= 0.4;
        }
        
        if (Math.abs(this.car.x - this.car.targetX) > 2) {
            if (this.car.x < this.car.targetX) {
                this.car.x += moveSpeed;
            } else {
                this.car.x -= moveSpeed;
            }
        } else {
            this.car.x = this.car.targetX;
        }
        
        // Update road
        this.roadOffset += this.car.speed * deltaTime * 0.1;
        this.score.distance = Math.floor(elapsed / 100);
        
        // Beer effect: continuously update car target position as lanes shift
        if (this.selectedSubstance === 'beer') {
            this.car.targetX = this.getLanePosition(this.car.lane);
        }
        
        // Spawn obstacles - increased frequency for more challenge
        // Try to spawn more frequently but spacing rules will prevent overcrowding
        if (Math.random() < 0.06) {
            this.spawnObstacle();
        }
        
        // Spawn memories
        if (Math.random() < 0.005) {
            this.spawnMemory();
        }
        
        // Spawn coins
        if (Math.random() < 0.03) {
            this.spawnCoin();
        }
        
        // Update obstacles
        this.obstacles = this.obstacles.filter(obstacle => {
            obstacle.y += obstacle.speed * deltaTime * 0.1;
            
            // Check collision
            if (this.checkCollision(obstacle, this.car)) {
                if (obstacle.deadly) {
                    // Game over - crash!
                    this.crash();
                    return false;
                } else {
                    // Just count it as a crash but continue
                    this.score.crashes++;
                    return false; // Remove obstacle
                }
            }
            
            return obstacle.y < this.height + 50;
        });
        
        // Update memories
        this.memories = this.memories.filter(memory => {
            memory.y += memory.speed * deltaTime * 0.1;
            
            // Check collection
            if (this.checkCollision(memory, this.car)) {
                this.score.memories++;
                return false; // Remove memory
            }
            
            return memory.y < this.height + 50;
        });
        
        // Update coins
        this.coins = this.coins.filter(coin => {
            coin.y += coin.speed * deltaTime * 0.1;
            
            // Check collection
            if (this.checkCollision(coin, this.car)) {
                this.score.coins++;
                return false; // Remove coin
            }
            
            return coin.y < this.height + 50;
        });
        
        // Update oil spills (cocaine effect)
        if (this.selectedSubstance === 'cocaine') {
            this.oilSpills = this.oilSpills.filter(spill => {
                spill.y += spill.speed * deltaTime * 0.1;
                
                // Check if car hits oil spill
                if (this.checkCollision(spill, this.car)) {
                    // Force car to opposite lane
                    this.car.lane = this.car.lane === 0 ? 1 : 0;
                    this.car.targetX = this.getLanePosition(this.car.lane);
                    return false; // Remove spill
                }
                
                return spill.y < this.height + 50;
            });
        }
    }
    
    applySubstanceEffects(elapsed) {
        switch (this.selectedSubstance) {
            case 'whiskey':
                // Increase blur and drift over time
                this.effects.whiskey.blur = Math.min(5, elapsed / 2000);
                this.effects.whiskey.drift = Math.sin(elapsed / 1000) * 20;
                this.car.x += this.effects.whiskey.drift * 0.01;
                break;
                
            case 'beer':
                // Changing lane sizes for trippy effect
                for (let i = 0; i < this.currentLanes; i++) {
                    this.laneWidths[i] = 0.8 + 0.4 * Math.sin(elapsed / 800 + i);
                }
                break;
                
            case 'vodka':
                // Random blackouts
                if (Math.random() < 0.001) {
                    this.ctx.fillStyle = 'black';
                    this.ctx.fillRect(0, 0, this.width, this.height);
                }
                break;
                
            case 'weed':
                // 10% chance to make obstacles disappear/reappear
                if (Math.random() < 0.001) {
                    this.effects.weed.ghosting = !this.effects.weed.ghosting;
                    setTimeout(() => {
                        this.effects.weed.ghosting = false;
                    }, 2000);
                }
                
                // Warped road
                this.effects.weed.warp = Math.sin(elapsed / 500) * 50;
                break;
                
            case 'salvia':
                // Dynamic lane count (2-5 lanes)
                const lanePhase = Math.sin(elapsed / 3000) * 1.5 + 3.5; // Oscillates between 2-5
                const targetLanes = Math.floor(lanePhase);
                this.currentLanes = Math.max(2, Math.min(5, targetLanes));
                
                // Fade lanes in/out
                for (let i = 0; i < 5; i++) {
                    const targetVisibility = i < this.currentLanes ? 1.0 : 0.0;
                    this.laneVisibility[i] += (targetVisibility - this.laneVisibility[i]) * 0.02;
                }
                
                // Keep car in valid lane
                if (this.car.lane >= this.currentLanes) {
                    this.car.lane = this.currentLanes - 1;
                    this.car.targetX = this.getLanePosition(this.car.lane);
                }
                
                // Intense psychedelic effects
                this.effects.salvia.psychedelic = elapsed / 100;
                break;
                
            case 'cocaine':
                // Jittery movement and hallucinations
                this.car.x += (Math.random() - 0.5) * 2;
                
                // Spawn oil spills occasionally
                if (Math.random() < 0.005) {
                    this.spawnOilSpill();
                }
                
                if (Math.random() < 0.01) {
                    this.spawnHallucination();
                }
                break;
        }
    }
    
    spawnObstacle() {
        const lane = Math.floor(Math.random() * this.currentLanes);
        const x = this.getLanePosition(lane);
        
        // Check if there's enough space - need at least 3x car length (240 pixels) between obstacles
        const minSpacing = 240; // 3x BoJack car length (80 * 3)
        const canSpawn = this.checkObstacleSpacing(lane, minSpacing);
        
        if (!canSpawn) {
            return; // Don't spawn if too close to existing obstacles
        }
        
        // Oncoming traffic cars - variety of car types
        const carTypes = [
            'obstacle_memory',     // Red car (deadly)
            'obstacle_paparazzi',  // Yellow car (deadly) 
            'obstacle_ghost',      // Gray car (less deadly)
            'blue_sedan',          // Blue sedan (deadly)
            'white_suv',           // White SUV (deadly)
            'black_sports',        // Black sports car (deadly)
            'silver_sedan',        // Silver sedan (deadly)
            'green_truck'          // Green truck (deadly)
        ];
        
        const type = carTypes[Math.floor(Math.random() * carTypes.length)];
        
        // Ghost cars are less deadly (just bump), all others cause crash
        const deadly = type !== 'obstacle_ghost';
        
        // Oncoming cars move faster (they're driving towards BoJack)
        const speed = 4 + Math.random() * 3; // Faster than before
        
        this.obstacles.push({
            x: x - 30, // Centered for car width
            y: -40,    // Start higher up
            lane: lane,
            speed: speed,
            type: type,
            deadly: deadly
        });
    }
    
    checkObstacleSpacing(targetLane, minSpacing) {
        // Check if any existing obstacles are too close in the target lane or adjacent lanes
        for (const obstacle of this.obstacles) {
            // Check same lane with full spacing
            if (obstacle.lane === targetLane) {
                const distance = obstacle.y + 24; // obstacle.y starts at -24, so add 24 to get actual distance
                if (distance < minSpacing && distance > -50) {
                    return false; // Too close in same lane
                }
            }
            // Check adjacent lanes with half spacing (allows for diagonal movement)
            else if (Math.abs(obstacle.lane - targetLane) === 1) {
                const distance = obstacle.y + 24;
                if (distance < minSpacing / 2 && distance > -50) {
                    return false; // Too close in adjacent lane
                }
            }
        }
        return true; // Safe to spawn
    }
    
    spawnMemory() {
        const lane = Math.floor(Math.random() * this.currentLanes);
        const x = this.getLanePosition(lane);
        
        const type = Math.random() < 0.3 ? 'memory_good' : 'memory_bad';
        
        this.memories.push({
            x: x - 8,
            y: -16,
            lane: lane,
            speed: 2,
            type: type
        });
    }
    
    spawnCoin() {
        const lane = Math.floor(Math.random() * this.currentLanes);
        const x = this.getLanePosition(lane);
        
        this.coins.push({
            x: x - 10,
            y: -20,
            lane: lane,
            speed: 3,
            collected: false
        });
    }
    
    spawnOilSpill() {
        // Only for cocaine (2 lanes)
        const lane = Math.floor(Math.random() * 2);
        const x = this.getLanePosition(lane);
        
        this.oilSpills.push({
            x: x - 15,
            y: -30,
            lane: lane,
            speed: 2,
            width: 30,
            height: 60
        });
    }
    
    spawnHallucination() {
        // Cocaine-specific: spawn fake obstacles that disappear
        const lane = Math.floor(Math.random() * 3);
        const x = (this.width / 3) * lane + (this.width / 6);
        
        const hallucination = {
            x: x - 12,
            y: -24,
            lane: lane,
            speed: 5,
            type: 'obstacle_ghost',
            isHallucination: true,
            alpha: 0.7
        };
        
        this.obstacles.push(hallucination);
        
        // Remove after short time
        setTimeout(() => {
            const index = this.obstacles.indexOf(hallucination);
            if (index > -1) {
                this.obstacles.splice(index, 1);
            }
        }, 500);
    }
    
    checkCollision(obj1, obj2) {
        return Math.abs(obj1.x - obj2.x) < 30 && Math.abs(obj1.y - obj2.y) < 30;
    }
    
    crash() {
        console.log('CRASH! Game Over');
        this.state = 'crashed';
        this.canvas.className = ''; // Remove visual filter
        this.crashStartTime = 0; // Reset crash timing for fade sequence
        
        // Select random crash quote once when crash occurs
        const crashQuotes = [
            "The bar closes at 2 a.m., but the morgue never does.",
            "A DUI is just the lucky version of vehicular homicide.",
            "You'll sober up. The family you hit never will.",
            "Cops can take your license. The crash will take everything else.",
            "You didn't 'make a mistake.' You played Russian roulette.",
            "Every drunk driver gets home safe, until they don't.",
            "You've killed 3 people in that crash. Fuck, man.",
            "How many times playing this game will show you the inevitable end?",
            "We pay the price for you being on these roads. Disgusting."
        ];
        this.selectedCrashQuote = crashQuotes[Math.floor(Math.random() * crashQuotes.length)];
        
        // Crash sequence will handle its own timing now
        // No setTimeout needed - renderCrash handles transitions
    }
    
    endDrive() {
        this.state = 'aftermath';
        this.canvas.className = ''; // Remove visual filter
        
        // Reduce available substances for next cycle
        if (this.cycle > 1) {
            const substances = Object.keys(this.substances).filter(s => this.substances[s].available);
            if (substances.length > 2) {
                const toRemove = substances[Math.floor(Math.random() * substances.length)];
                this.substances[toRemove].available = false;
            }
        }
    }
    
    returnToTable() {
        this.state = 'table';
        this.cycle++;
        this.selectedSubstance = null;
    }
    
    render() {
        this.ctx.clearRect(0, 0, this.width, this.height);
        
        switch (this.state) {
            case 'title':
                this.renderTitle();
                break;
            case 'table':
                this.renderTable();
                break;
            case 'drive':
                this.renderDrive();
                break;
            case 'crashed':
                this.renderCrash();
                break;
            case 'bojack_fade':
                this.renderBoJackFade();
                break;
            case 'aftermath':
                this.renderAftermath();
                break;
        }
    }
    
    renderTitle() {
        this.ctx.fillStyle = '#1a1a1a';
        this.ctx.fillRect(0, 0, this.width, this.height);
        
        if (!this.assetsLoaded) {
            this.ctx.fillStyle = '#fff';
            this.ctx.font = '24px Courier New';
            this.ctx.textAlign = 'center';
            this.ctx.fillText('Loading...', this.width / 2, this.height / 2);
        }
    }
    
    renderTable() {
        // Use the LivingRoom background image
        if (this.assets.LivingRoom && this.assets.LivingRoom.complete) {
            // Scale the living room image to fit the screen
            const imgAspect = this.assets.LivingRoom.width / this.assets.LivingRoom.height;
            const screenAspect = this.width / this.height;
            
            let drawWidth, drawHeight, drawX, drawY;
            
            if (imgAspect > screenAspect) {
                // Image is wider than screen
                drawWidth = this.width;
                drawHeight = this.width / imgAspect;
                drawX = 0;
                drawY = (this.height - drawHeight) / 2;
            } else {
                // Image is taller than screen
                drawHeight = this.height;
                drawWidth = this.height * imgAspect;
                drawX = (this.width - drawWidth) / 2;
                drawY = 0;
            }
            
            this.ctx.drawImage(this.assets.LivingRoom, drawX, drawY, drawWidth, drawHeight);
        } else {
            // Fallback to dark room background
            this.ctx.fillStyle = '#2a1a1a';
            this.ctx.fillRect(0, 0, this.width, this.height);
            
            // Living room background elements
            this.renderLivingRoom();
        }
        
        // Table
        if (this.assets.table && this.assets.table.complete) {
            this.ctx.drawImage(this.assets.table, 200, 250);
        } else {
            // Fallback table drawing
            this.ctx.fillStyle = '#654321';
            this.ctx.fillRect(200, 250, 400, 200);
        }
        
        // Substances on table - Use proper bottle/container assets
        for (const [key, substance] of Object.entries(this.substances)) {
            if (substance.available) {
                const assetMap = {
                    whiskey: 'whiskey_bottle',
                    beer: 'beer_bottle', 
                    vodka: 'vodka_bottle',
                    weed: 'weed_baggie',
                    salvia: 'salvia_leaves',
                    cocaine: 'cocaine_baggie'
                };
                
                const assetName = assetMap[key];
                const asset = this.assets[assetName];
                
                if (asset && asset.complete) {
                    // Draw the substance asset
                    this.ctx.drawImage(asset, substance.x, substance.y);
                    
                    // Highlight if hovered (add subtle glow)
                    if (substance.hovered) {
                        this.ctx.shadowColor = '#fff';
                        this.ctx.shadowBlur = 10;
                        this.ctx.drawImage(asset, substance.x, substance.y);
                        this.ctx.shadowBlur = 0;
                    }
                } else {
                    // Fallback to colored squares if asset not loaded
                    const colors = {
                        whiskey: '#8B4513',
                        beer: '#FFD700',
                        vodka: '#DCDCDC',
                        weed: '#228B22',
                        salvia: '#8A2BE2',
                        cocaine: '#F8F8FF'
                    };
                    
                    this.ctx.fillStyle = colors[key] || '#888';
                    this.ctx.fillRect(substance.x, substance.y, 40, 40);
                    this.ctx.strokeStyle = '#fff';
                    this.ctx.lineWidth = 2;
                    this.ctx.strokeRect(substance.x, substance.y, 40, 40);
                }
                
                // Label below the substance
                this.ctx.fillStyle = '#fff';
                this.ctx.font = '14px Courier New';
                this.ctx.textAlign = 'center';
                this.ctx.fillText(substance.name, substance.x + 20, substance.y + 75);
            }
        }
        
        // Atmospheric text
        this.ctx.fillStyle = '#666';
        this.ctx.font = '16px Courier New';
        this.ctx.textAlign = 'center';
        this.ctx.fillText(`Night ${this.cycle}`, this.width / 2, 100);
        this.ctx.fillText('Choose your poison...', this.width / 2, 500);
        
        // Debug info
        this.ctx.fillStyle = '#333';
        this.ctx.font = '12px Courier New';
        this.ctx.textAlign = 'left';
        this.ctx.fillText(`Assets loaded: ${this.assetsLoaded}`, 10, 20);
        this.ctx.fillText(`State: ${this.state}`, 10, 35);
        this.ctx.fillText('Click bottles to select', 10, 50);
        
        // Jazz note: ♪
        this.ctx.fillStyle = '#444';
        this.ctx.font = '20px Courier New';
        this.ctx.textAlign = 'left';
        this.ctx.fillText('♪', 50, 100);
    }
    
    renderDrive() {
        // Road background - dark base
        this.ctx.fillStyle = '#293647';
        this.ctx.fillRect(0, 0, this.width, this.height);
        
        // Draw environmental elements outside road lanes
        this.renderEnvironment();
        
        // Draw scrolling lane texture for each lane
        if (this.assets.lane_texture && this.assets.lane_texture.complete) {
            const textureHeight = this.assets.lane_texture.height;
            const scrollOffset = (this.roadOffset * 3) % textureHeight;
            
            // Beer effect: calculate dynamic lane positions and widths
            let lanePositions = [];
            let totalRoadWidth = this.width * 0.8; // Road takes up 80% of screen width
            let roadStartX = this.width * 0.1; // Road starts at 10% from left
            
            if (this.selectedSubstance === 'beer') {
                // Dynamic lane widths that maintain total road area
                let totalWidthMultiplier = this.laneWidths.slice(0, this.currentLanes).reduce((sum, w) => sum + w, 0);
                let currentX = roadStartX;
                
                for (let lane = 0; lane < this.currentLanes; lane++) {
                    let normalizedWidth = (this.laneWidths[lane] / totalWidthMultiplier) * totalRoadWidth;
                    lanePositions.push({ x: currentX, width: normalizedWidth });
                    currentX += normalizedWidth;
                }
            } else {
                // Normal equal lane widths
                const laneWidth = totalRoadWidth / this.currentLanes;
                for (let lane = 0; lane < this.currentLanes; lane++) {
                    lanePositions.push({ 
                        x: roadStartX + lane * laneWidth, 
                        width: laneWidth 
                    });
                }
            }
            
            // Draw each lane with the texture
            for (let lane = 0; lane < this.currentLanes; lane++) {
                const laneData = lanePositions[lane];
                
                // Salvia effect: fading lanes
                let alpha = 1;
                if (this.selectedSubstance === 'salvia') {
                    alpha = this.laneVisibility[lane] || 0;
                }
                
                this.ctx.globalAlpha = alpha;
                
                // Draw texture tiles vertically to fill the lane
                for (let y = -textureHeight; y < this.height + textureHeight; y += textureHeight) {
                    this.ctx.drawImage(
                        this.assets.lane_texture,
                        0, 0, this.assets.lane_texture.width, textureHeight,  // Source
                        laneData.x, y - scrollOffset, laneData.width, textureHeight  // Destination
                    );
                }
                
                this.ctx.globalAlpha = 1;
            }
            
            // Store lane positions for car movement
            this.lanePositions = lanePositions;
            
        } else {
            // Fallback road background
            this.ctx.fillStyle = '#333';
            this.ctx.fillRect(this.width * 0.1, 0, this.width * 0.8, this.height);
            
            // Simple lane dividers
            this.renderLanes();
        }
        
        // Car (BoJack's red Ferrari - rear view)
        if (this.assets.bojack_car && this.assets.bojack_car.complete) {
            // Ferrari is 80x40, so adjust positioning for center
            this.ctx.drawImage(this.assets.bojack_car, this.car.x - 40, this.car.y - 20);
        } else {
            // Fallback rectangle - Ferrari red
            this.ctx.fillStyle = '#DC143C';
            this.ctx.fillRect(this.car.x - 40, this.car.y - 20, 80, 40);
        }
        
        // Obstacles
        this.obstacles.forEach(obstacle => {
            // Weed effect: sometimes make obstacles disappear
            let visible = true;
            if (this.selectedSubstance === 'weed' && this.effects.weed.ghosting) {
                visible = Math.random() > 0.7; // 30% chance to be visible during ghosting
            }
            
            if (visible && this.assets[obstacle.type] && this.assets[obstacle.type].complete) {
                if (obstacle.isHallucination) {
                    this.ctx.globalAlpha = obstacle.alpha;
                }
                
                // Make deadly obstacles glow red to show they're dangerous oncoming traffic
                if (obstacle.deadly && Math.floor(Date.now() / 300) % 2) {
                    this.ctx.shadowColor = '#ff4444';
                    this.ctx.shadowBlur = 8;
                } else {
                    this.ctx.shadowBlur = 0;
                }
                
                this.ctx.drawImage(this.assets[obstacle.type], obstacle.x, obstacle.y);
                this.ctx.shadowBlur = 0; // Reset shadow
                this.ctx.globalAlpha = 1;
            } else if (visible) {
                // Fallback rendering - oncoming car shapes
                this.ctx.fillStyle = obstacle.deadly ? '#ff4444' : '#666';
                this.ctx.fillRect(obstacle.x, obstacle.y, 60, 40); // Car-like rectangle
                
                // Headlights for oncoming cars
                this.ctx.fillStyle = '#ffffcc';
                this.ctx.fillRect(obstacle.x + 10, obstacle.y + 25, 8, 6);  // Left headlight
                this.ctx.fillRect(obstacle.x + 42, obstacle.y + 25, 8, 6);  // Right headlight
                
                if (obstacle.deadly) {
                    this.ctx.fillStyle = '#fff';
                    this.ctx.font = '12px Courier New';
                    this.ctx.textAlign = 'center';
                    this.ctx.fillText('CAR', obstacle.x + 30, obstacle.y + 20);
                }
            }
        });
        
        // Memories
        this.memories.forEach(memory => {
            if (this.assets[memory.type] && this.assets[memory.type].complete) {
                this.ctx.drawImage(this.assets[memory.type], memory.x, memory.y);
            }
        });
        
        // Coins
        this.coins.forEach(coin => {
            if (this.assets.coin && this.assets.coin.complete) {
                this.ctx.drawImage(this.assets.coin, coin.x, coin.y);
            } else {
                // Fallback gold circle
                this.ctx.fillStyle = '#FFD700';
                this.ctx.beginPath();
                this.ctx.arc(coin.x + 10, coin.y + 10, 8, 0, 2 * Math.PI);
                this.ctx.fill();
                this.ctx.fillStyle = '#000';
                this.ctx.font = '12px Courier New';
                this.ctx.textAlign = 'center';
                this.ctx.fillText('$', coin.x + 10, coin.y + 14);
            }
        });
        
        // Oil spills (cocaine)
        if (this.selectedSubstance === 'cocaine') {
            this.oilSpills.forEach(spill => {
                this.ctx.fillStyle = 'rgba(0, 0, 0, 0.8)';
                this.ctx.fillRect(spill.x, spill.y, spill.width, spill.height);
                this.ctx.fillStyle = '#444';
                this.ctx.font = '12px Courier New';
                this.ctx.textAlign = 'center';
                this.ctx.fillText('OIL', spill.x + 15, spill.y + 35);
            });
        }
        
        // HUD
        this.renderHUD();
        
        // Substance-specific visual effects
        this.renderSubstanceEffects();
    }
    
    renderLanes() {
        // Only draw lane dividers, not the full lanes since we have texture background
        for (let i = 1; i < this.currentLanes; i++) {
            let laneWidth = this.width / this.currentLanes;
            
            // Beer effect: varying lane widths
            if (this.selectedSubstance === 'beer') {
                laneWidth *= this.laneWidths[i] || 1;
            }
            
            const x = laneWidth * i;
            
            // Salvia effect: fading lanes
            let alpha = 1;
            if (this.selectedSubstance === 'salvia') {
                alpha = this.laneVisibility[i] || 0;
            }
            
            // Draw brighter lane dividers to stand out against texture
            this.ctx.strokeStyle = `rgba(255, 255, 255, ${alpha * 0.8})`;
            this.ctx.lineWidth = 3;
            this.ctx.setLineDash([15, 15]);
            this.ctx.lineDashOffset = -this.roadOffset % 30;
            this.ctx.beginPath();
            this.ctx.moveTo(x, 0);
            this.ctx.lineTo(x, this.height);
            this.ctx.stroke();
            
            // Reset dash for other drawing
            this.ctx.setLineDash([]);
        }
    }
    
    renderHUD() {
        this.ctx.fillStyle = 'rgba(0,0,0,0.7)';
        this.ctx.fillRect(10, 10, 220, 120);
        
        this.ctx.fillStyle = '#fff';
        this.ctx.font = '14px Courier New';
        this.ctx.textAlign = 'left';
        this.ctx.fillText(`Substance: ${this.selectedSubstance}`, 20, 30);
        this.ctx.fillText(`Lanes: ${this.currentLanes}`, 20, 50);
        this.ctx.fillText(`Distance: ${this.score.distance}m`, 20, 70);
        this.ctx.fillText(`Crashes: ${this.score.crashes}`, 20, 90);
        
        // Coins with special styling
        this.ctx.fillStyle = '#FFD700';
        this.ctx.fillText(`Coins: ${this.score.coins}`, 20, 110);
        
        // Time remaining
        const elapsed = Date.now() - this.driveStartTime;
        const remaining = Math.max(0, (this.driveDuration - elapsed) / 1000);
        this.ctx.fillStyle = '#fff';
        this.ctx.fillText(`Time: ${remaining.toFixed(1)}s`, 20, 130);
        
        // Controls hint
        this.ctx.fillStyle = '#ccc';
        this.ctx.font = '12px Courier New';
        this.ctx.fillText('Arrow Keys: Move', 20, 150);
        this.ctx.fillStyle = '#ff6666';
        this.ctx.fillText('Red obstacles = CRASH!', 20, 165);
    }
    
    renderSubstanceEffects() {
        switch (this.selectedSubstance) {
            case 'whiskey':
                // Blur effect (simulated with multiple draws)
                if (this.effects.whiskey.blur > 0) {
                    this.ctx.globalAlpha = 0.3;
                    this.ctx.fillStyle = '#8B4513';
                    this.ctx.fillRect(0, 0, this.width, this.height);
                    this.ctx.globalAlpha = 1;
                }
                break;
                
            case 'weed':
                // Wavy distortion lines
                this.ctx.strokeStyle = 'rgba(0,255,0,0.3)';
                this.ctx.lineWidth = 2;
                for (let i = 0; i < 5; i++) {
                    this.ctx.beginPath();
                    const y = (this.height / 5) * i;
                    this.ctx.moveTo(0, y + Math.sin(this.effects.weed.warp + i) * 20);
                    this.ctx.lineTo(this.width, y + Math.sin(this.effects.weed.warp + i + 1) * 20);
                    this.ctx.stroke();
                }
                break;
                
            case 'salvia':
                // Psychedelic overlay
                this.ctx.globalAlpha = 0.2;
                const gradient = this.ctx.createRadialGradient(
                    this.width/2, this.height/2, 0,
                    this.width/2, this.height/2, this.width/2
                );
                gradient.addColorStop(0, `hsl(${this.effects.salvia.psychedelic % 360}, 100%, 50%)`);
                gradient.addColorStop(1, 'transparent');
                this.ctx.fillStyle = gradient;
                this.ctx.fillRect(0, 0, this.width, this.height);
                this.ctx.globalAlpha = 1;
                break;
        }
    }
    
    renderCrash() {
        const currentTime = Date.now();
        if (this.crashStartTime === 0) {
            this.crashStartTime = currentTime;
        }
        
        const elapsed = currentTime - this.crashStartTime;
        
        // Red crash screen with fade out after 2 seconds
        const crashAlpha = Math.max(0, 1 - (elapsed - 2000) / 1000);
        this.ctx.fillStyle = `rgba(102, 0, 0, ${crashAlpha})`;
        this.ctx.fillRect(0, 0, this.width, this.height);
        
        // Crash text (fades out)
        this.ctx.globalAlpha = crashAlpha;
        this.ctx.fillStyle = '#ff0000';
        this.ctx.font = '48px Courier New';
        this.ctx.textAlign = 'center';
        this.ctx.fillText('WASTED', this.width / 2, this.height / 2 - 30);
        
        this.ctx.fillStyle = '#fff';
        this.ctx.font = '20px Courier New';
        this.ctx.fillText("A bender's end starts when you go full send", this.width / 2, this.height / 2 + 20);
        
        this.ctx.globalAlpha = 1;
        
        // Transition to BoJack fade after 3 seconds
        if (elapsed > 3000) {
            this.state = 'bojack_fade';
            this.fadeStartTime = currentTime;
        }
    }
    
    renderBoJackFade() {
        const currentTime = Date.now();
        const elapsed = currentTime - this.fadeStartTime;
        
        // Black background
        this.ctx.fillStyle = '#000000';
        this.ctx.fillRect(0, 0, this.width, this.height);
        
        // Pick one random crash image and show it for the whole duration
        if (!this.selectedCrashImage) {
            const crashImages = ['Crash1', 'Crash2', 'Crash3'];
            const randomIndex = Math.floor(Math.random() * crashImages.length);
            this.selectedCrashImage = crashImages[randomIndex];
        }
        
        const currentImage = this.assets[this.selectedCrashImage];
        
        // Draw the selected crash image stretched to fill the entire screen
        if (currentImage && currentImage.complete) {
            // Stretch the image to fill the entire canvas
            this.ctx.drawImage(currentImage, 0, 0, this.width, this.height);
        }
        
        // After 3 seconds, go to aftermath (shorter since we're not cycling)
        if (elapsed > 3000) {
            this.state = 'aftermath';
            // Reset the selected crash image for next time
            this.selectedCrashImage = null;
        }
    }
    
    renderAftermath() {
        this.ctx.fillStyle = '#1a1a1a';
        this.ctx.fillRect(0, 0, this.width, this.height);
        
        // Generate aftermath text based on performance
        let location = 'his couch';
        let feeling = 'empty';
        
        if (this.score.crashes > 5) {
            location = 'a stranger\'s house';
            feeling = 'confused and bruised';
        } else if (this.score.memories > 3) {
            location = 'the pool house';
            feeling = 'nostalgic and bitter';
        } else if (this.score.distance > 200) {
            location = 'his car in a parking lot';
            feeling = 'surprisingly intact';
        }
        
        // Powerful but concise quotes about drunk driving consequences
        // Use the quote that was selected when the crash occurred
        const randomQuote = this.selectedCrashQuote || "Another night gone wrong.";
        
        const morningTexts = [
            randomQuote,
            `Another night, another blackout.`,
            `The sun is too bright. Everything hurts.`,
            `${this.score.crashes} crashes, ${this.score.memories} memories, ${this.score.coins} coins.`,
            `Was it worth it? It never is.`
        ];
        
        this.ctx.fillStyle = '#ccc';
        this.ctx.font = '18px Courier New';
        this.ctx.textAlign = 'center';
        
        morningTexts.forEach((text, i) => {
            this.ctx.fillText(text, this.width / 2, 200 + i * 40);
        });
        
        this.ctx.fillStyle = '#666';
        this.ctx.font = '14px Courier New';
        this.ctx.fillText('Click to continue...', this.width / 2, 500);
        
        // Fade substances for next cycle
        if (this.cycle > 1) {
            this.ctx.fillText('Some bottles are empty now...', this.width / 2, 450);
        }
    }
    
    showDialogue(text, callback) {
        const dialogueBox = document.getElementById('dialogue-box');
        const dialogueText = document.getElementById('dialogue-text');
        
        dialogueText.textContent = text;
        dialogueBox.classList.remove('hidden');
        
        setTimeout(() => {
            dialogueBox.classList.add('hidden');
            if (callback) callback();
        }, 3000);
    }
    
    gameLoop(currentTime = 0) {
        const deltaTime = currentTime - this.lastTime;
        this.lastTime = currentTime;
        
        this.update(deltaTime);
        this.render();
        
        requestAnimationFrame((time) => this.gameLoop(time));
    }
}

// Start the game when the page loads
window.addEventListener('load', () => {
    new Game();
});