/*
 * NCKU Program Design (I) - Final Project: Snake Game (Raylib)
 *
 * AI Disclosure:
 * Parts of the initial Raylib boilerplate, smooth interpolation math,
 * and procedural wave sound generation were drafted with the assistance
 * of Gemini AI. All logic, dynamic memory allocation (malloc/free),
 * booster mechanics, and edge cases were reviewed, tested, and verified.
 */

#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

// Map tile codes
#define TILE_EMPTY    0
#define TILE_OBSTACLE 1

// Game screen states
typedef enum {
    STATE_SETUP = 0,
    STATE_PLAYING,
    STATE_GAMEOVER,
    STATE_WIN
} ScreenState;

// Movement directions
typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

// Required booster types
typedef enum {
    BOOST_NONE = 0,
    BOOST_SPEED,      // Temporarily increases snake speed
    BOOST_REDUCE,     // Shrinks the snake by 2 segments
    BOOST_EXTRA_LIFE  // Grants an additional life
} BoosterType;

typedef struct {
    int x;
    int y;
} Point;

// Procedural sound effects (no external audio files needed)
typedef struct {
    Sound eat;
    Sound booster;
    Sound levelUp;
    Sound crash;
    Sound win;
} GameAudio;

// All game data is stored inside this struct (NO global variables)
typedef struct {
    ScreenState screen;

    // Setup inputs
    int inputWidth;
    int inputHeight;

    // Dynamically allocated map
    int width;
    int height;
    int **map;

    // Dynamically allocated snake
    Point *snake;            // Current grid positions
    Point *prevSnake;        // Previous grid positions (for smooth interpolation)
    int length;
    int maxLength;
    Direction dir;
    Direction nextDir;

    // Food & Booster
    Point food;
    Point boosterPos;
    int boosterOnMap;

    // Stats & progression
    int score;
    int highScore;
    int targetScore;
    int lives;
    int level;

    // Timing
    float moveTimer;
    float baseMoveInterval; // Seconds per step (lower = faster)
    float speedBoostTimer;  // Remaining seconds for Speed Booster

    // UI message
    const char *statusMsg;
    float statusMsgTimer;

    // Audio
    GameAudio audio;
} GameState;

// Function Prototypes
Sound createToneSound(float startFreq, float endFreq, float durationSec, float volume);
void initAudio(GameAudio *a);
void unloadAudio(GameAudio *a);

void initState(GameState *g);
void startGame(GameState *g);
void freeGameMemory(GameState *g);
int isOnSnake(const GameState *g, int x, int y);
void spawnFood(GameState *g);
void spawnObstacle(GameState *g);
void spawnBooster(GameState *g);
void applyRandomBooster(GameState *g);
void updateSetup(GameState *g);
void updatePlaying(GameState *g, float dt);
void drawSetup(const GameState *g, int screenW, int screenH);
void drawPlaying(const GameState *g, int screenW, int screenH);
void drawEndScreen(const GameState *g, int screenW, int screenH, int won);

// Main Function
int main(void) {
    const int screenW = 800;
    const int screenH = 650;

    srand((unsigned int)time(NULL));
    InitWindow(screenW, screenH, "NCKU PD1 - Snake Game");
    InitAudioDevice();
    SetTargetFPS(60);

    GameState game;
    initState(&game);
    initAudio(&game.audio);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        switch (game.screen) {
            case STATE_SETUP:
                updateSetup(&game);
                break;
            case STATE_PLAYING:
                updatePlaying(&game, dt);
                break;
            case STATE_GAMEOVER:
            case STATE_WIN:
                if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) {
                    startGame(&game);
                } else if (IsKeyPressed(KEY_M)) {
                    freeGameMemory(&game);
                    game.screen = STATE_SETUP;
                }
                break;
        }

        BeginDrawing();
        ClearBackground((Color){ 18, 22, 30, 255 });

        switch (game.screen) {
            case STATE_SETUP:
                drawSetup(&game, screenW, screenH);
                break;
            case STATE_PLAYING:
                drawPlaying(&game, screenW, screenH);
                break;
            case STATE_GAMEOVER:
                drawPlaying(&game, screenW, screenH);
                drawEndScreen(&game, screenW, screenH, 0);
                break;
            case STATE_WIN:
                drawPlaying(&game, screenW, screenH);
                drawEndScreen(&game, screenW, screenH, 1);
                break;
        }

        EndDrawing();
    }

    freeGameMemory(&game);
    unloadAudio(&game.audio);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}

// Procedural Audio Functions

