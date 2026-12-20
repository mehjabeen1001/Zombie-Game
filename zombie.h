#ifndef ZOMBIE_H
#define ZOMBIE_H

#include "raylib.h"
#include "obstacle.h"

typedef struct
{
    Vector2 position;
    float radius;
    float speed;
    bool active;
    float health;
    float angle;        // direction the zombie faces (towards the player)
    float walkPhase;    // walking animation phase
    float hitFlash;     // seconds of white "I was shot" flash left
} Zombie;

#define MAX_ZOMBIES 10

void UpdateZombies(
    Zombie zombies[],
    Vector2 playerPosition,
    Obstacle obstacles[],
    float deltaTime
);

void DrawZombies(Zombie zombies[]);

#endif