# BoJack Horseman: Spiraling Out

This is a video game I created to act as a PSA against drunk/impaired driving, that was inspired by (hear me out) Bojack Horseman. In 2023, 12,429 people died in alcohol-impaired driving crashes in the United States. I suppose it is a bit odd to center this PSA around a show about a talking horse, but it's through this cartoon that I learned how alcoholism can be a very real problem that bleeds into every facet of someone's life. I created this game to 1) improve my C++ skills, and 2) serve as a fun experience but also serious reminder of impaired driving and it's concequences.

## About


```bash
sudo apt-get install libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev cmake g++
```
```bash
cd cpp
mkdir -p build
cd build
cmake ..
make
```
```bash
./bojack_game
```

## Substance Effects

In the show, Bojack has taken all of these drugs (with the exception of salvia). I tried to mimick the effects of each and incorperate them into the actual gameplay.

### Whiskey
- **Visual**: Dusty sepia tones, film grain, Wild West aesthetic
- **Gameplay**: Vehicle drift, periodic 5-second blackouts every 30 seconds

### Beer
- **Visual**: Yellow-brown haze, beer goggles effect
- **Gameplay**: Dynamic lane widths that wave and shift

### Vodka
- **Visual**: Washed out, high contrast, random full blackouts
- **Gameplay**: 4 lanes, sudden vision loss

### Marijuana
- **Visual**: Green tint, wavy distortion lines
- **Gameplay**: Ghosting trails, relaxed handling

### Salvia
- **Visual**: INTENSE psychedelic rainbow gradients, radial effects, animated hue rotation
- **Gameplay**: Dynamic lane count (2-5 lanes), fading lane visibility

### Cocaine
- **Visual**: Bright and overexposed white, high contrast
- **Gameplay**: Screen jitter, twitchy movement, paranoid driving



## Technical Details

- **Base Resolution**: 800x600 (auto-scales to fullscreen)
- **Framework**: SDL2, SDL2_image, SDL2_ttf
- **Language**: C++17
- **Build System**: CMake 3.10+


## Credits

Original game concept and design inspired by BoJack Horseman.

**Disclaimer**: This game is for entertainment purposes only. Never drink and drive. If you or someone you know is struggling with substance abuse, please seek help.


