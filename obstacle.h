#ifndef OBSTACLE_H
#define OBSTACLE_H

#include "raylib.h"

typedef struct
{
    Rectangle bounds;
} Obstacle;

#define MAX_OBSTACLES 200

void InitObstacles(Obstacle obstacles[]);
void DrawObstacles(Obstacle obstacles[]);

#endif