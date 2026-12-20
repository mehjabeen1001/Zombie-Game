#include "zombie.h"
#include "character.h"
#include <math.h>
#include <float.h>
#include <stdlib.h>

// New hospital screen dimensions
#define SCREEN_WIDTH 1800
#define SCREEN_HEIGHT 1000

// New pathfinding grid
#define GRID_SIZE 20
#define GRID_WIDTH 90
#define GRID_HEIGHT 50
#define TOTAL_CELLS (GRID_WIDTH * GRID_HEIGHT)

// Check whether a grid cell is blocked
static bool IsBlocked(
    int x,
    int y,
    Obstacle obstacles[],
    float radius
)
{
    if (x < 0 || x >= GRID_WIDTH ||
        y < 0 || y >= GRID_HEIGHT)
        return true;

    Vector2 center = {
        x * GRID_SIZE + GRID_SIZE / 2.0f,
        y * GRID_SIZE + GRID_SIZE / 2.0f
    };

    for (int i = 0; i < MAX_OBSTACLES; i++)
    {
        Rectangle r = obstacles[i].bounds;

        if (r.width <= 0 || r.height <= 0)
            continue;

        Rectangle expanded = {
            r.x - radius,
            r.y - radius,
            r.width + radius * 2,
            r.height + radius * 2
        };

        if (CheckCollisionPointRec(center, expanded))
            return true;
    }

    return false;
}

static int GetCell(int x, int y)
{
    return y * GRID_WIDTH + x;
}

// Find the nearest walkable cell
static bool FindNearestWalkableCell(
    int x,
    int y,
    Obstacle obstacles[],
    float radius,
    int *resultX,
    int *resultY
)
{
    for (int range = 0; range <= 8; range++)
    {
        for (int dy = -range; dy <= range; dy++)
        {
            for (int dx = -range; dx <= range; dx++)
            {
                if (abs(dx) != range && abs(dy) != range)
                    continue;

                int nx = x + dx;
                int ny = y + dy;

                if (!IsBlocked(nx, ny, obstacles, radius))
                {
                    *resultX = nx;
                    *resultY = ny;
                    return true;
                }
            }
        }
    }

    return false;
}

// A* pathfinding
static bool FindPath(
    Vector2 start,
    Vector2 target,
    Obstacle obstacles[],
    float radius,
    int zombieIndex,
    Vector2 path[],
    int *pathLength
)
{
    *pathLength = 0;

    int sx = (int)(start.x / GRID_SIZE);
    int sy = (int)(start.y / GRID_SIZE);

    int tx = (int)(target.x / GRID_SIZE);
    int ty = (int)(target.y / GRID_SIZE);

    if (sx < 0) sx = 0;
    if (sx >= GRID_WIDTH) sx = GRID_WIDTH - 1;

    if (sy < 0) sy = 0;
    if (sy >= GRID_HEIGHT) sy = GRID_HEIGHT - 1;

    if (tx < 0) tx = 0;
    if (tx >= GRID_WIDTH) tx = GRID_WIDTH - 1;

    if (ty < 0) ty = 0;
    if (ty >= GRID_HEIGHT) ty = GRID_HEIGHT - 1;

    // Make sure the target is walkable
    if (!FindNearestWalkableCell(
        tx, ty, obstacles, radius, &tx, &ty))
    {
        return false;
    }

    int startCell = GetCell(sx, sy);
    int targetCell = GetCell(tx, ty);

    bool open[TOTAL_CELLS] = {false};
    bool closed[TOTAL_CELLS] = {false};

    float gScore[TOTAL_CELLS];
    float fScore[TOTAL_CELLS];

    int parent[TOTAL_CELLS];

    for (int i = 0; i < TOTAL_CELLS; i++)
    {
        gScore[i] = FLT_MAX;
        fScore[i] = FLT_MAX;
        parent[i] = -1;
    }

    open[startCell] = true;
    gScore[startCell] = 0;

    fScore[startCell] =
        fabsf((float)(tx - sx)) +
        fabsf((float)(ty - sy));

    int dx[8] = {0, 1, 0, -1, 1, 1, -1, -1};
    int dy[8] = {-1, 0, 1, 0, -1, 1, 1, -1};

    while (1)
    {
        int current = -1;
        float bestScore = FLT_MAX;

        for (int i = 0; i < TOTAL_CELLS; i++)
        {
            if (open[i] && !closed[i])
            {
                if (fScore[i] < bestScore)
                {
                    bestScore = fScore[i];
                    current = i;
                }
                else if (fScore[i] == bestScore &&
                         ((i + zombieIndex) % 3 == 0))
                {
                    current = i;
                }
            }
        }

        if (current == -1)
            return false;

        if (current == targetCell)
            break;

        open[current] = false;
        closed[current] = true;

        int cx = current % GRID_WIDTH;
        int cy = current / GRID_WIDTH;

        for (int d = 0; d < 8; d++)
        {
            int nx = cx + dx[d];
            int ny = cy + dy[d];

            if (IsBlocked(nx, ny, obstacles, radius))
                continue;

            // Prevent diagonal movement through walls
            if (d >= 4)
            {
                if (IsBlocked(cx + dx[d], cy,
                              obstacles, radius) ||
                    IsBlocked(cx, cy + dy[d],
                              obstacles, radius))
                {
                    continue;
                }
            }

            int neighbor = GetCell(nx, ny);

            if (closed[neighbor])
                continue;

            float cost = (d < 4) ? 1.0f : 1.414f;
            float tentative = gScore[current] + cost;

            if (!open[neighbor] ||
                tentative < gScore[neighbor])
            {
                parent[neighbor] = current;
                gScore[neighbor] = tentative;

                float heuristic =
                    fabsf((float)(tx - nx)) +
                    fabsf((float)(ty - ny));

                fScore[neighbor] = tentative + heuristic;

                open[neighbor] = true;
            }
        }
    }

    // Reconstruct path
    int reversed[TOTAL_CELLS];
    int count = 0;
    int current = targetCell;

    while (current != startCell &&
           current != -1 &&
           count < TOTAL_CELLS)
    {
        reversed[count++] = current;
        current = parent[current];
    }

    if (current != startCell)
        return false;

    for (int i = count - 1; i >= 0; i--)
    {
        int cell = reversed[i];

        path[*pathLength] = (Vector2){
            (cell % GRID_WIDTH) * GRID_SIZE +
                GRID_SIZE / 2.0f,

            (cell / GRID_WIDTH) * GRID_SIZE +
                GRID_SIZE / 2.0f
        };

        (*pathLength)++;
    }

    return true;
}

