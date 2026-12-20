#include "bullet.h"
#include <math.h>

#define BULLET_SPEED 1000.0f
#define SCREEN_WIDTH 1800
#define SCREEN_HEIGHT 1000

void ShootBullet(Bullet bullets[], Vector2 playerPosition, Vector2 targetPosition)
{
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active)
        {
            float dx = targetPosition.x - playerPosition.x;
            float dy = targetPosition.y - playerPosition.y;

            float length = sqrtf(dx * dx + dy * dy);

            if (length > 0.0f)
            {
                bullets[i].position = playerPosition;
                bullets[i].direction.x = dx / length;
                bullets[i].direction.y = dy / length;
                bullets[i].active = true;
            }

            break;
        }
    }
}

void UpdateBullets(Bullet bullets[], Obstacle obstacles[], float deltaTime)
{
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active)
            continue;

        Vector2 oldPosition = bullets[i].position;

        Vector2 nextPosition = oldPosition;

        nextPosition.x += bullets[i].direction.x * BULLET_SPEED * deltaTime;
        nextPosition.y += bullets[i].direction.y * BULLET_SPEED * deltaTime;

        float dx = nextPosition.x - oldPosition.x;
        float dy = nextPosition.y - oldPosition.y;

        float distance = sqrtf(dx * dx + dy * dy);

        // Check the bullet's path in small steps so it
        // cannot pass through thin obstacles between frames.
        int steps = (int)ceilf(distance / 2.0f);

        if (steps < 1)
            steps = 1;

        bool hitWall = false;

        for (int step = 1; step <= steps; step++)
        {
            float t = (float)step / (float)steps;

            Vector2 checkPosition = {
                oldPosition.x + dx * t,
                oldPosition.y + dy * t
            };

            for (int j = 0; j < MAX_OBSTACLES; j++)
            {
                Rectangle wall = obstacles[j].bounds;

                if (wall.width <= 0 || wall.height <= 0)
                    continue;

                if (CheckCollisionCircleRec(checkPosition, BULLET_RADIUS, wall))
                {
                    hitWall = true;
                    break;
                }
            }

            if (hitWall)
                break;
        }

        if (hitWall)
        {
            bullets[i].active = false;
            continue;
        }

        bullets[i].position = nextPosition;

        // Remove bullets only when they leave the actual game window.
        if (bullets[i].position.x < 0 ||
            bullets[i].position.x > SCREEN_WIDTH ||
            bullets[i].position.y < 0 ||
            bullets[i].position.y > SCREEN_HEIGHT)
        {
            bullets[i].active = false;
        }
    }
}

// Bullet with a glowing tracer streak behind it
void DrawBullets(Bullet bullets[])
{
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active)
            continue;

        Vector2 pos = bullets[i].position;
        Vector2 dir = bullets[i].direction;

        // streak: long faint orange, shorter brighter yellow
        Vector2 tailLong = { pos.x - dir.x * 34.0f, pos.y - dir.y * 34.0f };
        Vector2 tailShort = { pos.x - dir.x * 18.0f, pos.y - dir.y * 18.0f };

        DrawLineEx(tailLong, pos, 4.0f, Fade(ORANGE, 0.25f));
        DrawLineEx(tailShort, pos, 3.0f, Fade(YELLOW, 0.55f));

        // soft glow, bullet, white hot centre
        DrawCircleV(pos, BULLET_RADIUS * 2.4f, Fade(YELLOW, 0.18f));
        DrawCircleV(pos, BULLET_RADIUS, YELLOW);
        DrawCircleV(pos, BULLET_RADIUS * 0.45f, WHITE);
    }
}