#include "raylib.h"
#include <math.h>
#include "bullet.h"
#include "zombie.h"
#include "obstacle.h"
#include "character.h"

// Screen dimensions
#define SCREEN_WIDTH 1800
#define SCREEN_HEIGHT 1000

// Reset all zombies to their starting positions
void ResetZombies(Zombie zombies[])
{
    zombies[0].position = (Vector2){300, 190};    // top-left room
    zombies[1].position = (Vector2){790, 195};    // top-middle room
    zombies[2].position = (Vector2){325, 800};    // bottom-left bed room
    zombies[3].position = (Vector2){1575, 490};   // emergency room

    for (int i = 0; i < 4; i++)
    {
        zombies[i].radius = 18.0f;
        zombies[i].speed = 125.0f;
        zombies[i].health = 150.0f;
        zombies[i].active = true;
        zombies[i].angle = 0.0f;
        zombies[i].walkPhase = 0.0f;
        zombies[i].hitFlash = 0.0f;
    }

    // Keep unused zombie slots inactive
    for (int i = 4; i < MAX_ZOMBIES; i++)
    {
        zombies[i].active = false;
    }
}

int main(void)
{
    // Fixed-size game window
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT,
               "Hospital Zombie Survival");

    SetTargetFPS(60);

    // Player position
    Vector2 player = {900, 680};

    // Player settings
    float playerSpeed = 200.0f;
    float playerRadius = 20.0f;

    // Player walking animation
    float playerWalk = 0.0f;
    bool playerMoving = false;

    // Obstacles
    Obstacle obstacles[MAX_OBSTACLES] = {0};

    InitObstacles(obstacles);

    // Bullets
    Bullet bullets[MAX_BULLETS] = {0};

    // Player health and damage timer
    int playerHealth = 100;
    float damageTimer = 0.0f;

    // Score
    int score = 0;
    bool gameWon = false;

    // Zombies
    Zombie zombies[MAX_ZOMBIES] = {0};

    ResetZombies(zombies);

    while (!WindowShouldClose())
    {
        float deltaTime = GetFrameTime();

        // Muzzle flash and hurt flash fade away
        CharUpdateEffects(deltaTime);

        // Restart game after Game Over
        if ((playerHealth <= 0 || gameWon) &&
            IsKeyPressed(KEY_R))
        {
            playerHealth = 100;
            damageTimer = 0.0f;
            score = 0;
            gameWon = false;

            player = (Vector2){900, 680};
            playerWalk = 0.0f;
            playerMoving = false;

            ResetZombies(zombies);

            // Remove all existing bullets
            for (int i = 0; i < MAX_BULLETS; i++)
            {
                bullets[i].active = false;
            }
        }

        // Gameplay runs only while player is alive
        if (playerHealth > 0 && !gameWon)
        {
            // ---------------- PLAYER MOVEMENT ----------------

            Vector2 movement = {0, 0};

            if (IsKeyDown(KEY_W))
                movement.y -= 1;

            if (IsKeyDown(KEY_S))
                movement.y += 1;

            if (IsKeyDown(KEY_A))
                movement.x -= 1;

            if (IsKeyDown(KEY_D))
                movement.x += 1;

            // Normalize movement
            if (movement.x != 0 || movement.y != 0)
            {
                float length = sqrtf(
                    movement.x * movement.x +
                    movement.y * movement.y
                );

                movement.x /= length;
                movement.y /= length;
            }

            // Walking animation: legs swing only while a key is held
            playerMoving = (movement.x != 0 || movement.y != 0);

            if (playerMoving)
            {
                playerWalk += deltaTime * 11.0f;
            }

            // Save player's current position
            Vector2 oldPlayerPosition = player;

            // Calculate horizontal movement
            player.x += movement.x * playerSpeed * deltaTime;

            // Check horizontal collision
            for (int i = 0; i < MAX_OBSTACLES; i++)
            {
                Rectangle obstacle = obstacles[i].bounds;

                if (obstacle.width <= 0 ||
                    obstacle.height <= 0)
                    continue;

                if (CheckCollisionCircleRec(
                        player, playerRadius, obstacle))
                {
                    player.x = oldPlayerPosition.x;
                    break;
                }
            }

            // Calculate vertical movement
            player.y += movement.y * playerSpeed * deltaTime;

            // Check vertical collision
            for (int i = 0; i < MAX_OBSTACLES; i++)
            {
                Rectangle obstacle = obstacles[i].bounds;

                if (obstacle.width <= 0 ||
                    obstacle.height <= 0)
                    continue;

                if (CheckCollisionCircleRec(
                        player, playerRadius, obstacle))
                {
                    player.y = oldPlayerPosition.y;
                    break;
                }
            }

            // Keep player inside the game screen
            if (player.x < playerRadius)
                player.x = playerRadius;

            if (player.x > SCREEN_WIDTH - playerRadius)
                player.x = SCREEN_WIDTH - playerRadius;

            if (player.y < playerRadius)
                player.y = playerRadius;

            if (player.y > SCREEN_HEIGHT - playerRadius)
                player.y = SCREEN_HEIGHT - playerRadius;

            // ---------------- SHOOTING ----------------

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                // No camera: mouse position is already
                // in the game's screen coordinates
                Vector2 mousePosition = GetMousePosition();

                ShootBullet(bullets, player, mousePosition);

                // muzzle flash on the rifle
                CharFireFlash();
            }

            // Update bullets and zombies
            UpdateBullets(bullets, obstacles, deltaTime);

            UpdateZombies(zombies, player, obstacles, deltaTime);

            // ---------------- BULLET-ZOMBIE COLLISION ----------------

            for (int b = 0; b < MAX_BULLETS; b++)
            {
                if (!bullets[b].active)
                    continue;

                for (int z = 0; z < MAX_ZOMBIES; z++)
                {
                    if (!zombies[z].active)
                        continue;

                    bool bulletHit = CheckCollisionCircles(
                        bullets[b].position,
                        BULLET_RADIUS,
                        zombies[z].position,
                        zombies[z].radius
                    );

                    if (bulletHit)
                    {
                        // Reduce zombie health
                        zombies[z].health -= 15.0f;

                        // white flash on the zombie
                        zombies[z].hitFlash = 0.15f;

                        // One bullet can hit only one zombie
                        bullets[b].active = false;

                        // Check whether zombie is dead
                        if (zombies[z].health <= 0)
                        {
                            zombies[z].health = 0;
                            zombies[z].active = false;

                            // Increase score
                            score += 10;
                        }

                        break;
                    }
                }
            }

            // Count remaining zombies
            int remainingZombies = 0;

            for (int i = 0; i < MAX_ZOMBIES; i++)
            {
                if (zombies[i].active)
                {
                    remainingZombies++;
                }
            }

            if (remainingZombies == 0)
            {
                gameWon = true;
            }

            // Damage cooldown
            if (damageTimer > 0)
            {
                damageTimer -= deltaTime;
            }

            // Prevent negative health
            if (playerHealth <= 0)
            {
                playerHealth = 0;
            }
        }

        // ---------------- PLAYER-ZOMBIE COLLISION ----------------

        int attackingZombies = 0;

        for (int i = 0; i < MAX_ZOMBIES; i++)
        {
            if (zombies[i].active)
            {
                bool collision = CheckCollisionCircles(
                    player,
                    playerRadius,
                    zombies[i].position,
                    zombies[i].radius
                );

                if (collision)
                {
                    attackingZombies++;
                }
            }
        }

        if (attackingZombies > 0 && damageTimer <= 0)
        {
            playerHealth -= attackingZombies * 10;
            damageTimer = 1.0f;

            // red flash on the player
            CharHurtFlash();

            if (playerHealth < 0)
            {
                playerHealth = 0;
            }
        }

        // ---------------- DRAWING ----------------

        BeginDrawing();

        ClearBackground(DARKGRAY);

        // Draw everything directly on the screen.
        // No camera and no BeginMode2D.

        DrawObstacles(obstacles);

        // Player: 2.5D soldier holding a rifle that points at the mouse.
        // (The collision circle is unchanged, only the drawing is new.)
        Vector2 aimMouse = GetMousePosition();

        float aimAngle = atan2f(aimMouse.y - player.y,
                                aimMouse.x - player.x);

        DrawPlayerCharacter(player, playerRadius, aimAngle,
                            playerWalk, playerMoving);

        DrawBullets(bullets);

        DrawZombies(zombies);

        // Player information
        DrawText(
            TextFormat("Health: %d", playerHealth),
            20, 20, 24, RED
        );

        DrawText(
            TextFormat("Score: %d", score),
            20, 40, 24, YELLOW
        );

        DrawText("WASD - MOVE", 20, 60, 24, WHITE);

        DrawText("LEFT CLICK - SHOOT", 20, 80, 24, WHITE);

        // Game Won screen (centered on the 1800 x 1000 window)
        if (gameWon)
        {
            int cy = SCREEN_HEIGHT / 2;

            DrawText(
                "YOU WIN!",
                (SCREEN_WIDTH - MeasureText("YOU WIN!", 40)) / 2,
                cy - 100, 40, GREEN
            );

            DrawText(
                "ALL ZOMBIES ELIMINATED!",
                (SCREEN_WIDTH - MeasureText(
                    "ALL ZOMBIES ELIMINATED!", 25)) / 2,
                cy - 40, 25, WHITE
            );

            // Shows the real score instead of a fixed number
            const char *finalScore = TextFormat("FINAL SCORE: %d", score);

            DrawText(
                finalScore,
                (SCREEN_WIDTH - MeasureText(finalScore, 25)) / 2,
                cy, 25, YELLOW
            );

            DrawText(
                "PRESS R TO RESTART",
                (SCREEN_WIDTH - MeasureText(
                    "PRESS R TO RESTART", 20)) / 2,
                cy + 50, 20, WHITE
            );
        }
        // Game Over screen
        else if (playerHealth <= 0)
        {
            int cy = SCREEN_HEIGHT / 2;

            DrawText(
                "GAME OVER",
                (SCREEN_WIDTH - MeasureText("GAME OVER", 40)) / 2,
                cy - 50, 40, RED
            );

            DrawText(
                "PRESS R TO RESTART",
                (SCREEN_WIDTH - MeasureText(
                    "PRESS R TO RESTART", 20)) / 2,
                cy + 10, 20, WHITE
            );
        }

        EndDrawing();
    }

    CloseWindow();

    return 0;
}