Sound createToneSound(float startFreq, float endFreq, float durationSec, float volume) {
    int sampleRate = 44100;
    int frameCount = (int)(sampleRate * durationSec);
    short *samples = (short *)malloc(frameCount * sizeof(short));

    float phase = 0.0f;
    for (int i = 0; i < frameCount; i++) {
        float t = (float)i / (float)frameCount;
        float freq = startFreq + (endFreq - startFreq) * t;
        phase += 2.0f * PI * freq / (float)sampleRate;

        // Simple fade-out envelope to avoid clicking
        float envelope = (1.0f - t) * volume;
        samples[i] = (short)(sinf(phase) * 32767.0f * envelope);
    }

    Wave wave = { 0 };
    wave.frameCount = frameCount;
    wave.sampleRate = sampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = samples;

    Sound s = LoadSoundFromWave(wave);
    UnloadWave(wave); // Frees 'samples' allocated by malloc
    return s;
}

void initAudio(GameAudio *a) {
    a->eat     = createToneSound(520.0f, 880.0f, 0.09f, 0.28f);
    a->booster = createToneSound(400.0f, 1100.0f, 0.20f, 0.32f);
    a->levelUp = createToneSound(600.0f, 1200.0f, 0.25f, 0.30f);
    a->crash   = createToneSound(220.0f, 75.0f, 0.35f, 0.35f);
    a->win     = createToneSound(523.0f, 1046.0f, 0.45f, 0.35f);
}

void unloadAudio(GameAudio *a) {
    UnloadSound(a->eat);
    UnloadSound(a->booster);
    UnloadSound(a->levelUp);
    UnloadSound(a->crash);
    UnloadSound(a->win);
}

// Game Logic Functions

void initState(GameState *g) {
    g->screen = STATE_SETUP;
    g->inputWidth = 15;
    g->inputHeight = 12;
    g->width = 0;
    g->height = 0;
    g->map = NULL;
    g->snake = NULL;
    g->prevSnake = NULL;
    g->highScore = 0;
    g->statusMsg = "";
    g->statusMsgTimer = 0.0f;
}

void startGame(GameState *g) {
    freeGameMemory(g);

    g->width = g->inputWidth;
    g->height = g->inputHeight;

    // Dynamically allocate 2D map using malloc
    g->map = (int **)malloc(g->height * sizeof(int *));
    for (int y = 0; y < g->height; y++) {
        g->map[y] = (int *)malloc(g->width * sizeof(int));
        for (int x = 0; x < g->width; x++) {
            g->map[y][x] = TILE_EMPTY;
        }
    }

    // Dynamically allocate snake body arrays
    g->maxLength = g->width * g->height;
    g->snake = (Point *)malloc(g->maxLength * sizeof(Point));
    g->prevSnake = (Point *)malloc(g->maxLength * sizeof(Point));

    g->length = 2;
    g->snake[0].x = g->width / 2;
    g->snake[0].y = g->height / 2;
    g->snake[1].x = (g->width / 2 > 0) ? g->width / 2 - 1 : 0;
    g->snake[1].y = g->height / 2;
    g->prevSnake[0] = g->snake[0];
    g->prevSnake[1] = g->snake[1];

    g->dir = DIR_RIGHT;
    g->nextDir = DIR_RIGHT;

    g->score = 0;
    g->targetScore = (g->width * g->height) / 5;
    if (g->targetScore < 5) g->targetScore = 5;

    g->lives = 1;
    g->level = 1;
    g->moveTimer = 0.0f;
    g->baseMoveInterval = 0.14f;
    g->speedBoostTimer = 0.0f;
    g->boosterOnMap = 0;
    g->statusMsg = "Game Start!";
    g->statusMsgTimer = 1.5f;

    spawnFood(g);
    if (g->width >= 7 && g->height >= 7) {
        spawnObstacle(g);
        spawnObstacle(g);
    }

    g->screen = STATE_PLAYING;
}

void freeGameMemory(GameState *g) {
    if (g->map != NULL) {
        for (int y = 0; y < g->height; y++) {
            free(g->map[y]);
        }
        free(g->map);
        g->map = NULL;
    }
    if (g->snake != NULL) {
        free(g->snake);
        g->snake = NULL;
    }
    if (g->prevSnake != NULL) {
        free(g->prevSnake);
        g->prevSnake = NULL;
    }
}

int isOnSnake(const GameState *g, int x, int y) {
    for (int i = 0; i < g->length; i++) {
        if (g->snake[i].x == x && g->snake[i].y == y) return 1;
    }
    return 0;
}