// Resolve zombie collision with walls
static void ResolveZombieObstacleCollision(
    Zombie *zombie,
    Obstacle obstacles[]
)
{
    for (int pass = 0; pass < 3; pass++)
    {
        for (int i = 0; i < MAX_OBSTACLES; i++)
        {
            Rectangle wall = obstacles[i].bounds;

            if (wall.width <= 0 || wall.height <= 0)
                continue;

            float closestX = fmaxf(
                wall.x,
                fminf(zombie->position.x,
                      wall.x + wall.width)
            );

            float closestY = fmaxf(
                wall.y,
                fminf(zombie->position.y,
                      wall.y + wall.height)
            );

            float dx = zombie->position.x - closestX;
            float dy = zombie->position.y - closestY;

            float distanceSquared = dx * dx + dy * dy;
            float radius = zombie->radius;

            if (distanceSquared < radius * radius)
            {
                if (distanceSquared > 0.0001f)
                {
                    float distance = sqrtf(distanceSquared);
                    float overlap = radius - distance;

                    zombie->position.x +=
                        (dx / distance) * overlap;

                    zombie->position.y +=
                        (dy / distance) * overlap;
                }
                else
                {
                    float left =
                        zombie->position.x - wall.x;

                    float right =
                        wall.x + wall.width -
                        zombie->position.x;

                    float top =
                        zombie->position.y - wall.y;

                    float bottom =
                        wall.y + wall.height -
                        zombie->position.y;

                    float nearest = left;
                    int direction = 0;

                    if (right < nearest)
                    {
                        nearest = right;
                        direction = 1;
                    }

                    if (top < nearest)
                    {
                        nearest = top;
                        direction = 2;
                    }

                    if (bottom < nearest)
                    {
                        nearest = bottom;
                        direction = 3;
                    }

                    if (direction == 0)
                        zombie->position.x =
                            wall.x - radius;

                    else if (direction == 1)
                        zombie->position.x =
                            wall.x + wall.width + radius;

                    else if (direction == 2)
                        zombie->position.y =
                            wall.y - radius;

                    else
                        zombie->position.y =
                            wall.y + wall.height + radius;
                }
            }
        }
    }
}

