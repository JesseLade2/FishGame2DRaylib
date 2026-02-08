// Raylib 2D Fish Game - simple shapes, 600x600
#include "raylib.h"
#include <vector>
#include <cmath>

struct Food {
    Vector2 pos;
    float radius;
    bool alive;
};

struct Enemy {
    Vector2 pos;
    Vector2 vel;
    float radius;
    bool alive;
};

struct KeyItem {
    Vector2 pos;
    float radius;
    bool alive;
};

struct PirateShot {
    float radius;
    float length;
    Vector2 dir;
    bool alive;
};

struct Bubble {
    Vector2 pos;
    Vector2 vel;
    float radius;
    float life;
    float maxLife;
};

static float RandRange(float a, float b) {
    return a + (float)GetRandomValue(0, 10000) / 10000.0f * (b - a);
}

static float Dist(Vector2 a, Vector2 b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

int main() {
    const int screenW = 600;
    const int screenH = 600;
    InitWindow(screenW, screenH, "Fish Eat - Raylib 2D");
    InitAudioDevice();
    SetTargetFPS(60);

    // Textures
    Texture2D bgTex = LoadTexture("sea-giant-waves/18157215.jpg");
    Texture2D fishTex = LoadTexture("fresh-fish-seafood-healthy-icon/99c7f2fe-8ba9-4b3f-b001-b7a14c73b11a.jpg");
    Texture2D sharkTex = LoadTexture("aggressive-great-white-shark-cartoon/gck2_7h24_220317.jpg");
    Texture2D bubbleTex = LoadTexture("bubble/26348.jpg");
    Texture2D foodTex = LoadTexture("food/m6cx_qble_210608.jpg");
    Texture2D keyTex = LoadTexture("key/5833.jpg");
    Texture2D pirateTex = LoadTexture("pirate/xrva_usan_211006.jpg");
    Texture2D mummyTex = LoadTexture("mummy-fish/7400_4_2_05.jpg");

    Vector2 playerPos = {screenW / 2.0f, screenH / 2.0f};
    float playerRadius = 12.0f;
    float playerSpeed = 2.8f;
    float playerAngle = 0.0f;
    float visionRadius = 140.0f;
    bool spotlightEnabled = false;
    bool keyMechanicEnabled = false;
    int score = 0;
    bool gameOver = false;
    bool win = false;
    bool chompPlayed = false;

    int maxFood = 25;
    int maxEnemies = 6;
    float enemySpeedMult = 1.0f;
    bool foodUnlocked = false;
    std::vector<Food> foods;
    std::vector<Enemy> enemies;
    KeyItem keyItem = {};
    std::vector<Bubble> bubbles;
    const int maxBubbles = 200;
    const float bubbleSpawnInterval = 0.06f;
    float bubbleTimer = 0.0f;
    float bubbleSoundTimer = 0.0f;
    PirateShot pirateRod = {};
    const float pirateRodGrowSpeed = 120.0f;
    Vector2 piratePos = {0, 0};
    float pirateRadius = 20.0f;
    bool pirateAlive = true;

    enum GameState { HOME, PLAY, LEVEL_COMPLETE, GAME_OVER, WIN_ALL };
    GameState state = HOME;
    int level = 1;
    const int maxLevel = 50;
    float targetSize = 20.0f;

    // Narrator audio (snippet)
    Music narrator = LoadMusicStream("Narrator.mp3");
    PlayMusicStream(narrator);
    float narratorTime = 0.0f;
    const float narratorSnippet = 3.0f; // seconds

    // Chomp sound
    Sound chomp = LoadSound("chomp.mp3");
    Sound bubbleSound = LoadSound("bubble.mp3");
    Sound keySound = LoadSound("key.mp3");
    Sound gameOverSound = LoadSound("game_over.mp3");
    Sound pirateSound = LoadSound("pirate.mp3");
    Sound ownerSound = LoadSound("owner.mp3");
    Sound stupidSharks = LoadSound("stupid_sharks.mp3");
    Sound soSorry = LoadSound("so_sorry.wav");
    Sound congratsSound = LoadSound("congrats.mp3");
    bool waitSoSorry = false;
    float stupidTimer = 0.0f;
    float stupidLen = 0.0f;
    bool congratsPlayed = false;

    auto ResetLevel = [&]() {
        playerPos = {screenW / 2.0f, screenH / 2.0f};
        playerRadius = 12.0f;
        score = 0;
        gameOver = false;
        win = false;
        congratsPlayed = false;
        foods.clear();
        enemies.clear();
        targetSize = 50.0f + level * 10.0f;
        if (targetSize > 40.0f) targetSize = 40.0f;
        spotlightEnabled = (GetRandomValue(0, 1) == 1);
        keyMechanicEnabled = (GetRandomValue(0, 1) == 1);
        foodUnlocked = !keyMechanicEnabled;

        // progressive difficulty
        enemySpeedMult = 1.0f + (float)level * 0.05f;
        maxEnemies = 6 + level / 5;
        if (maxEnemies > 18) maxEnemies = 18;
        maxFood = 25 - level / 4;
        if (maxFood < 8) maxFood = 8;
        playerSpeed = 2.8f - level * 0.01f;
        if (playerSpeed < 1.8f) playerSpeed = 1.8f;

        for (int i = 0; i < maxFood; i++) {
            Food f;
            f.pos = {RandRange(20, screenW - 20), RandRange(20, screenH - 20)};
            f.radius = 5.0f;
            f.alive = true;
            foods.push_back(f);
        }
        for (int i = 0; i < maxEnemies; i++) {
            Enemy e;
            e.pos = {RandRange(40, screenW - 40), RandRange(40, screenH - 40)};
            e.vel = {RandRange(-1.5f, 1.5f) * enemySpeedMult, RandRange(-1.5f, 1.5f) * enemySpeedMult};
            e.radius = 14.0f;
            e.alive = true;
            enemies.push_back(e);
        }

        keyItem.pos = {RandRange(40, screenW - 40), RandRange(40, screenH - 40)};
        keyItem.radius = 12.0f;
        keyItem.alive = keyMechanicEnabled;

        piratePos = {RandRange(40.0f, (float)screenW - 40.0f), 30.0f};
        pirateRod.length = 0.0f;
        pirateRod.radius = 8.0f;
        pirateRod.dir = {0.0f, 1.0f};
        pirateRod.alive = true;
        pirateAlive = true;
        PlaySound(ownerSound);
        PlaySound(pirateSound);
    };

    ResetLevel();

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (waitSoSorry) {
            stupidTimer += dt;
            if (!IsSoundPlaying(stupidSharks) || (stupidLen > 0.0f && stupidTimer >= stupidLen)) {
                PlaySound(soSorry);
                waitSoSorry = false;
                stupidTimer = 0.0f;
            }
        }
        // update narrator snippet
        if (narrator.stream.buffer) {
            UpdateMusicStream(narrator);
            narratorTime += dt;
            if (narratorTime >= narratorSnippet) {
                StopMusicStream(narrator);
            }
        }

        if (state == HOME) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                ResetLevel();
                state = PLAY;
            }
        } else if (state == PLAY) {
            // movement (WASD + arrows)
            Vector2 move = {0, 0};
            if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) move.y -= 1;
            if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) move.y += 1;
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) move.x -= 1;
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 1;

            if (move.x != 0 || move.y != 0) {
                float len = sqrtf(move.x * move.x + move.y * move.y);
                move.x /= len;
                move.y /= len;
                playerPos.x += move.x * playerSpeed;
                playerPos.y += move.y * playerSpeed;
                playerAngle = atan2f(move.y, -move.x) * -RAD2DEG;

                // bubble trail
                bubbleTimer += dt;
                bubbleSoundTimer += dt;
                while (bubbleTimer >= bubbleSpawnInterval) {
                    bubbleTimer -= bubbleSpawnInterval;
                    if ((int)bubbles.size() > maxBubbles) {
                        bubbles.erase(bubbles.begin());
                    }
                    Vector2 back = { -move.x, -move.y };
                    Vector2 spawn = {
                        playerPos.x + back.x * (playerRadius * 0.6f) + RandRange(-4.0f, 4.0f),
                        playerPos.y + back.y * (playerRadius * 0.6f) + RandRange(-4.0f, 4.0f)
                    };
                    Bubble b;
                    b.pos = spawn;
                    b.vel = { RandRange(-12.0f, 12.0f), RandRange(-32.0f, -12.0f) };
                    b.radius = RandRange(4.0f, 10.0f);
                    b.life = 1.2f;
                    b.maxLife = 1.2f;
                    bubbles.push_back(b);
                }
                if (bubbleSoundTimer >= 0.3f) {
                    PlaySound(bubbleSound);
                    bubbleSoundTimer = 0.0f;
                }
            }

            // clamp to screen
            if (playerPos.x < playerRadius) playerPos.x = playerRadius;
            if (playerPos.y < playerRadius) playerPos.y = playerRadius;
            if (playerPos.x > screenW - playerRadius) playerPos.x = screenW - playerRadius;
            if (playerPos.y > screenH - playerRadius) playerPos.y = screenH - playerRadius;

            // collect key to unlock food
            if (keyMechanicEnabled && keyItem.alive &&
                Dist(playerPos, keyItem.pos) <= playerRadius + keyItem.radius) {
                keyItem.alive = false;
                foodUnlocked = true;
                PlaySound(keySound);
            }

            // eat food
            if (foodUnlocked) {
                for (auto &f : foods) {
                    if (!f.alive) continue;
                    if (Dist(playerPos, f.pos) <= playerRadius + f.radius) {
                        f.alive = false;
                        score += 10;
                        playerRadius += 1.0f;
                    }
                }
            }

            // respawn food if too few alive
            if (foodUnlocked) {
                int aliveCount = 0;
                for (auto &f : foods) if (f.alive) aliveCount++;
                while (aliveCount < maxFood) {
                    Food f;
                    f.pos = {RandRange(20, screenW - 20), RandRange(20, screenH - 20)};
                    f.radius = 5.0f;
                    f.alive = true;
                    foods.push_back(f);
                    aliveCount++;
                }
            }

            // move enemies
            for (auto &e : enemies) {
                if (!e.alive) continue;
                e.pos.x += e.vel.x;
                e.pos.y += e.vel.y;
                if (e.pos.x < e.radius || e.pos.x > screenW - e.radius) e.vel.x *= -1;
                if (e.pos.y < e.radius || e.pos.y > screenH - e.radius) e.vel.y *= -1;

                if (pirateAlive && Dist(e.pos, piratePos) <= e.radius + pirateRadius) {
                    pirateAlive = false;
                    pirateRod.alive = false;
                    PlaySound(stupidSharks);
                    stupidLen = 2.0f; // fallback duration for stupid_sharks
                    stupidTimer = 0.0f;
                    waitSoSorry = true;
                }

                if (Dist(playerPos, e.pos) <= playerRadius + e.radius) {
                    gameOver = true;
                    if (!chompPlayed) {
                        PlaySound(chomp);
                        PlaySound(gameOverSound);
                        chompPlayed = true;
                    }
                    state = GAME_OVER;
                }
            }

            // pirate rod (single, stretches down)
            if (pirateAlive && pirateRod.alive) {
                // aim rod at fish on first frame of growth
                if (pirateRod.length <= 0.01f) {
                    Vector2 d = {playerPos.x - piratePos.x, playerPos.y - piratePos.y};
                    float len = sqrtf(d.x * d.x + d.y * d.y);
                    if (len > 0.01f) {
                        d.x /= len;
                        d.y /= len;
                    } else {
                        d = {0.0f, 1.0f};
                    }
                    pirateRod.dir = d;
                }
                pirateRod.length += pirateRodGrowSpeed * dt;
                if (pirateRod.length > screenH) pirateRod.length = (float)screenH;

                // collision with rod (vertical segment)
                Vector2 a = piratePos;
                Vector2 b = {piratePos.x + pirateRod.dir.x * pirateRod.length,
                             piratePos.y + pirateRod.dir.y * pirateRod.length};
                Vector2 ap = {playerPos.x - a.x, playerPos.y - a.y};
                Vector2 ab = {b.x - a.x, b.y - a.y};
                float ab2 = ab.x * ab.x + ab.y * ab.y;
                float t = (ab2 > 0.0f) ? (ap.x * ab.x + ap.y * ab.y) / ab2 : 0.0f;
                if (t < 0.0f) t = 0.0f;
                if (t > 1.0f) t = 1.0f;
                Vector2 closest = {a.x + ab.x * t, a.y + ab.y * t};
                float dist = Dist(playerPos, closest);
                if (dist <= playerRadius + pirateRod.radius) {
                    gameOver = true;
                    PlaySound(gameOverSound);
                    state = GAME_OVER;
                    pirateRod.alive = false;
                }

                // reset when rod leaves screen or on game over
                if (pirateRod.length >= screenH || state == GAME_OVER) {
                    piratePos = {RandRange(40.0f, (float)screenW - 40.0f), 30.0f};
                    pirateRod.length = 0.0f;
                    pirateRod.alive = true;
                }
            }

            if (playerRadius >= targetSize) {
                state = LEVEL_COMPLETE;
            }
        } else if (state == LEVEL_COMPLETE) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                level++;
                if (level > maxLevel) {
                    state = WIN_ALL;
                    if (!congratsPlayed) {
                        PlaySound(congratsSound);
                        congratsPlayed = true;
                    }
                } else {
                    state = HOME;
                }
            }
        } else if (state == GAME_OVER) {
            if (IsKeyPressed(KEY_R)) {
                state = HOME;
                chompPlayed = false;
            }
        } else if (state == WIN_ALL) {
            if (IsKeyPressed(KEY_S)) {
                char winMsg[] = "Completed level 50!";
                SaveFileText("win_progress.txt", winMsg);
                level = 1;
                state = HOME;
                chompPlayed = false;
                congratsPlayed = false;
            }
        }

        // update bubbles
        for (int i = (int)bubbles.size() - 1; i >= 0; i--) {
            bubbles[i].pos.x += bubbles[i].vel.x * dt;
            bubbles[i].pos.y += bubbles[i].vel.y * dt;
            bubbles[i].life -= dt;
            if (bubbles[i].life <= 0.0f) {
                bubbles.erase(bubbles.begin() + i);
            }
        }

        BeginDrawing();
        ClearBackground((Color){10, 25, 40, 255});
        if (bgTex.id > 0) {
            DrawTexturePro(bgTex,
                           (Rectangle){0, 0, (float)bgTex.width, (float)bgTex.height},
                           (Rectangle){0, 0, (float)screenW, (float)screenH},
                           (Vector2){0, 0}, 0.0f, WHITE);
        }

        // draw bubbles
        for (auto &b : bubbles) {
            float alpha = b.life / b.maxLife;
            if (bubbleTex.id > 0) {
                float size = b.radius * 2.0f;
                DrawTexturePro(bubbleTex,
                               (Rectangle){0, 0, (float)bubbleTex.width, (float)bubbleTex.height},
                               (Rectangle){b.pos.x, b.pos.y, size, size},
                               (Vector2){size / 2.0f, size / 2.0f},
                               0.0f, Fade(WHITE, alpha));
            } else {
                DrawCircleV(b.pos, b.radius, Fade(SKYBLUE, alpha));
            }
        }

        // draw food
        if (foodUnlocked) {
            for (auto &f : foods) {
                if (!f.alive) continue;
                if (foodTex.id > 0) {
                    float size = f.radius * 2.2f;
                    DrawTexturePro(foodTex,
                                   (Rectangle){0, 0, (float)foodTex.width, (float)foodTex.height},
                                   (Rectangle){f.pos.x, f.pos.y, size, size},
                                   (Vector2){size / 2.0f, size / 2.0f}, 0.0f, WHITE);
                } else {
                    DrawCircleV(f.pos, f.radius, GREEN);
                }
            }
        }

        // draw pirate and rod
        if (pirateAlive && pirateTex.id > 0) {
            float pSize = 40.0f;
            DrawTexturePro(pirateTex,
                           (Rectangle){0, 0, (float)pirateTex.width, (float)pirateTex.height},
                           (Rectangle){piratePos.x, piratePos.y, pSize, pSize},
                           (Vector2){pSize / 2.0f, pSize / 2.0f}, 0.0f, WHITE);
        } else if (pirateAlive) {
            DrawCircleV(piratePos, 12.0f, ORANGE);
        }
        if (pirateAlive && pirateRod.alive && pirateRod.length > 0.0f) {
            Vector2 tail = {piratePos.x, piratePos.y};
            Vector2 head = {piratePos.x + pirateRod.dir.x * pirateRod.length,
                            piratePos.y + pirateRod.dir.y * pirateRod.length};
            DrawLineEx(tail, head, pirateRod.radius * 2.0f, (Color){120, 70, 30, 255});
            DrawCircleV(head, pirateRod.radius + 2.0f, (Color){170, 120, 60, 255});
        }

        // draw mummy fish on level 50
        if (state == PLAY && level == maxLevel && mummyTex.id > 0) {
            float mSize = 80.0f;
            DrawTexturePro(mummyTex,
                           (Rectangle){0, 0, (float)mummyTex.width, (float)mummyTex.height},
                           (Rectangle){screenW * 0.5f, screenH * 0.5f, mSize, mSize},
                           (Vector2){mSize / 2.0f, mSize / 2.0f}, 0.0f, WHITE);
        }

        // draw enemies
        for (auto &e : enemies) {
            if (!e.alive) continue;
            if (sharkTex.id > 0) {
                float size = e.radius * 2.0f;
                DrawTexturePro(sharkTex,
                               (Rectangle){0, 0, (float)sharkTex.width, (float)sharkTex.height},
                               (Rectangle){e.pos.x, e.pos.y, size, size},
                               (Vector2){size / 2.0f, size / 2.0f}, 0.0f, WHITE);
            } else {
                DrawCircleV(e.pos, e.radius, RED);
            }
        }

        // draw player fish
        if (fishTex.id > 0) {
            float size = playerRadius * 2.0f;
            DrawTexturePro(fishTex,
                           (Rectangle){0, 0, (float)fishTex.width, (float)fishTex.height},
                           (Rectangle){playerPos.x, playerPos.y, size, size},
                           (Vector2){size / 2.0f, size / 2.0f}, playerAngle, WHITE);
        } else {
            DrawCircleV(playerPos, playerRadius, SKYBLUE);
            DrawCircleV({playerPos.x + playerRadius * 0.4f, playerPos.y - playerRadius * 0.2f}, playerRadius * 0.15f, WHITE);
        }
        DrawCircleLines((int)playerPos.x, (int)playerPos.y, playerRadius + 6.0f, BLACK);

        // draw key
        if (keyMechanicEnabled && keyItem.alive) {
            if (keyTex.id > 0) {
                float size = keyItem.radius * 2.0f;
                DrawTexturePro(keyTex,
                               (Rectangle){0, 0, (float)keyTex.width, (float)keyTex.height},
                               (Rectangle){keyItem.pos.x, keyItem.pos.y, size, size},
                               (Vector2){size / 2.0f, size / 2.0f}, 0.0f, WHITE);
            } else {
                DrawCircleV(keyItem.pos, keyItem.radius, YELLOW);
            }
        }

        // HUD
        DrawText(TextFormat("Score: %d", score), 10, 10, 20, RAYWHITE);
        DrawText(TextFormat("Size: %.1f", playerRadius), 10, 35, 18, RAYWHITE);
        DrawText(TextFormat("Level: %d / %d", level, maxLevel), 10, 55, 18, RAYWHITE);
        DrawText(TextFormat("Target Size: %.1f", targetSize), 10, 75, 18, RAYWHITE);
        if (keyMechanicEnabled) {
            DrawText(TextFormat("Food: %s", foodUnlocked ? "UNLOCKED" : "LOCKED - GET KEY"), 10, 95, 18, YELLOW);
        }
        DrawText("WASD / ARROWS to move", 10, 560, 16, LIGHTGRAY);

        if (state == HOME) {
            DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 160});
            DrawText("FISH GAME 2D", 170, 220, 30, RAYWHITE);
            DrawText(TextFormat("LEVEL %d", level), 245, 260, 22, YELLOW);
            DrawText("Press ENTER to start", 175, 310, 20, RAYWHITE);
        } else if (state == LEVEL_COMPLETE) {
            DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 160});
            DrawText("LEVEL COMPLETE!", 150, 260, 28, YELLOW);
            DrawText("Press ENTER for next", 165, 310, 20, RAYWHITE);
        } else if (state == GAME_OVER) {
            DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 180});
            DrawText("GAME OVER", 180, 260, 40, RED);
            DrawText("Press R to Restart", 185, 320, 20, RAYWHITE);
        } else if (state == WIN_ALL) {
            DrawRectangle(0, 0, screenW, screenH, (Color){0, 0, 0, 180});
            DrawText("YOU BEAT LEVEL 50!", 115, 250, 28, YELLOW);
            DrawText("Press S to save + restart", 115, 290, 20, RAYWHITE);
        }

        if (spotlightEnabled) {
            // spotlight / circular vision mask (hard edge)
            int topH = (int)(playerPos.y - visionRadius);
            int botY = (int)(playerPos.y + visionRadius);
            int leftW = (int)(playerPos.x - visionRadius);
            int rightX = (int)(playerPos.x + visionRadius);
            if (topH > 0) DrawRectangle(0, 0, screenW, topH, (Color){0, 0, 0, 255});
            if (botY < screenH) DrawRectangle(0, botY, screenW, screenH - botY, (Color){0, 0, 0, 255});
            int midY = (int)(playerPos.y - visionRadius);
            int midH = (int)(visionRadius * 2.0f);
            if (midY < 0) { midH += midY; midY = 0; }
            if (midY + midH > screenH) midH = screenH - midY;
            if (leftW > 0 && midH > 0) DrawRectangle(0, midY, leftW, midH, (Color){0, 0, 0, 255});
            if (rightX < screenW && midH > 0) DrawRectangle(rightX, midY, screenW - rightX, midH, (Color){0, 0, 0, 255});
        }

        EndDrawing();
    }

    UnloadTexture(bgTex);
    UnloadTexture(fishTex);
    UnloadTexture(sharkTex);
    UnloadTexture(bubbleTex);
    UnloadTexture(foodTex);
    UnloadTexture(keyTex);
    UnloadTexture(pirateTex);
    UnloadTexture(mummyTex);
    UnloadMusicStream(narrator);
    UnloadSound(chomp);
    UnloadSound(bubbleSound);
    UnloadSound(keySound);
    UnloadSound(gameOverSound);
    UnloadSound(pirateSound);
    UnloadSound(ownerSound);
    UnloadSound(stupidSharks);
    UnloadSound(soSorry);
    UnloadSound(congratsSound);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