void spawnFood(GameState *g) {
    int x, y, tries = 0;
    do {
        x = rand() % g->width;
        y = rand() % g->height;
        tries++;
    } while ((g->map[y][x] != TILE_EMPTY || isOnSnake(g, x, y)) && tries < 500);
    g->food.x = x;
    g->food.y = y;
}

void spawnObstacle(GameState *g) {
    int x, y, tries = 0;
    do {
        x = rand() % g->width;
        y = rand() % g->height;
        tries++;
    } while ((g->map[y][x] != TILE_EMPTY ||
              isOnSnake(g, x, y) ||
              (x == g->food.x && y == g->food.y)) && tries < 500);
    if (tries < 500) {
        g->map[y][x] = TILE_OBSTACLE;
    }
}

void spawnBooster(GameState *g) {
    if (g->boosterOnMap) return;
    int x, y, tries = 0;
    do {
        x = rand() % g->width;
        y = rand() % g->height;
        tries++;
    } while ((g->map[y][x] != TILE_EMPTY ||
              isOnSnake(g, x, y) ||
              (x == g->food.x && y == g->food.y)) && tries < 500);
    if (tries < 500) {
        g->boosterPos.x = x;
        g->boosterPos.y = y;
        g->boosterOnMap = 1;
    }
}

void applyRandomBooster(GameState *g) {
    int r = (rand() % 3) + 1;
    switch (r) {
        case BOOST_SPEED:
            g->speedBoostTimer = 5.0f;
            g->statusMsg = "BOOSTER: SPEED UP (5s)!";
            break;
        case BOOST_REDUCE:
            if (g->length > 2) {
                g->length -= 2;
                if (g->length < 2) g->length = 2;
            }
            g->statusMsg = "BOOSTER: SIZE REDUCED!";
            break;
        case BOOST_EXTRA_LIFE:
            g->lives += 1;
            g->statusMsg = "BOOSTER: EXTRA LIFE (+1)!";
            break;
    }
    g->statusMsgTimer = 2.5f;
    PlaySound(g->audio.booster);
}

void updateSetup(GameState *g) {
    // Adjust map width (min 5, max 30)
    if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) {
        if (g->inputWidth < 30) g->inputWidth++;
    }
    if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) {
        if (g->inputWidth > 5) g->inputWidth--;
    }
    // Adjust map height (min 5, max 22)
    if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) {
        if (g->inputHeight < 22) g->inputHeight++;
    }
    if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) {
        if (g->inputHeight > 5) g->inputHeight--;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        startGame(g);
    }
}

void updatePlaying(GameState *g, float dt) {
    // Input handling (prevent 180-degree reversal)
    if ((IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) && g->dir != DIR_DOWN)       g->nextDir = DIR_UP;
    if ((IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) && g->dir != DIR_UP)       g->nextDir = DIR_DOWN;
    if ((IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) && g->dir != DIR_RIGHT)    g->nextDir = DIR_LEFT;
    if ((IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) && g->dir != DIR_LEFT)    g->nextDir = DIR_RIGHT;

    if (g->statusMsgTimer > 0.0f) g->statusMsgTimer -= dt;
    if (g->speedBoostTimer > 0.0f) g->speedBoostTimer -= dt;

    float stepInterval = g->baseMoveInterval;
    if (g->speedBoostTimer > 0.0f) {
        stepInterval *= 0.5f;
        if (stepInterval < 0.05f) stepInterval = 0.05f;
    }

    g->moveTimer += dt;
    if (g->moveTimer < stepInterval) return;
    g->moveTimer = 0.0f;

    g->dir = g->nextDir;
    Point nextHead = g->snake[0];
    switch (g->dir) {
        case DIR_UP:    nextHead.y--; break;
        case DIR_DOWN:  nextHead.y++; break;
        case DIR_LEFT:  nextHead.x--; break;
        case DIR_RIGHT: nextHead.x++; break;
    }

    int hitWall = (nextHead.x < 0 || nextHead.x >= g->width ||
                   nextHead.y < 0 || nextHead.y >= g->height);
    int hitObstacle = (!hitWall && g->map[nextHead.y][nextHead.x] == TILE_OBSTACLE);
    int hitSelf = isOnSnake(g, nextHead.x, nextHead.y);

    if (hitWall || hitObstacle || hitSelf) {
        PlaySound(g->audio.crash);
        if (g->lives > 1) {
            g->lives--;
            g->snake[0].x = g->width / 2;
            g->snake[0].y = g->height / 2;
            g->prevSnake[0] = g->snake[0];
            g->dir = DIR_RIGHT;
            g->nextDir = DIR_RIGHT;
            g->statusMsg = "EXTRA LIFE USED!";
            g->statusMsgTimer = 2.0f;
            return;
        } else {
            if (g->score > g->highScore) g->highScore = g->score;
            g->screen = STATE_GAMEOVER;
            return;
        }
    }

    int ateFood = (nextHead.x == g->food.x && nextHead.y == g->food.y);
    int ateBooster = (g->boosterOnMap &&
                      nextHead.x == g->boosterPos.x &&
                      nextHead.y == g->boosterPos.y);

    // Save previous positions for smooth interpolation
    for (int i = 0; i < g->length; i++) {
        g->prevSnake[i] = g->snake[i];
    }
    if (ateFood && g->length < g->maxLength) {
        g->prevSnake[g->length] = g->snake[g->length - 1];
        g->length++;
    }

    for (int i = g->length - 1; i > 0; i--) {
        g->snake[i] = g->snake[i - 1];
    }
    g->snake[0] = nextHead;

    if (ateFood) {
        g->score++;
        if (g->score > g->highScore) g->highScore = g->score;

        if (g->score >= g->targetScore) {
            PlaySound(g->audio.win);
            g->screen = STATE_WIN;
            return;
        }

        PlaySound(g->audio.eat);
        spawnFood(g);

        if (rand() % 100 < 40) {
            spawnBooster(g);
        }

        if (g->score % 5 == 0) {
            g->level++;
            if (g->baseMoveInterval > 0.06f) g->baseMoveInterval -= 0.015f;
            spawnObstacle(g);
            PlaySound(g->audio.levelUp);
            g->statusMsg = "LEVEL UP! +1 OBSTACLE";
            g->statusMsgTimer = 2.0f;
        }
    }

    if (ateBooster) {
        g->boosterOnMap = 0;
        applyRandomBooster(g);
    }
}