// Update zombies
void UpdateZombies(
    Zombie zombies[],
    Vector2 playerPosition,
    Obstacle obstacles[],
    float deltaTime
)
{
    // Remember where every zombie started this frame,
    // so the walking animation can follow the distance moved
    Vector2 startPosition[MAX_ZOMBIES];

    for (int i = 0; i < MAX_ZOMBIES; i++)
    {
        startPosition[i] = zombies[i].position;

        // the white "I was shot" flash fades away
        if (zombies[i].hitFlash > 0.0f)
        {
            zombies[i].hitFlash -= deltaTime;

            if (zombies[i].hitFlash < 0.0f)
                zombies[i].hitFlash = 0.0f;
        }
    }

    // Move zombies using A* pathfinding
    for (int i = 0; i < MAX_ZOMBIES; i++)
    {
        if (!zombies[i].active)
            continue;

        // Zombie always faces the player
        zombies[i].angle = atan2f(
            playerPosition.y - zombies[i].position.y,
            playerPosition.x - zombies[i].position.x
        );

        Vector2 path[TOTAL_CELLS];
        int pathLength = 0;

        bool found = FindPath(
            zombies[i].position,
            playerPosition,
            obstacles,
            zombies[i].radius,
            i,
            path,
            &pathLength
        );

        if (found && pathLength > 0)
        {
            Vector2 target = path[0];

            float dx = target.x - zombies[i].position.x;
            float dy = target.y - zombies[i].position.y;

            float distance = sqrtf(dx * dx + dy * dy);

            float moveDistance = zombies[i].speed *1.03f* deltaTime;

            if (distance <= moveDistance || distance < 0.01f)
            {
                zombies[i].position = target;
            }
            else
            {
                zombies[i].position.x +=
                    (dx / distance) * moveDistance;

                zombies[i].position.y +=
                    (dy / distance) * moveDistance;
            }
        }

        ResolveZombieObstacleCollision(
            &zombies[i], obstacles
        );
    }

    // Keep zombies separated
    for (int i = 0; i < MAX_ZOMBIES; i++)
    {
        if (!zombies[i].active)
            continue;

        for (int j = i + 1; j < MAX_ZOMBIES; j++)
        {
            if (!zombies[j].active)
                continue;

            float dx =
                zombies[j].position.x -
                zombies[i].position.x;

            float dy =
                zombies[j].position.y -
                zombies[i].position.y;

            float distance = sqrtf(dx * dx + dy * dy);

            float minimumDistance =
                zombies[i].radius +
                zombies[j].radius + 4.0f;

            if (distance < minimumDistance)
            {
                if (distance < 0.001f)
                {
                    dx = 1.0f;
                    dy = 0.0f;
                    distance = 1.0f;
                }

                float overlap = minimumDistance - distance;

                float pushX =
                    (dx / distance) * overlap * 0.5f;

                float pushY =
                    (dy / distance) * overlap * 0.5f;

                zombies[i].position.x -= pushX;
                zombies[i].position.y -= pushY;

                zombies[j].position.x += pushX;
                zombies[j].position.y += pushY;
            }
        }
    }

    // Resolve walls again after zombie separation
    for (int i = 0; i < MAX_ZOMBIES; i++)
    {
        if (!zombies[i].active)
            continue;

        ResolveZombieObstacleCollision(
            &zombies[i], obstacles
        );
    }

    // Keep zombies inside the new screen
    for (int i = 0; i < MAX_ZOMBIES; i++)
    {
        if (!zombies[i].active)
            continue;

        if (zombies[i].position.x < zombies[i].radius)
            zombies[i].position.x = zombies[i].radius;

        if (zombies[i].position.x >
            SCREEN_WIDTH - zombies[i].radius)
        {
            zombies[i].position.x =
                SCREEN_WIDTH - zombies[i].radius;
        }

        if (zombies[i].position.y < zombies[i].radius)
            zombies[i].position.y = zombies[i].radius;

        if (zombies[i].position.y >
            SCREEN_HEIGHT - zombies[i].radius)
        {
            zombies[i].position.y =
                SCREEN_HEIGHT - zombies[i].radius;
        }
    }

    // Walking animation: the legs swing in step with the distance moved
    // (a zombie that is stuck behind something stops walking)
    for (int i = 0; i < MAX_ZOMBIES; i++)
    {
        if (!zombies[i].active)
            continue;

        float movedX = zombies[i].position.x - startPosition[i].x;
        float movedY = zombies[i].position.y - startPosition[i].y;

        zombies[i].walkPhase +=
            sqrtf(movedX * movedX + movedY * movedY) * 0.07f;
    }
}

// Draw zombies and their health bars
void DrawZombies(Zombie zombies[])
{
    for (int i = 0; i < MAX_ZOMBIES; i++)
    {
        if (!zombies[i].active)
            continue;

        // 2.5D zombie (see character.h): every zombie gets its own look
        // (the index i picks it), and flashes white when it is shot
        DrawZombieCharacter(
            zombies[i].position,
            zombies[i].radius,
            zombies[i].angle,
            zombies[i].walkPhase,
            i,
            zombies[i].hitFlash
        );

        float barWidth = 40.0f;
        float barHeight = 5.0f;

        float healthPercent =
            zombies[i].health / 150.0f;

        if (healthPercent < 0)
            healthPercent = 0;

        if (healthPercent > 1)
            healthPercent = 1;

        float barX =
            zombies[i].position.x - barWidth / 2;

        // a little higher than before, because the zombie is taller now
        float barY =
            zombies[i].position.y -
            zombies[i].radius - 22;

        DrawRectangle(
            (int)barX,
            (int)barY,
            (int)barWidth,
            (int)barHeight,
            DARKGRAY
        );

        DrawRectangle(
            (int)barX,
            (int)barY,
            (int)(barWidth * healthPercent),
            (int)barHeight,
            RED
        );
    }
}