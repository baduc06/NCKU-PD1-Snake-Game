# NCKU-PD1-Snake-Game

A smooth 60 FPS Snake game written in C with Raylib, featuring dynamic memory allocation, boosters, level progression, and procedural audio.

## Team
F74157035 - 夏伯德 - Solo project — game architecture (`GameState` struct, no global variables), dynamic memory allocation (`malloc`/`free`), map system & collision detection, booster system, Extra Part (Raylib 60 FPS smooth interpolation, level system, procedural sine-wave audio), itch.io upload, README, and demo videos.

## Links

- **Playable game (itch.io):** https://baduc06.itch.io/ncku-pd1-snake-game
- **5-10 minutes code walkthrough video:** https://www.youtube.com/watch?v=_YVvSeWkJ80
- **1-minute showcase video:** https://youtu.be/puwyai_1wLo

## About the Game
This is a desktop Snake game written in C using Raylib for graphics and sound. Unlike traditional grid-jumping console implementations, the snake glides smoothly between tiles at 60 FPS using linear interpolation. Players can configure custom map dimensions (with different width and height, minimum 5×5), collect three randomized boosters, climb through progressively faster levels with added obstacles, and hear retro sound effects generated procedurally in code—all while keeping the entire game state encapsulated without any global variables.

## How to Build and Run

- **Language:** C.
- **Compiler / tools:** `gcc` (w64devkit bundled with Raylib) and Raylib.
- **Platform tested on:** Windows 11.

**Build**
```bash
C:\raylib\w64devkit\bin\gcc.exe main.c -o snake.exe -I C:/raylib/raylib/src -L C:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm -lm
```

**Run**
```bash
./snake.exe
```

No external image or audio asset files are required. Raylib should be installed at C:\raylib to compile from source, or you can download the pre-built Windows executable directly from the itch.io page above.

## Controls

- Move / Adjust map size: W / A / S / D or Arrow Keys (up / left / down / right)

- Start game: Enter / Space

- Play again (Win / Game Over screen): R / Enter

- Return to map size setup: M

- Quit: Esc or close the window

## Features

### Basic Part

- Map system: Players choose custom map width (5–30) and height (5–22) at runtime, allowing rectangular maps where width and height differ. The 2D map grid (int **map) and snake body arrays are dynamically allocated with malloc() and released with free() on restart or exit. Food and obstacles are spawned on valid empty cells using rand() without overlapping the snake. Reaching the target score triggers the Win screen; hitting a wall, an obstacle, or the snake's own body triggers Game Over (unless an Extra Life is available), with quick restart support.
- Booster system: Eating food gives a 40% chance to spawn a golden booster tile (B) on an empty cell using rand(). Collecting it randomly activates one of three boosters: Speed Booster: Doubles the snake's movement speed for 5 seconds. Size Reducer: Shrinks the snake by 2 segments (clamped to a minimum length of 2). Extra Life: Grants +1 life, allowing the snake to respawn safely at the center of the map instead of triggering Game Over on a fatal collision.

### Extra Part

- Smooth 60 FPS graphics & HUD: Built with Raylib using linear interpolation between prevSnake and snake grid positions so the snake glides fluidly across a checkerboard grid with a real-time HUD (score, target, high score, level, lives, length, and booster timer).
- Level progression system: Every 5 points increases the level, reduces baseMoveInterval to speed up gameplay, and spawns an additional obstacle on the map.
- Procedural audio effects: Five retro sine-wave sound effects (eat, booster, level-up, crash, and win) generated directly in C using sinf() and Raylib's LoadSoundFromWave() / UnloadWave()—requiring zero external audio files.
- High score tracking: Tracks the highest score achieved across rounds during the play session.

## Tools and Libraries Used

- Raylib (window management, 2D graphics, keyboard input, and audio playback).
- C Standard Library (stdio.h, stdlib.h, time.h, math.h).
- w64devkit (gcc) (compiling on Windows).
- Git & GitHub Desktop (version control).
- itch.io (game distribution and class Game Jam submission).

## Use of Generative AI  (required)

- Parts of the initial Raylib boilerplate, smooth interpolation math, procedural sine-wave audio generation, and README.md formatting were drafted with the assistance of Gemini AI. All core game logic, dynamic memory allocation (malloc/free), booster mechanics, collision handling, and edge-case testing were reviewed, modified, and verified by me. I understand every part of the code and can explain and live-edit it in the 5-10 minutes walkthrough video.

## Notes

- All game data is stored inside a single GameState struct passed by pointer between functions; there are no global variables anywhere in main.c.
- An AI disclosure comment is also included at the top of main.c.