void drawSetup(const GameState *g, int screenW, int screenH) {
    (void)screenH;
    DrawText("SNAKE GAME", screenW / 2 - MeasureText("SNAKE GAME", 48) / 2, 110, 48, (Color){ 90, 230, 120, 255 });
    DrawText("Configure Map Size (min 5)", screenW / 2 - MeasureText("Configure Map Size (min 5)", 22) / 2, 190, 22, LIGHTGRAY);

    const char *wText = TextFormat("Width:  < %2d >  (A / D)", g->inputWidth);
    const char *hText = TextFormat("Height: < %2d >  (W / S)", g->inputHeight);
    DrawText(wText, screenW / 2 - MeasureText(wText, 28) / 2, 270, 28, YELLOW);
    DrawText(hText, screenW / 2 - MeasureText(hText, 28) / 2, 325, 28, YELLOW);

    DrawText("Press ENTER to Start", screenW / 2 - MeasureText("Press ENTER to Start", 26) / 2, 430, 26, WHITE);
    DrawText("Controls: W/A/S/D to move", screenW / 2 - MeasureText("Controls: W/A/S/D to move", 18) / 2, 485, 18, GRAY);
}

void drawPlaying(const GameState *g, int screenW, int screenH) {
    int hudHeight = 95;
    int padding = 24;
    int availW = screenW - padding * 2;
    int availH = screenH - hudHeight - padding * 2;

    int cellW = availW / g->width;
    int cellH = availH / g->height;
    int cell = (cellW < cellH) ? cellW : cellH;

    int boardW = cell * g->width;
    int boardH = cell * g->height;
    int offsetX = (screenW - boardW) / 2;
    int offsetY = hudHeight + (availH - boardH) / 2;

    // Top HUD
    DrawRectangle(0, 0, screenW, hudHeight - 10, (Color){ 28, 34, 46, 255 });
    DrawText(TextFormat("SCORE: %d/%d", g->score, g->targetScore), 24, 18, 22, WHITE);
    DrawText(TextFormat("HIGH: %d", g->highScore), 220, 18, 22, GOLD);
    DrawText(TextFormat("LVL: %d", g->level), 370, 18, 22, SKYBLUE);
    DrawText(TextFormat("LIVES: %d", g->lives), 485, 18, 22, PINK);
    DrawText(TextFormat("LEN: %d", g->length), 625, 18, 22, GREEN);

    if (g->speedBoostTimer > 0.0f) {
        DrawText(TextFormat("SPEED BOOST: %.1fs", g->speedBoostTimer), 24, 52, 18, ORANGE);
    } else if (g->statusMsgTimer > 0.0f) {
        DrawText(g->statusMsg, 24, 52, 18, (Color){ 120, 240, 180, 255 });
    } else {
        DrawText("W/A/S/D: Move  |  Eat * (Food) & B (Booster)", 24, 52, 18, GRAY);
    }

    // Board border
    DrawRectangleLinesEx((Rectangle){ (float)(offsetX - 4), (float)(offsetY - 4), (float)(boardW + 8), (float)(boardH + 8) }, 4, (Color){ 70, 85, 110, 255 });

    // Grid & Obstacles
    for (int y = 0; y < g->height; y++) {
        for (int x = 0; x < g->width; x++) {
            Color bg = ((x + y) % 2 == 0) ? (Color){ 32, 40, 52, 255 } : (Color){ 38, 47, 62, 255 };
            DrawRectangle(offsetX + x * cell, offsetY + y * cell, cell, cell, bg);

            if (g->map[y][x] == TILE_OBSTACLE) {
                DrawRectangle(offsetX + x * cell + 2, offsetY + y * cell + 2, cell - 4, cell - 4, (Color){ 110, 115, 128, 255 });
            }
        }
    }

    // Food (Red Apple)
    int fx = offsetX + g->food.x * cell + cell / 2;
    int fy = offsetY + g->food.y * cell + cell / 2;
    DrawCircle(fx, fy, cell * 0.38f, (Color){ 235, 65, 65, 255 });
    DrawRectangle(fx - 1, fy - cell * 0.48f, 3, cell * 0.2f, BROWN);

    // Booster (Golden Circle with B)
    if (g->boosterOnMap) {
        int bx = offsetX + g->boosterPos.x * cell + cell / 2;
        int by = offsetY + g->boosterPos.y * cell + cell / 2;
        DrawCircle(bx, by, cell * 0.40f, GOLD);
        DrawText("B", bx - cell / 6, by - cell / 4, cell / 2, BLACK);
    }

    // Interpolation factor (0.0 -> 1.0)
    float stepInterval = g->baseMoveInterval;
    if (g->speedBoostTimer > 0.0f) {
        stepInterval *= 0.5f;
        if (stepInterval < 0.05f) stepInterval = 0.05f;
    }
    float t = g->moveTimer / stepInterval;
    if (t > 1.0f) t = 1.0f;

    // Snake Body & Head (Smooth Interpolation)
    for (int i = g->length - 1; i >= 0; i--) {
        float interpX = g->prevSnake[i].x + (g->snake[i].x - g->prevSnake[i].x) * t;
        float interpY = g->prevSnake[i].y + (g->snake[i].y - g->prevSnake[i].y) * t;

        float sx = offsetX + interpX * cell;
        float sy = offsetY + interpY * cell;
        Color c = (i == 0) ? (Color){ 90, 240, 110, 255 } : (Color){ 50, 185, 80, 255 };
        DrawRectangleRounded((Rectangle){ sx + 2, sy + 2, (float)(cell - 4), (float)(cell - 4) }, 0.35f, 4, c);

        if (i == 0) {
            int eyeSize = (cell / 7 > 2) ? cell / 7 : 2;
            DrawCircle((int)(sx + cell / 3.0f), (int)(sy + cell / 3.0f), (float)eyeSize, BLACK);
            DrawCircle((int)(sx + (cell * 2.0f) / 3.0f), (int)(sy + cell / 3.0f), (float)eyeSize, BLACK);
        }
    }
}

void drawEndScreen(const GameState *g, int screenW, int screenH, int won) {
    DrawRectangle(0, 0, screenW, screenH, (Color){ 0, 0, 0, 160 });
    const char *title = won ? "YOU WIN!" : "GAME OVER";
    Color titleColor = won ? (Color){ 90, 240, 110, 255 } : (Color){ 245, 80, 80, 255 };

    DrawText(title, screenW / 2 - MeasureText(title, 52) / 2, screenH / 2 - 90, 52, titleColor);
    const char *scoreTxt = TextFormat("Score: %d  |  High Score: %d", g->score, g->highScore);
    DrawText(scoreTxt, screenW / 2 - MeasureText(scoreTxt, 24) / 2, screenH / 2 - 20, 24, WHITE);
    DrawText("Press R / ENTER to Play Again", screenW / 2 - MeasureText("Press R / ENTER to Play Again", 22) / 2, screenH / 2 + 35, 22, YELLOW);
    DrawText("Press M for Map Size Setup", screenW / 2 - MeasureText("Press M for Map Size Setup", 20) / 2, screenH / 2 + 70, 20, LIGHTGRAY);
}