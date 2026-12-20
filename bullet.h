#ifndef BULLET_H
#define BULLET_H

#include "raylib.h"
#include "obstacle.h"

typedef struct
{
    Vector2 position;
    Vector2 direction;
    bool active;
} Bullet;

#define MAX_BULLETS 100
#define BULLET_RADIUS 5.0f

void ShootBullet(Bullet bullets[], Vector2 playerPosition, Vector2 targetPosition);
void UpdateBullets(Bullet bullets[], Obstacle obstacles[], float deltaTime);
void DrawBullets(Bullet bullets[]);

#endif