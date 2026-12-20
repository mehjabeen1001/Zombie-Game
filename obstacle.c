// Obstacle.c  --  Hospital level (walls, furniture, floor, decorations)
//
// The layout was traced from the reference photo (about 1600 x 900 pixels).
// Every number in the layout[] table below is in PHOTO pixels and is scaled
// automatically to the 1800 x 1000 game window, so you can nudge any piece
// by looking at the photo and changing its x, y, w, h.
//
// Each entry in layout[] becomes one entry in obstacles[]:
//   bounds = the collision rectangle (player, zombies and bullets all use it)
//   kind   = how DrawObstacles() draws it (wall, bed, chairs, ...)

#include "obstacle.h"
#include <math.h>

// ---------------------------------------------------------------
// Photo -> screen scaling
// ---------------------------------------------------------------
#define PHOTO_W 1600.0f
#define PHOTO_H 900.0f
#define SX (1800.0f / PHOTO_W)
#define SY (1000.0f / PHOTO_H)
#define PX(v) ((v) * SX)
#define PY(v) ((v) * SY)

// Height of the visible "front face" of a wall (the 2.5D effect)
#define WALL_FRONT_MAX 58.0f

// Low-light mood. LEVEL_DIM = how much the whole level is darkened,
// LEVEL_VIGNETTE = how much darker the screen edges get.
// 0.0 = off, bigger = darker. (Characters are not dimmed.)
#define LEVEL_DIM      0.18f
#define LEVEL_VIGNETTE 0.34f

// Flickering lights: 1 = on, 0 = off (lights stay steady)
#define LIGHT_FLICKER     1

// Only TWO lamps ever flicker. Every other lamp stays on.
//
//   Light A = the wall lamp nearest the emergency ward (red bed)
//   Light B = a lamp far away from light A (top-left of the hospital)
//
// Timeline:
//   - the game starts, both lamps are ON
//   - after FLICKER_FIRST_DELAY (6 s)  light A blinks for 3 s
//   - FLICKER_B_DELAY (15 s) after light A started, light B blinks for 3 s
//   - the whole thing then repeats every FLICKER_INTERVAL (40 s):
//     A, then B 15 s later, then A, then B ... forever
//   (see LAMP_STAYS_OFF below for what a lamp does between its turns)
//
// FLICKER_LAMP_A / FLICKER_LAMP_B = the lamp's place in lampSpots[] below
//                                   (A = 7 emergency lamp, B = 0 top-left)
// FLICKER_LENGTH      = seconds a lamp flickers
// FLICKER_INTERVAL    = seconds from one flicker of the SAME lamp to its next
// FLICKER_B_DELAY     = seconds from light A's flicker to light B's flicker
//                       (make it smaller to make B come sooner)
// FLICKER_FIRST_DELAY = seconds after the game starts before the first one
//
// FLICKER_RADIUS   = size of the dark patch around a flickering lamp (pixels)
// FLICKER_DARKNESS = how dark that patch gets (0 - 255)
//                    (the patch is a HALF circle below the lamp)
//                    (raise it for a stronger flicker, lower it for softer)
#define FLICKER_LAMP_A          7
#define FLICKER_LAMP_B          0
#define FLICKER_LENGTH          3.0f
#define FLICKER_INTERVAL        40.0f
#define FLICKER_B_DELAY         15.0f
#define FLICKER_FIRST_DELAY     6.0f

// Blink speed: how many seconds one dark or one light flash lasts
// (smaller = faster blinking)
#define FLICKER_STEP            0.12f

// What the lamp does AFTER its seconds of flickering:
//   0 = it goes back to normal (ON) until its next turn
//   1 = it goes OFF and stays off until its next turn
#define LAMP_STAYS_OFF          0

#define FLICKER_RADIUS    230.0f
#define FLICKER_DARKNESS  120.0f

// FLICKER_LIGHT = how bright the warm LIGHT half circle is (0 - 255) on the
// light steps of the blink. Raise it so the light is as strong as the dark.
#define FLICKER_LIGHT     120.0f

// ---------------------------------------------------------------
// Colours
// ---------------------------------------------------------------
#define C_OUTSIDE     (Color){ 18, 20, 26, 255 }
#define C_FLOOR       (Color){ 228, 198, 178, 255 }
#define C_FLOOR_LIGHT (Color){ 238, 210, 188, 255 }
#define C_GRID        (Color){ 208, 176, 156, 255 }
#define C_CARPET      (Color){ 148, 140, 142, 255 }
#define C_WALL_TOP    (Color){ 158, 166, 188, 255 }
#define C_WALL_EDGE   (Color){ 198, 206, 226, 255 }
#define C_WALL_FRONT  (Color){ 208, 222, 230, 255 }
#define C_WALL_TEAL   (Color){ 40, 138, 152, 255 }
#define C_OUTLINE     (Color){ 30, 40, 60, 140 }

// ---------------------------------------------------------------
// Level layout
// ---------------------------------------------------------------
typedef enum
{
    K_WALL = 0,
    K_BLOCKER,   // invisible: keeps people on the lit walkway outside
    K_BED,
    K_REDBED,
    K_DESK,
    K_CHAIRS,
    K_TABLE,
    K_CABINET,
    K_COUNTER,
    K_BOXES,
    K_MACHINE
} Kind;

typedef struct
{
    float x, y, w, h;
    Kind kind;
} Piece;

static const Piece layout[] =
{
    // ----- outer walls -----
    { 40,   18, 1550,  80, K_WALL },   // north wall
    { 20,   18,   42, 740, K_WALL },   // west wall
    { 1545, 18,   45, 740, K_WALL },   // east wall
    { 20,  752,  562,  80, K_WALL },   // south wall (left)
    { 582, 676,   38, 175, K_WALL },   // entrance pillar (left)
    { 620, 745,  115,  87, K_WALL },   // beside the entrance (left)
    { 880, 745,   92,  87, K_WALL },   // beside the entrance (right)
    { 972, 672,   36, 178, K_WALL },   // entrance pillar (right)
    { 1008, 752, 582,  80, K_WALL },   // south wall (right)

    // ----- invisible blockers beside the outside walkway -----
    { 0,   832,  665,  70, K_BLOCKER },
    { 930, 832,  670,  70, K_BLOCKER },

    // ----- top-left rooms -----
    { 350,  18,   28, 114, K_WALL },   // wall between room 1 and room 2
    { 548,  18,   27, 267, K_WALL },   // right wall of the carpet room
    { 505, 205,   70,  80, K_WALL },   // block (right of the carpet room door)
    { 345, 205,   80,  80, K_WALL },   // block (left of the carpet room door)

    // ----- top-middle room and reception wall -----
    { 640,  18,   28, 117, K_WALL },   // left wall of bed room
    { 975,  18,   30, 117, K_WALL },   // right wall of bed room
    { 640, 205,  453,  80, K_WALL },   // RECEPTION wall

    // ----- top-right rooms -----
    { 1275, 18,   37, 267, K_WALL },   // wall between supply room and right room
    { 1205, 205, 105,  80, K_WALL },   // block under that wall
    { 1385, 300, 165,  80, K_WALL },   // wall above the emergency room

    // ----- west side rooms -----
    { 40,  238,  222,  62, K_WALL },   // room A back wall
    { 232, 238,   30,  70, K_WALL },   // room A end wall
    { 38,  400,  224,  77, K_WALL },   // room B back wall
    { 228, 400,   32,  77, K_WALL },   // room B end wall

    // ----- bottom-left bed room -----
    { 40,  555,  365,  55, K_WALL },   // back wall
    { 375, 555,   30, 108, K_WALL },   // end wall

    // ----- centre-left structure -----
    { 340, 418,  215,  58, K_WALL },   // top wall
    { 340, 418,   22,  94, K_WALL },   // left end
    { 515, 418,   40, 180, K_WALL },   // right wall
    { 512, 522,  136,  76, K_WALL },   // bottom-right block

    // ----- centre-right wall -----
    { 955, 520,  270,  80, K_WALL },

    // ----- storage room (bottom right) -----
    { 1300, 505, 250,  65, K_WALL },   // back wall
    { 1300, 505,  35, 105, K_WALL },   // left wall (door gap below it)
    { 1312, 700,  32,  52, K_WALL },   // small pillar by the south wall

    // ----- beds -----
    { 100, 135, 105, 80, K_BED },
    { 760, 100, 110, 55, K_BED },
    { 1425, 130, 95, 85, K_BED },
    { 78,  655, 108, 85, K_BED },
    { 447, 100,  78, 48, K_BED },
    { 1440, 405, 92, 68, K_REDBED },   // emergency bed

    // ----- reception desk, waiting area -----
    { 712, 292, 213, 62, K_DESK },
    { 710, 440, 195, 55, K_CHAIRS },
    { 468, 695,  78, 55, K_CHAIRS },
    { 1122, 695, 92, 55, K_CHAIRS },
    { 740, 500, 120, 48, K_TABLE },

    // ----- cabinets, counters, machines, boxes -----
    { 82,   98,  52, 32, K_CABINET },
    { 205,  98,  62, 32, K_COUNTER },
    { 725,  98,  28, 35, K_CABINET },
    { 876,  98,  28, 35, K_CABINET },
    { 1010, 98,  62, 50, K_CABINET },
    { 1075, 98, 150, 30, K_COUNTER },
    { 178, 300,  52, 44, K_CABINET },
    { 430, 478,  85, 38, K_CABINET },
    { 1000, 552, 50, 55, K_CABINET },
    { 195, 695,  40, 48, K_COUNTER },
    { 285, 612,  38, 82, K_MACHINE },
    { 1340, 572, 48, 75, K_BOXES },
    { 1428, 592, 52, 56, K_BOXES },
    { 1352, 705, 32, 44, K_BOXES },
    { 1400, 705, 135, 45, K_COUNTER }
};

#define PIECE_COUNT ((int)(sizeof(layout) / sizeof(layout[0])))

// What each obstacles[i] is (same index as obstacles[])
static Kind kinds[MAX_OBSTACLES];

// ---------------------------------------------------------------
// Build the level
// ---------------------------------------------------------------
void InitObstacles(Obstacle obstacles[])
{
    for (int i = 0; i < MAX_OBSTACLES; i++)
    {
        obstacles[i].bounds = (Rectangle){ 0, 0, 0, 0 };
        kinds[i] = K_WALL;
    }

    int count = PIECE_COUNT;

    if (count > MAX_OBSTACLES)
        count = MAX_OBSTACLES;

    for (int i = 0; i < count; i++)
    {
        obstacles[i].bounds = (Rectangle){
            PX(layout[i].x),
            PY(layout[i].y),
            PX(layout[i].w),
            PY(layout[i].h)
        };

        kinds[i] = layout[i].kind;
    }
}

// ---------------------------------------------------------------
// Small drawing helpers
// ---------------------------------------------------------------
static Rectangle PR(float x, float y, float w, float h)
{
    return (Rectangle){ PX(x), PY(y), PX(w), PY(h) };
}

static unsigned char Clamp255(float v)
{
    if (v < 0.0f) return 0;
    if (v > 255.0f) return 255;
    return (unsigned char)v;
}

// Make a colour lighter (f > 1) or darker (f < 1)
static Color Shade(Color c, float f)
{
    return (Color){ Clamp255(c.r * f), Clamp255(c.g * f),
                    Clamp255(c.b * f), c.a };
}

// Box: lit top, darker front, and a side face on the side that faces
// the screen centre (this "lean" is what gives the 2.5D feeling)
static void DrawBox(Rectangle r, Color top, Color front, float frontH)
{
    if (frontH > r.height)
        frontH = r.height;

    float topH = r.height - frontH;
    float centre = PX(PHOTO_W) * 0.5f;
    float side = fminf(6.0f, r.width * 0.25f);

    DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)topH,
                           Shade(top, 1.18f), top);

    DrawRectangleGradientV((int)r.x, (int)(r.y + topH),
                           (int)r.width, (int)frontH,
                           front, Shade(front, 0.72f));

    // side face
    if (r.x + r.width <= centre)
    {
        DrawRectangleGradientH((int)(r.x + r.width - side), (int)r.y,
                               (int)side, (int)topH,
                               Shade(front, 1.0f), Shade(front, 0.7f));
    }
    else if (r.x >= centre)
    {
        DrawRectangleGradientH((int)r.x, (int)r.y, (int)side, (int)topH,
                               Shade(front, 0.7f), Shade(front, 1.0f));
    }

    DrawRectangle((int)r.x, (int)(r.y + topH), (int)r.width, 2,
                  Shade(front, 0.55f));

    DrawRectangle((int)r.x, (int)r.y, (int)r.width, 1,
                  Shade(top, 1.4f));

    DrawRectangleLinesEx(r, 1.0f, C_OUTLINE);
}

// Wall: lit top face, a side face (the one facing the screen centre,
// white at the top fading to teal at the base) and a front face.
static void DrawWallBlock(Rectangle r)
{
    float front = fminf(WALL_FRONT_MAX, r.height * 0.66f);
    float topH = r.height - front;

    // Which side face can the camera see? The one facing the centre.
    float centre = PX(PHOTO_W) * 0.5f;
    float side = 0.0f;
    int faceEast = 0;

    if (r.x + r.width <= centre)
    {
        side = fminf(14.0f, r.width * 0.4f);
        faceEast = 1;
    }
    else if (r.x >= centre)
    {
        side = fminf(14.0f, r.width * 0.4f);
        faceEast = 0;
    }

    float topX = r.x;
    float topW = r.width - side;

    if (side > 0.0f && !faceEast)
        topX = r.x + side;

    // top face, lighter at the far edge, with a bright rim
    DrawRectangleGradientV((int)topX, (int)r.y, (int)topW, (int)topH,
                           C_WALL_EDGE, C_WALL_TOP);
    DrawRectangle((int)topX, (int)r.y, (int)topW, 2,
                  Shade(C_WALL_EDGE, 1.08f));

    // side face
    if (side > 0.0f)
    {
        if (faceEast)
        {
            DrawRectangleGradientH((int)(r.x + r.width - side), (int)r.y,
                                   (int)side, (int)topH,
                                   Shade(C_WALL_FRONT, 0.92f),
                                   Shade(C_WALL_TEAL, 0.8f));

            DrawRectangle((int)(r.x + r.width - side), (int)r.y, 1,
                          (int)topH, Shade(C_WALL_TOP, 0.55f));
        }
        else
        {
            DrawRectangleGradientH((int)r.x, (int)r.y, (int)side,
                                   (int)topH,
                                   Shade(C_WALL_TEAL, 0.8f),
                                   Shade(C_WALL_FRONT, 0.92f));

            DrawRectangle((int)(r.x + side) - 1, (int)r.y, 1,
                          (int)topH, Shade(C_WALL_TOP, 0.55f));
        }
    }

    // front face
    Rectangle f = { r.x, r.y + topH, r.width, front };
    float split = front * 0.45f;

    DrawRectangleGradientV((int)f.x, (int)f.y, (int)f.width, (int)split,
                           Shade(C_WALL_FRONT, 1.04f),
                           Shade(C_WALL_FRONT, 0.86f));

    DrawRectangleGradientV((int)f.x, (int)(f.y + split),
                           (int)f.width, (int)(front - split),
                           Shade(C_WALL_TEAL, 1.12f),
                           Shade(C_WALL_TEAL, 0.68f));

    // dark crease where the top face meets the front face
    DrawRectangle((int)f.x, (int)f.y, (int)f.width, 2,
                  Shade(C_WALL_TOP, 0.55f));

    // panel seams
    for (float seam = f.x + 64.0f; seam < f.x + f.width - 8.0f; seam += 64.0f)
    {
        DrawRectangle((int)seam, (int)f.y + 2, 1, (int)front - 2,
                      (Color){ 0, 0, 0, 40 });
    }

    // baseboard
    DrawRectangle((int)f.x, (int)(f.y + front - 5), (int)f.width, 5,
                  Shade(C_WALL_TEAL, 0.5f));

    DrawRectangleLinesEx(r, 1.0f, C_OUTLINE);
}

// Side face on the side that faces the screen centre (the 2.5D "lean")
static void DrawLeanSide(Rectangle r, float h, float w, Color lit, Color dark)
{
    float centre = PX(PHOTO_W) * 0.5f;

    if (r.x + r.width <= centre)
    {
        DrawRectangleGradientH((int)(r.x + r.width - w), (int)r.y,
                               (int)w, (int)h, lit, dark);
    }
    else if (r.x >= centre)
    {
        DrawRectangleGradientH((int)r.x, (int)r.y, (int)w, (int)h,
                               dark, lit);
    }
}

// Hospital bed: raised metal frame on legs and wheels (floor visible under
// it), side rail bars, thick mattress, blanket draped over the front with
// folds, a puffy pillow, a raised guard rail with posts, and a tall headboard.
static void DrawBed(Rectangle r, Color blanket)
{
    const float rail = 16.0f;   // frame + legs at the front
    const float mat = 13.0f;    // visible mattress thickness
    const float legH = 5.0f;    // legs under the frame
    Color steel = { 150, 158, 172, 255 };
    Color sheet = { 224, 212, 238, 255 };

    float bodyH = r.height - rail;
    float frameH = rail - legH;

    // dark floor under the bed (between the legs)
    DrawRectangle((int)(r.x + 2), (int)(r.y + bodyH + frameH),
                  (int)(r.width - 4), (int)legH, (Color){ 0, 0, 0, 120 });

    // metal frame at the front
    DrawRectangleGradientV((int)r.x, (int)(r.y + bodyH), (int)r.width,
                           (int)frameH, steel, Shade(steel, 0.45f));
    DrawRectangle((int)r.x, (int)(r.y + bodyH), (int)r.width, 2,
                  Shade(steel, 1.3f));

    // vertical bars on the frame
    for (float bx = r.x + 10.0f; bx < r.x + r.width - 8.0f; bx += 9.0f)
    {
        DrawRectangle((int)bx, (int)(r.y + bodyH + 3), 2, (int)(frameH - 5),
                      Shade(steel, 0.55f));
    }

    // legs and round wheels
    DrawRectangle((int)(r.x + 8), (int)(r.y + bodyH + frameH), 4, 3,
                  Shade(steel, 0.5f));
    DrawRectangle((int)(r.x + r.width - 12), (int)(r.y + bodyH + frameH), 4, 3,
                  Shade(steel, 0.5f));
    DrawCircleV((Vector2){ r.x + 10, r.y + r.height - 2.5f }, 3.2f,
                (Color){ 28, 30, 38, 255 });
    DrawCircleV((Vector2){ r.x + r.width - 10, r.y + r.height - 2.5f }, 3.2f,
                (Color){ 28, 30, 38, 255 });
    DrawCircleV((Vector2){ r.x + 10, r.y + r.height - 2.5f }, 1.2f,
                (Color){ 120, 124, 136, 255 });
    DrawCircleV((Vector2){ r.x + r.width - 10, r.y + r.height - 2.5f }, 1.2f,
                (Color){ 120, 124, 136, 255 });

    // mattress front (its thickness) with a dark seam under it
    DrawRectangleGradientV((int)(r.x + 2), (int)(r.y + bodyH - mat),
                           (int)(r.width - 4), (int)mat,
                           (Color){ 238, 234, 246, 255 },
                           (Color){ 160, 152, 182, 255 });
    DrawRectangle((int)(r.x + 2), (int)(r.y + bodyH - 1),
                  (int)(r.width - 4), 1, (Color){ 100, 94, 124, 255 });

    // mattress top, with a lit far edge
    Rectangle t = { r.x + 2, r.y + 2, r.width - 4, bodyH - mat - 2 };

    DrawRectangleGradientV((int)t.x, (int)t.y, (int)t.width, (int)t.height,
                           Shade(sheet, 1.10f), Shade(sheet, 0.86f));
    DrawRectangle((int)t.x, (int)t.y, (int)t.width, 1,
                  (Color){ 255, 255, 255, 190 });

    // blanket with a folded edge
    Rectangle b = { t.x + t.width * 0.40f, t.y, t.width * 0.60f, t.height };

    DrawRectangleGradientV((int)b.x, (int)b.y, (int)b.width, (int)b.height,
                           Shade(blanket, 1.18f), Shade(blanket, 0.82f));
    DrawRectangle((int)b.x, (int)b.y, 9, (int)b.height,
                  Shade(blanket, 1.4f));
    DrawRectangle((int)(b.x + 9), (int)b.y, 1, (int)b.height,
                  Shade(blanket, 0.6f));
    DrawRectangle((int)(b.x + b.width * 0.55f), (int)b.y, 1,
                  (int)b.height, Shade(blanket, 0.7f));

    // soft wrinkles on the blanket (light and shade)
    DrawEllipse((int)(b.x + b.width * 0.35f), (int)(t.y + t.height * 0.35f),
                b.width * 0.18f, 3.0f, (Color){ 255, 255, 255, 40 });
    DrawEllipse((int)(b.x + b.width * 0.70f), (int)(t.y + t.height * 0.65f),
                b.width * 0.16f, 3.0f, (Color){ 0, 0, 0, 40 });

    // blanket hanging down over the front of the mattress, with folds
    float hang = mat * 0.85f;

    DrawRectangleGradientV((int)b.x, (int)(t.y + t.height),
                           (int)b.width, (int)hang,
                           Shade(blanket, 0.8f), Shade(blanket, 0.42f));

    for (float fx = b.x + 12.0f; fx < b.x + b.width - 4.0f; fx += 12.0f)
    {
        DrawRectangle((int)fx, (int)(t.y + t.height), 1, (int)hang,
                      (Color){ 0, 0, 0, 70 });
        DrawRectangle((int)fx + 1, (int)(t.y + t.height), 1, (int)hang,
                      Shade(blanket, 1.25f));
    }

    // puffy pillow: shadow, thick front, top, crease and highlight
    Rectangle pl = { t.x + 6, t.y + 5, t.width * 0.22f, t.height - 12 };

    DrawRectangleRounded(
        (Rectangle){ pl.x + 3, pl.y + 5, pl.width, pl.height },
        0.35f, 8, (Color){ 0, 0, 0, 80 });

    DrawRectangleRounded(
        (Rectangle){ pl.x, pl.y + 3, pl.width, pl.height },
        0.35f, 8, (Color){ 180, 182, 206, 255 });

    DrawRectangleRounded(pl, 0.35f, 8, (Color){ 246, 246, 252, 255 });

    DrawRectangleRounded(
        (Rectangle){ pl.x + 3, pl.y + 3, pl.width - 8, pl.height * 0.3f },
        0.5f, 8, (Color){ 255, 255, 255, 210 });

    DrawRectangle((int)(pl.x + 4), (int)(pl.y + pl.height * 0.55f),
                  (int)(pl.width - 8), 1, (Color){ 190, 192, 214, 200 });

    // raised guard rail along the front: tube, posts and its shadow
    float tubeY = t.y + t.height - 5.0f;
    float tubeX = r.x + 8.0f;
    float tubeW = r.width - 16.0f;

    DrawRectangle((int)tubeX, (int)(tubeY + 5), (int)tubeW, 2,
                  (Color){ 0, 0, 0, 70 });

    DrawRectangle((int)(r.x + 10), (int)tubeY, 3, (int)(mat + 5),
                  Shade(steel, 0.7f));
    DrawRectangle((int)(r.x + r.width - 14), (int)tubeY, 3, (int)(mat + 5),
                  Shade(steel, 0.7f));

    DrawRectangleGradientV((int)tubeX, (int)tubeY, (int)tubeW, 5,
                           Shade(steel, 1.3f), Shade(steel, 0.6f));
    DrawRectangle((int)tubeX, (int)tubeY, (int)tubeW, 1,
                  (Color){ 255, 255, 255, 170 });

    // headboard (left end): tall panel with a bright cap
    DrawRectangleGradientH((int)r.x, (int)(r.y - 4), 7, (int)(bodyH + 4),
                           Shade(steel, 1.15f), Shade(steel, 0.5f));
    DrawRectangle((int)r.x, (int)(r.y - 4), 7, 2, Shade(steel, 1.5f));

    // footboard (right end), lower than the headboard
    DrawRectangleGradientH((int)(r.x + r.width - 4), (int)(r.y + 3), 4,
                           (int)(bodyH - 3), Shade(steel, 0.85f),
                           Shade(steel, 0.5f));

    DrawLeanSide((Rectangle){ r.x, r.y, r.width, bodyH }, bodyH, 6,
                 Shade(steel, 0.9f), Shade(steel, 0.5f));

    DrawRectangleLinesEx(r, 1.0f, C_OUTLINE);
}

// Emergency stretcher: raised steel frame on legs and wheels (floor visible
// under it), thick white pad, red blanket draped over the front with folds,
// a puffy pillow, a raised guard rail, and a tall push handle at the right.
static void DrawStretcher(Rectangle r)
{
    const float rail = 16.0f;   // frame + legs at the front
    const float pad = 11.0f;    // visible thickness of the pad
    const float legH = 5.0f;    // legs under the frame
    Color steel = { 170, 176, 188, 255 };
    Color red = { 205, 35, 45, 255 };

    float bodyH = r.height - rail;
    float frameH = rail - legH;

    // dark floor under the stretcher (between the legs)
    DrawRectangle((int)(r.x + 2), (int)(r.y + bodyH + frameH),
                  (int)(r.width - 4), (int)legH, (Color){ 0, 0, 0, 125 });

    // steel frame at the front, with a lit top edge
    DrawRectangleGradientV((int)r.x, (int)(r.y + bodyH), (int)r.width,
                           (int)frameH, Shade(steel, 0.9f), Shade(steel, 0.4f));
    DrawRectangle((int)r.x, (int)(r.y + bodyH), (int)r.width, 2,
                  Shade(steel, 1.3f));

    // vertical bars on the frame
    for (float bx = r.x + 12.0f; bx < r.x + r.width - 10.0f; bx += 10.0f)
    {
        DrawRectangle((int)bx, (int)(r.y + bodyH + 3), 2, (int)(frameH - 5),
                      Shade(steel, 0.5f));
    }

    // legs and round wheels
    DrawRectangle((int)(r.x + 12), (int)(r.y + bodyH + frameH), 4, 3,
                  Shade(steel, 0.5f));
    DrawRectangle((int)(r.x + r.width - 16), (int)(r.y + bodyH + frameH), 4, 3,
                  Shade(steel, 0.5f));
    DrawCircleV((Vector2){ r.x + 14, r.y + r.height - 2.5f }, 3.6f,
                (Color){ 26, 28, 34, 255 });
    DrawCircleV((Vector2){ r.x + r.width - 14, r.y + r.height - 2.5f }, 3.6f,
                (Color){ 26, 28, 34, 255 });
    DrawCircleV((Vector2){ r.x + 14, r.y + r.height - 2.5f }, 1.3f,
                (Color){ 130, 134, 146, 255 });
    DrawCircleV((Vector2){ r.x + r.width - 14, r.y + r.height - 2.5f }, 1.3f,
                (Color){ 130, 134, 146, 255 });

    // pad thickness (front face) with a dark seam under it
    DrawRectangleGradientV((int)(r.x + 2), (int)(r.y + bodyH - pad),
                           (int)(r.width - 4), (int)pad,
                           (Color){ 232, 238, 246, 255 },
                           (Color){ 150, 160, 180, 255 });
    DrawRectangle((int)(r.x + 2), (int)(r.y + bodyH - 1),
                  (int)(r.width - 4), 1, (Color){ 92, 100, 124, 255 });

    // pad top, with a lit far edge
    Rectangle t = { r.x + 2, r.y + 2, r.width - 4, bodyH - pad - 2 };

    DrawRectangleGradientV((int)t.x, (int)t.y, (int)t.width, (int)t.height,
                           (Color){ 240, 244, 250, 255 },
                           (Color){ 205, 214, 228, 255 });
    DrawRectangle((int)t.x, (int)t.y, (int)t.width, 1,
                  (Color){ 255, 255, 255, 200 });

    // red blanket with a white fold
    Rectangle b = { t.x + t.width * 0.34f, t.y, t.width * 0.66f, t.height };

    DrawRectangleGradientV((int)b.x, (int)b.y, (int)b.width, (int)b.height,
                           Shade(red, 1.2f), Shade(red, 0.75f));
    DrawRectangle((int)b.x, (int)b.y, 8, (int)b.height,
                  (Color){ 245, 245, 250, 255 });
    DrawRectangle((int)(b.x + 8), (int)b.y, 2, (int)b.height,
                  (Color){ 0, 0, 0, 60 });
    DrawRectangle((int)(b.x + b.width * 0.5f), (int)b.y, 1, (int)b.height,
                  Shade(red, 0.6f));

    // soft wrinkles on the blanket (light and shade)
    DrawEllipse((int)(b.x + b.width * 0.35f), (int)(t.y + t.height * 0.30f),
                b.width * 0.18f, 3.5f, (Color){ 255, 255, 255, 45 });
    DrawEllipse((int)(b.x + b.width * 0.72f), (int)(t.y + t.height * 0.62f),
                b.width * 0.16f, 3.5f, (Color){ 0, 0, 0, 55 });
    DrawEllipse((int)(b.x + b.width * 0.55f), (int)(t.y + t.height * 0.82f),
                b.width * 0.12f, 2.5f, (Color){ 255, 255, 255, 35 });

    // red blanket hanging down over the front of the pad, with folds
    float hang = pad * 0.9f;

    DrawRectangleGradientV((int)b.x, (int)(t.y + t.height),
                           (int)b.width, (int)hang,
                           Shade(red, 0.8f), Shade(red, 0.4f));

    for (float fx = b.x + 12.0f; fx < b.x + b.width - 4.0f; fx += 12.0f)
    {
        DrawRectangle((int)fx, (int)(t.y + t.height), 1, (int)hang,
                      (Color){ 0, 0, 0, 80 });
        DrawRectangle((int)fx + 1, (int)(t.y + t.height), 1, (int)hang,
                      Shade(red, 1.2f));
    }

    // puffy pillow: shadow, thick front, top and a highlight
    Rectangle pl = { t.x + 5, t.y + 6, t.width * 0.2f, t.height - 12 };

    DrawRectangleRounded(
        (Rectangle){ pl.x + 3, pl.y + 5, pl.width, pl.height },
        0.35f, 8, (Color){ 0, 0, 0, 80 });
    DrawRectangleRounded(
        (Rectangle){ pl.x, pl.y + 3, pl.width, pl.height },
        0.35f, 8, (Color){ 186, 190, 210, 255 });
    DrawRectangleRounded(pl, 0.35f, 8, (Color){ 250, 250, 255, 255 });
    DrawRectangleRounded(
        (Rectangle){ pl.x + 3, pl.y + 3, pl.width - 8, pl.height * 0.3f },
        0.5f, 8, (Color){ 255, 255, 255, 210 });

    // raised guard rail along the front: tube, posts and its shadow
    float tubeY = t.y + t.height - 5.0f;
    float tubeX = r.x + 10.0f;
    float tubeW = r.width - 24.0f;

    DrawRectangle((int)tubeX, (int)(tubeY + 5), (int)tubeW, 2,
                  (Color){ 0, 0, 0, 80 });

    DrawRectangle((int)(r.x + 12), (int)tubeY, 3, (int)(pad + 5),
                  Shade(steel, 0.7f));
    DrawRectangle((int)(r.x + r.width - 22), (int)tubeY, 3, (int)(pad + 5),
                  Shade(steel, 0.7f));

    DrawRectangleGradientV((int)tubeX, (int)tubeY, (int)tubeW, 5,
                           Shade(steel, 1.3f), Shade(steel, 0.6f));
    DrawRectangle((int)tubeX, (int)tubeY, (int)tubeW, 1,
                  (Color){ 255, 255, 255, 180 });

    // push handle at the right end: tall bar with a bright cap
    DrawRectangleGradientH((int)(r.x + r.width - 8), (int)(r.y - 4), 7,
                           (int)(bodyH + 4), Shade(steel, 1.1f),
                           Shade(steel, 0.5f));
    DrawRectangle((int)(r.x + r.width - 8), (int)(r.y - 4), 7, 2,
                  Shade(steel, 1.5f));

    // head end (left): a lower rail
    DrawRectangleGradientH((int)r.x, (int)(r.y + 1), 5, (int)(bodyH - 1),
                           Shade(steel, 1.1f), Shade(steel, 0.5f));

    DrawLeanSide((Rectangle){ r.x, r.y, r.width, bodyH }, bodyH, 6,
                 Shade(steel, 0.9f), Shade(steel, 0.45f));

    DrawRectangleLinesEx(r, 1.0f, C_OUTLINE);
}

// Reception desk: wooden front panel, counter top, monitor on a stand
static void DrawDesk(Rectangle r)
{
    Color wood = { 214, 158, 94, 255 };
    float frontH = 24.0f;
    float topH = r.height - frontH;

    // front panel with vertical grooves
    DrawRectangleGradientV((int)r.x, (int)(r.y + topH), (int)r.width,
                           (int)frontH, Shade(wood, 0.85f),
                           Shade(wood, 0.5f));

    for (float g = r.x + 40.0f; g < r.x + r.width - 10.0f; g += 40.0f)
    {
        DrawRectangle((int)g, (int)(r.y + topH + 4), 2, (int)frontH - 8,
                      Shade(wood, 0.4f));
    }

    // counter top (wood rim + white laminate)
    Rectangle top = { r.x, r.y, r.width, topH + 6 };

    DrawRectangleRounded(top, 0.3f, 10, Shade(wood, 1.12f));

    DrawRectangleRounded(
        (Rectangle){ top.x + 8, top.y + 8, top.width - 16, top.height - 22 },
        0.3f, 10, (Color){ 238, 241, 247, 255 });

    // monitor with stand
    float mx = r.x + r.width / 2;

    DrawRectangle((int)(mx - 4), (int)(r.y + 26), 8, 8,
                  (Color){ 60, 64, 76, 255 });
    DrawRectangle((int)(mx - 17), (int)(r.y + 8), 34, 20,
                  (Color){ 26, 30, 40, 255 });
    DrawRectangle((int)(mx - 14), (int)(r.y + 10), 28, 14,
                  (Color){ 74, 130, 190, 255 });

    // keyboard, papers
    DrawRectangle((int)(mx - 14), (int)(r.y + 34), 28, 6,
                  (Color){ 200, 204, 214, 255 });
    DrawRectangle((int)(r.x + 30), (int)(r.y + 18), 28, 18,
                  (Color){ 250, 250, 252, 255 });
    DrawRectangle((int)(r.x + r.width - 62), (int)(r.y + 20), 24, 16,
                  (Color){ 250, 250, 252, 255 });

    DrawLeanSide((Rectangle){ r.x, r.y, r.width, topH }, topH, 7,
                 Shade(wood, 0.95f), Shade(wood, 0.55f));

    DrawRectangleLinesEx(r, 1.0f, C_OUTLINE);
}

// Waiting-room chairs: backrest, cushion, seat front and side, armrests,
// legs, cross bar and a shadow on the floor under every chair
static void DrawChairs(Rectangle r)
{
    int n = (int)(r.width / 38.0f + 0.5f);

    if (n < 1)
        n = 1;

    float cw = r.width / n;
    Color blue = { 38, 92, 205, 255 };
    Color metal = { 150, 156, 170, 255 };

    for (int i = 0; i < n; i++)
    {
        Rectangle c = { r.x + i * cw + 2, r.y, cw - 4, r.height };

        float backH = c.height * 0.36f;
        float seatH = c.height * 0.32f;
        float frontH = c.height * 0.14f;
        float legH = c.height - backH - seatH - frontH;

        // shadow on the floor
        DrawEllipse((int)(c.x + c.width / 2), (int)(c.y + c.height),
                    c.width * 0.55f, 3.5f, (Color){ 0, 0, 0, 80 });

        // legs: dark body with a lit edge
        DrawRectangle((int)(c.x + 3), (int)(c.y + c.height - legH), 4,
                      (int)legH, Shade(metal, 0.65f));
        DrawRectangle((int)(c.x + 3), (int)(c.y + c.height - legH), 1,
                      (int)legH, Shade(metal, 1.1f));
        DrawRectangle((int)(c.x + c.width - 7), (int)(c.y + c.height - legH),
                      4, (int)legH, Shade(metal, 0.65f));
        DrawRectangle((int)(c.x + c.width - 7), (int)(c.y + c.height - legH),
                      1, (int)legH, Shade(metal, 1.1f));

        // cross bar between the legs
        DrawRectangle((int)(c.x + 4), (int)(c.y + c.height - legH * 0.5f),
                      (int)(c.width - 8), 2, Shade(metal, 0.5f));

        // backrest: rounded back, lit top edge, thick darker bottom edge
        DrawRectangleRounded((Rectangle){ c.x, c.y, c.width, backH },
                             0.3f, 6, Shade(blue, 0.8f));
        DrawRectangle((int)(c.x + 3), (int)(c.y + 2), (int)(c.width - 6), 2,
                      Shade(blue, 1.45f));
        DrawRectangle((int)(c.x + 2), (int)(c.y + backH - 3),
                      (int)(c.width - 4), 3, Shade(blue, 0.5f));

        // seat cushion with a lit front edge
        DrawRectangleGradientV((int)(c.x + 2), (int)(c.y + backH),
                               (int)(c.width - 4), (int)seatH,
                               Shade(blue, 1.3f), blue);
        DrawRectangle((int)(c.x + 2), (int)(c.y + backH),
                      (int)(c.width - 4), 1, Shade(blue, 1.6f));

        // seat front face (its thickness)
        DrawRectangleGradientV((int)(c.x + 2),
                               (int)(c.y + backH + seatH),
                               (int)(c.width - 4), (int)frontH,
                               Shade(blue, 0.7f), Shade(blue, 0.45f));

        // seat side face (the side that faces the screen centre)
        DrawLeanSide((Rectangle){ c.x + 2, c.y + backH, c.width - 4,
                                  seatH + frontH },
                     seatH + frontH, 4, Shade(blue, 0.95f),
                     Shade(blue, 0.45f));

        // armrests with a lit top
        DrawRectangle((int)(c.x - 1), (int)(c.y + backH - 2), 3,
                      (int)(seatH + frontH + 2), metal);
        DrawRectangle((int)(c.x + c.width - 2), (int)(c.y + backH - 2), 3,
                      (int)(seatH + frontH + 2), metal);
        DrawRectangle((int)(c.x - 2), (int)(c.y + backH - 3), 5, 2,
                      Shade(metal, 1.3f));
        DrawRectangle((int)(c.x + c.width - 3), (int)(c.y + backH - 3), 5, 2,
                      Shade(metal, 1.3f));
    }
}

// Wooden table: top with wood grain, front apron, legs, things on top
static void DrawTable(Rectangle r)
{
    Color wood = { 200, 130, 68, 255 };
    float leg = 10.0f;
    float apron = 12.0f;
    float topH = r.height - leg - apron;

    // legs
    DrawRectangle((int)(r.x + 6), (int)(r.y + r.height - leg), 8,
                  (int)leg, Shade(wood, 0.4f));
    DrawRectangle((int)(r.x + r.width - 14), (int)(r.y + r.height - leg), 8,
                  (int)leg, Shade(wood, 0.4f));

    // front apron
    DrawRectangleGradientV((int)r.x, (int)(r.y + topH), (int)r.width,
                           (int)apron, Shade(wood, 0.8f), Shade(wood, 0.5f));

    // table top + grain
    DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)topH,
                           Shade(wood, 1.22f), wood);

    for (int i = 1; i < 4; i++)
    {
        DrawRectangle((int)(r.x + 8), (int)(r.y + i * topH / 4.0f),
                      (int)(r.width - 16), 1, Shade(wood, 0.82f));
    }

    DrawRectangle((int)r.x, (int)r.y, (int)r.width, 1, Shade(wood, 1.5f));
    DrawRectangle((int)r.x, (int)(r.y + topH), (int)r.width, 2,
                  Shade(wood, 0.45f));

    // magazines and a cup
    DrawRectangle((int)(r.x + 16), (int)(r.y + 6), 30, 16,
                  (Color){ 242, 242, 247, 255 });
    DrawRectangle((int)(r.x + 22), (int)(r.y + 9), 30, 16,
                  (Color){ 205, 55, 55, 255 });
    DrawCircleV((Vector2){ r.x + r.width - 26, r.y + 14 }, 6,
                (Color){ 245, 245, 250, 255 });

    DrawLeanSide((Rectangle){ r.x, r.y, r.width, topH }, topH, 6,
                 Shade(wood, 1.0f), Shade(wood, 0.55f));

    DrawRectangleLinesEx(r, 1.0f, C_OUTLINE);
}

// Cardboard box: taped top flaps, shaded front with a label
static void DrawBoxes(Rectangle r)
{
    Color card = { 206, 160, 102, 255 };
    float frontH = fminf(r.height * 0.4f, 34.0f);
    float topH = r.height - frontH;

    // top face with flaps and tape
    DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)topH,
                           Shade(card, 1.16f), card);
    DrawRectangle((int)r.x, (int)(r.y + topH * 0.5f - 1), (int)r.width, 2,
                  Shade(card, 0.65f));
    DrawRectangle((int)r.x, (int)(r.y + topH * 0.5f - 5), (int)r.width, 10,
                  (Color){ 234, 216, 170, 200 });

    // front face
    DrawRectangleGradientV((int)r.x, (int)(r.y + topH), (int)r.width,
                           (int)frontH, Shade(card, 0.82f),
                           Shade(card, 0.58f));
    DrawRectangle((int)r.x, (int)(r.y + topH), (int)r.width, 2,
                  Shade(card, 0.45f));

    // shipping label
    Rectangle lb = { r.x + r.width * 0.18f, r.y + topH + frontH * 0.25f,
                     r.width * 0.42f, frontH * 0.5f };

    DrawRectangleRec(lb, (Color){ 244, 244, 248, 255 });
    DrawRectangle((int)(lb.x + 3), (int)(lb.y + 3), (int)(lb.width - 6), 2,
                  (Color){ 80, 84, 96, 255 });
    DrawRectangle((int)(lb.x + 3), (int)(lb.y + 8), (int)(lb.width * 0.6f),
                  2, (Color){ 80, 84, 96, 255 });

    // red "fragile" mark
    DrawRectangle((int)(r.x + r.width * 0.68f), (int)(lb.y + 2), 8, 8,
                  (Color){ 200, 40, 40, 255 });

    DrawLeanSide((Rectangle){ r.x, r.y, r.width, topH }, topH, 6,
                 Shade(card, 0.9f), Shade(card, 0.55f));

    DrawRectangleLinesEx(r, 1.0f, C_OUTLINE);
}

// Wooden cabinet: lit top, door panels with handles
static void DrawCabinet(Rectangle r)
{
    Color wood = { 158, 112, 66, 255 };
    float frontH = fminf(30.0f, r.height * 0.6f);
    float topH = r.height - frontH;

    DrawBox(r, wood, Shade(wood, 0.78f), frontH);

    Rectangle f = { r.x + 3, r.y + topH + 4, r.width - 6, frontH - 7 };

    DrawRectangleLinesEx(f, 1.0f, Shade(wood, 0.45f));

    if (f.width > 36.0f)
    {
        DrawRectangle((int)(f.x + f.width / 2), (int)f.y, 1, (int)f.height,
                      Shade(wood, 0.4f));
        DrawRectangle((int)(f.x + f.width / 2 - 5), (int)(f.y + f.height / 2 - 3),
                      3, 6, (Color){ 220, 214, 196, 255 });
        DrawRectangle((int)(f.x + f.width / 2 + 3), (int)(f.y + f.height / 2 - 3),
                      3, 6, (Color){ 220, 214, 196, 255 });
    }
    else
    {
        DrawRectangle((int)(f.x + f.width - 8), (int)(f.y + f.height / 2 - 3),
                      3, 6, (Color){ 220, 214, 196, 255 });
    }
}

// Steel medical counter: drawers on the front, supplies on top
static void DrawCounter(Rectangle r)
{
    Color steel = { 134, 162, 168, 255 };
    float frontH = fminf(24.0f, r.height * 0.55f);
    float topH = r.height - frontH;

    DrawBox(r, steel, Shade(steel, 0.66f), frontH);

    // drawers
    DrawRectangle((int)(r.x + 3), (int)(r.y + topH + frontH * 0.5f),
                  (int)(r.width - 6), 1, Shade(steel, 0.35f));
    DrawRectangle((int)(r.x + r.width / 2 - 6), (int)(r.y + topH + 4), 12,
                  2, (Color){ 220, 226, 232, 255 });
    DrawRectangle((int)(r.x + r.width / 2 - 6),
                  (int)(r.y + topH + frontH * 0.5f + 4), 12, 2,
                  (Color){ 220, 226, 232, 255 });

    // supplies on top
    if (r.width > 50.0f && topH > 14.0f)
    {
        DrawRectangle((int)(r.x + 8), (int)(r.y + 5), 22, 10,
                      (Color){ 244, 246, 250, 255 });
        DrawRectangle((int)(r.x + 12), (int)(r.y + 7), 4, 6,
                      (Color){ 60, 150, 90, 255 });
        DrawRectangle((int)(r.x + 20), (int)(r.y + 7), 4, 6,
                      (Color){ 200, 60, 60, 255 });
    }
}

// Triangle that is drawn whichever way the points are listed
static void DrawTri(Vector2 a, Vector2 b, Vector2 c, Color col)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);

    if (cross > 0.0f)
        DrawTriangle(a, c, b, col);
    else
        DrawTriangle(a, b, c, col);
}

// Red crash cart: lit top with a standing monitor, three drawers with
// handles, a side face, wheels and a shadow on the floor
static void DrawMachine(Rectangle r)
{
    Color red = { 205, 62, 70, 255 };
    float frontH = r.height * 0.5f;
    float topH = r.height - frontH;

    // shadow on the floor
    DrawEllipse((int)(r.x + r.width / 2), (int)(r.y + r.height + 1),
                r.width * 0.6f, 3.5f, (Color){ 0, 0, 0, 85 });

    DrawBox(r, red, Shade(red, 0.7f), frontH);

    // monitor: dark body that stands up on the top, with a side and neck
    Rectangle m = { r.x + 5, r.y + 5, r.width - 10, topH * 0.5f };

    DrawRectangle((int)(m.x + m.width / 2 - 4), (int)(m.y + m.height), 8, 4,
                  (Color){ 60, 64, 76, 255 });
    DrawRectangleGradientV((int)m.x, (int)m.y, (int)m.width, (int)m.height,
                           (Color){ 44, 48, 60, 255 },
                           (Color){ 24, 28, 36, 255 });
    DrawRectangle((int)(m.x + m.width), (int)(m.y + 2), 3, (int)m.height,
                  (Color){ 14, 16, 22, 255 });
    DrawRectangle((int)m.x, (int)m.y, (int)m.width, 1,
                  (Color){ 90, 96, 112, 255 });

    // screen with a green heartbeat line and a glare
    DrawRectangle((int)(m.x + 2), (int)(m.y + 2), (int)(m.width - 4),
                  (int)(m.height - 4), (Color){ 24, 28, 36, 255 });
    DrawRectangle((int)(m.x + 3), (int)(m.y + m.height / 2), (int)(m.width - 6),
                  2, (Color){ 80, 230, 120, 255 });
    DrawRectangle((int)(m.x + 3), (int)(m.y + 3), (int)(m.width * 0.4f), 1,
                  (Color){ 255, 255, 255, 70 });

    // defibrillator paddles lying on the top
    DrawRectangleRounded((Rectangle){ r.x + 6, r.y + topH - 11, 10, 6 },
                         0.4f, 4, (Color){ 96, 100, 112, 255 });
    DrawRectangleRounded((Rectangle){ r.x + 19, r.y + topH - 11, 10, 6 },
                         0.4f, 4, (Color){ 96, 100, 112, 255 });
    DrawRectangle((int)(r.x + 7), (int)(r.y + topH - 11), 8, 1,
                  (Color){ 170, 176, 190, 255 });
    DrawRectangle((int)(r.x + 20), (int)(r.y + topH - 11), 8, 1,
                  (Color){ 170, 176, 190, 255 });

    // three drawers: lit top edge, shaded face, dark gap, handle
    float dh = frontH / 3.0f;

    for (int i = 0; i < 3; i++)
    {
        float dy = r.y + topH + i * dh;

        DrawRectangleGradientV((int)(r.x + 3), (int)(dy + 1),
                               (int)(r.width - 6), (int)(dh - 2),
                               Shade(red, 0.88f), Shade(red, 0.62f));
        DrawRectangle((int)(r.x + 3), (int)(dy + 1), (int)(r.width - 6), 1,
                      Shade(red, 1.3f));
        DrawRectangle((int)(r.x + 3), (int)(dy + dh - 1), (int)(r.width - 6),
                      1, Shade(red, 0.3f));

        DrawRectangle((int)(r.x + r.width / 2 - 7), (int)(dy + dh / 2 - 1),
                      14, 3, (Color){ 220, 226, 232, 255 });
        DrawRectangle((int)(r.x + r.width / 2 - 7), (int)(dy + dh / 2 + 2),
                      14, 1, (Color){ 60, 24, 28, 255 });
    }

    // side face of the drawer part
    DrawLeanSide((Rectangle){ r.x, r.y + topH, r.width, frontH }, frontH, 5,
                 Shade(red, 0.9f), Shade(red, 0.4f));

    // wheels with a light centre
    DrawCircleV((Vector2){ r.x + 8, r.y + r.height - 3 }, 4,
                (Color){ 26, 28, 34, 255 });
    DrawCircleV((Vector2){ r.x + r.width - 8, r.y + r.height - 3 }, 4,
                (Color){ 26, 28, 34, 255 });
    DrawCircleV((Vector2){ r.x + 8, r.y + r.height - 3 }, 1.5f,
                (Color){ 120, 124, 136, 255 });
    DrawCircleV((Vector2){ r.x + r.width - 8, r.y + r.height - 3 }, 1.5f,
                (Color){ 120, 124, 136, 255 });
}

// Curtain on a rail: rings, soft folds, scalloped hem, a shadow under the
// rod and a shadow on the floor
static void DrawCurtain(Rectangle r)
{
    Color cloth = { 36, 84, 210, 255 };
    Color rod = { 160, 166, 178, 255 };
    int n = 6;
    float w = r.width / n;

    // shadow the curtain throws on the floor
    DrawEllipse((int)(r.x + r.width / 2 + 4), (int)(r.y + r.height + 2),
                r.width * 0.55f, 5.0f, (Color){ 0, 0, 0, 90 });

    for (int i = 0; i < n; i++)
    {
        Rectangle f = { r.x + i * w, r.y + 4, w, r.height - 4 };

        if (i % 2 == 0)
            DrawRectangleGradientH((int)f.x, (int)f.y, (int)w + 1,
                                   (int)f.height, Shade(cloth, 0.7f),
                                   Shade(cloth, 1.25f));
        else
            DrawRectangleGradientH((int)f.x, (int)f.y, (int)w + 1,
                                   (int)f.height, Shade(cloth, 1.25f),
                                   Shade(cloth, 0.7f));

        // dark crease between folds
        DrawRectangle((int)f.x, (int)f.y, 1, (int)f.height,
                      (Color){ 0, 0, 0, 60 });
    }

    // shadow just under the rod (the pleats)
    DrawRectangleGradientV((int)r.x, (int)(r.y + 4), (int)r.width, 12,
                           (Color){ 0, 0, 0, 90 }, (Color){ 0, 0, 0, 0 });

    // soft hem shadow (as before)
    DrawRectangleGradientV((int)r.x, (int)(r.y + r.height - 10),
                           (int)r.width, 10, (Color){ 0, 0, 0, 0 },
                           (Color){ 0, 0, 0, 90 });

    // scalloped bottom edge: one rounded bump per fold
    for (int i = 0; i < n; i++)
    {
        DrawEllipse((int)(r.x + i * w + w / 2), (int)(r.y + r.height - 2),
                    w / 2, 3.5f, Shade(cloth, (i % 2 == 0) ? 0.6f : 0.8f));
    }

    // rod with a lit top, a dark underside, end caps and rings
    DrawRectangle((int)(r.x - 3), (int)r.y, (int)(r.width + 6), 4, rod);
    DrawRectangle((int)(r.x - 3), (int)r.y, (int)(r.width + 6), 1,
                  Shade(rod, 1.3f));
    DrawRectangle((int)(r.x - 3), (int)(r.y + 3), (int)(r.width + 6), 1,
                  Shade(rod, 0.55f));
    DrawCircleV((Vector2){ r.x - 3, r.y + 2 }, 3, Shade(rod, 1.1f));
    DrawCircleV((Vector2){ r.x + r.width + 3, r.y + 2 }, 3, Shade(rod, 1.1f));

    for (int i = 0; i < n; i++)
    {
        DrawRectangle((int)(r.x + i * w + w / 2 - 1), (int)(r.y + 3), 2, 5,
                      (Color){ 196, 202, 214, 255 });
    }
}

// Soft round glow: a few circles on top of each other, getting smaller,
// so the colour is strongest in the middle and fades towards the edge.
// (Only uses DrawCircleV, so it works with every raylib version.)
static void DrawSoftCircle(float cx, float cy, float radius, Color c)
{
    const int steps = 8;
    unsigned char layerAlpha = (unsigned char)(c.a * 0.2f);

    for (int k = 0; k < steps; k++)
    {
        float rr = radius * (1.0f - (float)k / (float)steps);

        DrawCircleV((Vector2){ cx, cy }, rr,
                    (Color){ c.r, c.g, c.b, layerAlpha });
    }
}

// One ball of leaves with shading: dark lower right, light upper left
static void DrawFoliage(float cx, float cy, float size, Color base, Color light)
{
    DrawCircleV((Vector2){ cx, cy }, size, base);

    // shade on the lower right
    DrawSoftCircle(cx + size * 0.3f, cy + size * 0.35f, size * 0.8f,
                   (Color){ 0, 0, 0, 120 });

    // light on the upper left
    DrawSoftCircle(cx - size * 0.3f, cy - size * 0.35f, size * 0.8f,
                   (Color){ light.r, light.g, light.b, 215 });
}

// Potted plant: tapered round pot (lit on the left, dark on the right),
// soil, round shaded balls of leaves, pointed leaves, and a long shadow on
// the floor
static void DrawPlant(float px, float py)
{
    float x = PX(px);
    float y = PY(py);

    // shadow on the floor (falls to the east, like the furniture shadows)
    DrawEllipse((int)(x + 9), (int)(y + 20), 24.0f, 6.5f,
                (Color){ 0, 0, 0, 85 });

    // rounded bottom edge of the pot
    DrawEllipse((int)x, (int)(y + 19), 7.0f, 2.5f,
                (Color){ 70, 44, 26, 255 });

    // pot body: gets narrower towards the bottom, shaded like a cylinder
    for (int j = 0; j < 13; j++)
    {
        int half = (int)(9.0f - j * 0.28f + 0.5f);
        int yy = (int)(y + 6) + j;

        DrawRectangleGradientH((int)x - half, yy, half, 1,
                               (Color){ 120, 78, 48, 255 },
                               (Color){ 176, 120, 76, 255 });
        DrawRectangleGradientH((int)x, yy, half, 1,
                               (Color){ 176, 120, 76, 255 },
                               (Color){ 78, 50, 30, 255 });
    }

    // rim: thick front edge, top ellipse and dark soil
    DrawRectangleGradientV((int)(x - 11), (int)(y + 4), 22, 4,
                           (Color){ 186, 130, 84, 255 },
                           (Color){ 130, 86, 54, 255 });
    DrawEllipse((int)x, (int)(y + 4), 11.0f, 3.5f,
                (Color){ 186, 130, 84, 255 });
    DrawEllipse((int)x, (int)(y + 4), 8.5f, 2.4f,
                (Color){ 58, 38, 24, 255 });

    // shadow of the leaves falling on the pot
    DrawEllipse((int)x, (int)(y + 7), 12.0f, 3.0f, (Color){ 0, 0, 0, 80 });

    // back leaves
    DrawFoliage(x - 10, y - 4, 10, (Color){ 30, 96, 44, 255 },
                (Color){ 90, 180, 92, 255 });
    DrawFoliage(x + 10, y - 4, 10, (Color){ 30, 96, 44, 255 },
                (Color){ 90, 180, 92, 255 });

    // pointed leaves fanning out (dark base + light edge)
    DrawTri((Vector2){ x - 8, y - 6 }, (Vector2){ x - 1, y - 8 },
            (Vector2){ x - 17, y - 22 }, (Color){ 40, 126, 56, 255 });
    DrawTri((Vector2){ x - 8, y - 6 }, (Vector2){ x - 5, y - 7 },
            (Vector2){ x - 17, y - 22 }, (Color){ 110, 200, 110, 255 });
    DrawTri((Vector2){ x - 3, y - 10 }, (Vector2){ x + 4, y - 10 },
            (Vector2){ x, y - 30 }, (Color){ 64, 160, 76, 255 });
    DrawTri((Vector2){ x - 3, y - 10 }, (Vector2){ x, y - 10 },
            (Vector2){ x, y - 30 }, (Color){ 120, 210, 120, 255 });
    DrawTri((Vector2){ x + 1, y - 8 }, (Vector2){ x + 8, y - 6 },
            (Vector2){ x + 18, y - 22 }, (Color){ 40, 126, 56, 255 });
    DrawTri((Vector2){ x + 1, y - 8 }, (Vector2){ x + 4, y - 7 },
            (Vector2){ x + 18, y - 22 }, (Color){ 110, 200, 110, 255 });

    // middle and front leaves
    DrawFoliage(x, y - 12, 12, (Color){ 56, 148, 68, 255 },
                (Color){ 150, 230, 140, 255 });
    DrawFoliage(x - 4, y, 9, (Color){ 80, 176, 86, 255 },
                (Color){ 170, 240, 160, 255 });
    DrawFoliage(x + 5, y + 1, 8, (Color){ 50, 138, 62, 255 },
                (Color){ 120, 210, 120, 255 });

    // small bright highlights
    DrawCircleV((Vector2){ x - 2, y - 14 }, 4, (Color){ 140, 225, 135, 190 });
    DrawEllipse((int)(x - 10), (int)(y - 8), 4.0f, 2.5f,
                (Color){ 150, 230, 140, 170 });
}

// Small random number generator, so every splash has its own fixed shape
static float Rnd(unsigned int *s)
{
    *s = *s * 1664525u + 1013904223u;
    return (float)((*s >> 8) & 0xFFFF) / 65535.0f;
}

// One blood splash: a lumpy pool in the middle, long pointed streaks that
// shoot outwards (some long, some short) and droplets flying off the ends.
// Drawn twice with the same seed: first dark and lower (thickness),
// then in the real blood colour.
static void DrawSplashShape(float x, float y, float s, float dy,
                            Color col, unsigned int seed)
{
    unsigned int st = seed;
    const float flat = 0.75f;      // the floor is seen at an angle
    const int rays = 13;
    const float twoPi = 6.2832f;
    Vector2 c = { x, y + dy };

    // lumpy pool in the middle
    DrawEllipse((int)c.x, (int)c.y, 14.0f * s, 10.0f * s, col);

    for (int i = 0; i < 5; i++)
    {
        float a = Rnd(&st) * twoPi;
        float d = (6.0f + Rnd(&st) * 6.0f) * s;
        float rr = (4.5f + Rnd(&st) * 4.0f) * s;

        DrawCircleV((Vector2){ c.x + cosf(a) * d,
                               c.y + sinf(a) * d * flat }, rr, col);
    }

    // streaks shooting outwards, each one tapering to a point
    for (int i = 0; i < rays; i++)
    {
        float a = twoPi * i / rays + (Rnd(&st) - 0.5f) * 0.35f;
        float r1 = Rnd(&st);
        float len = (14.0f + r1 * r1 * 26.0f) * s;

        if (i % 3 == 0)
            len += 8.0f * s;

        float bw = (2.2f + Rnd(&st) * 2.8f) * s;

        Vector2 dir = { cosf(a), sinf(a) * flat };
        Vector2 perp = { -sinf(a), cosf(a) * flat };

        Vector2 base = { c.x + dir.x * 6.0f * s, c.y + dir.y * 6.0f * s };
        Vector2 b1 = { base.x + perp.x * bw, base.y + perp.y * bw };
        Vector2 b2 = { base.x - perp.x * bw, base.y - perp.y * bw };
        Vector2 tip = { c.x + dir.x * len, c.y + dir.y * len };

        DrawTri(b1, b2, tip, col);

        // droplet flying off beyond the end of a long streak
        if (len > 26.0f * s)
        {
            float dd = len + (5.0f + Rnd(&st) * 3.0f) * s;
            float dr = (1.6f + Rnd(&st) * 1.6f) * s;

            DrawCircleV((Vector2){ c.x + dir.x * dd, c.y + dir.y * dd },
                        dr, col);
        }
    }

    // a few loose droplets further away
    for (int i = 0; i < 6; i++)
    {
        float a = Rnd(&st) * twoPi;
        float d = (34.0f + Rnd(&st) * 22.0f) * s;
        float dr = (1.1f + Rnd(&st) * 1.5f) * s;

        DrawCircleV((Vector2){ c.x + cosf(a) * d,
                               c.y + sinf(a) * d * flat }, dr, col);
    }
}

static void DrawBlood(float px, float py, float scale)
{
    float x = PX(px);
    float y = PY(py);
    unsigned int seed = (unsigned int)(px * 31.0f + py * 17.0f) + 7u;

    Color dark  = { 100, 14, 20, 215 };    // thick darker edge
    Color c     = { 150, 22, 28, 215 };    // blood colour (unchanged)
    Color shine = { 235, 110, 110, 150 };  // wet shiny spot

    // darker, slightly lower copy first (gives thickness)
    DrawSplashShape(x, y, scale, 2.5f * scale, dark, seed);

    // the real blood splash
    DrawSplashShape(x, y, scale, 0.0f, c, seed);

    // wet shine on the pool
    DrawEllipse((int)(x - 6.0f * scale), (int)(y - 4.0f * scale),
                5.0f * scale, 2.5f * scale, shine);
    DrawEllipse((int)(x + 5.0f * scale), (int)(y + 2.0f * scale),
                2.5f * scale, 1.5f * scale, shine);
}

// Positions of the wall lamps (photo pixels): x, y of each lamp
#define LAMP_COUNT 8

static const float lampSpots[LAMP_COUNT][2] = {
    { 137, 66 }, { 457, 66 }, { 810, 66 }, { 1090, 66 },
    { 1395, 66 }, { 110, 272 }, { 155, 445 }, { 1462, 350 }
};

#if LIGHT_FLICKER
// Brightness of one blink step: even steps are DARK, odd steps are LIGHT,
// like a real tube light: dark - light - dark - light.
// The dark steps are not always the same, so it feels a bit random.
static float FlickerLevel(unsigned int step, int id)
{
    unsigned int h = (step + (unsigned int)id * 7u) * 2654435761u;

    h ^= h >> 15;

    if ((step & 1u) == 1u)
        return 1.0f;                    // light

    if ((h & 1u) == 0u)
        return 0.05f;                   // very dark

    return 0.30f;                       // half dark
}
#endif

// 1 while that lamp is in the middle of its blinking turn (set by LightFlicker)
static int lampBlinking[LAMP_COUNT];

// How bright light number "id" is right now: 1.0 = on, 0.0 = off.
//
// Every lamp is steady and ON, except the two flickering lamps (A and B).
// During its turn a lamp blinks with hard switching (no slow fading):
// dark, light, dark, light ... for FLICKER_LENGTH seconds, then it is
// ON again (or OFF, see LAMP_STAYS_OFF) until its next turn.
static float LightFlicker(int id)
{
#if LIGHT_FLICKER
    // when this lamp's first turn comes (seconds after game start)
    float firstTurn;

    if (id == FLICKER_LAMP_A)
        firstTurn = FLICKER_FIRST_DELAY;
    else if (id == FLICKER_LAMP_B)
        firstTurn = FLICKER_FIRST_DELAY + FLICKER_B_DELAY;
    else
        return 1.0f;                    // every other lamp: always on

    float t = (float)GetTime() - firstTurn;

    lampBlinking[id] = 0;

    // its turn has not come yet: still on
    if (t < 0.0f)
        return 1.0f;

    // each lamp gets a turn every FLICKER_INTERVAL seconds
    float local = fmodf(t, FLICKER_INTERVAL);

    // not flickering any more
    if (local >= FLICKER_LENGTH)
        return LAMP_STAYS_OFF ? 0.0f : 1.0f;

    lampBlinking[id] = 1;

    // hard dark / light switching
    unsigned int step = (unsigned int)(local / FLICKER_STEP);

    return FlickerLevel(step, id);
#else
    (void)id;
    return 1.0f;
#endif
}

// Soft warm light on the floor (a few transparent circles).
// intensity = 1.0 normal, smaller = weaker light (used for flickering)
static void DrawGlow(float px, float py, float radius, float intensity)
{
    Vector2 c = { PX(px), PY(py) };
    Color warm = { 255, 214, 150, 255 };

    for (int k = 0; k < 4; k++)
    {
        DrawCircleV(c, radius * (1.0f - 0.22f * k),
                    Fade(warm, 0.06f * intensity));
    }
}

static void DrawRedCross(float cx, float cy, float r)
{
    DrawCircleV((Vector2){ cx, cy }, r, (Color){ 220, 40, 40, 255 });

    DrawRectangle((int)(cx - r * 0.6f), (int)(cy - r * 0.2f),
                  (int)(r * 1.2f), (int)(r * 0.4f),
                  (Color){ 255, 255, 255, 255 });

    DrawRectangle((int)(cx - r * 0.2f), (int)(cy - r * 0.6f),
                  (int)(r * 0.4f), (int)(r * 1.2f),
                  (Color){ 255, 255, 255, 255 });
}

// ---------------------------------------------------------------
// Floor, carpet, blood, lights, "EMERGENCY" arrow
// ---------------------------------------------------------------
static void DrawFloor(void)
{
    // Dark ground outside the building
    DrawRectangle(0, 0, (int)PX(PHOTO_W), (int)PY(PHOTO_H), C_OUTSIDE);

    // Lit walkway + door mat in front of the entrance
    DrawRectangleRec(PR(665, 745, 265, 155), C_FLOOR_LIGHT);
    DrawRectangleRec(PR(735, 805, 135, 60), (Color){ 52, 54, 60, 255 });

    // Hospital floor with tile lines
    Rectangle fl = PR(40, 90, 1530, 670);

    DrawRectangleRec(fl, C_FLOOR);

    for (float x = fl.x; x < fl.x + fl.width; x += 46.0f)
        DrawRectangle((int)x, (int)fl.y, 1, (int)fl.height, C_GRID);

    for (float y = fl.y; y < fl.y + fl.height; y += 46.0f)
        DrawRectangle((int)fl.x, (int)y, (int)fl.width, 1, C_GRID);

    // Carpet in the top-left room
    DrawRectangleRec(PR(375, 98, 173, 167), C_CARPET);

    // Light pools (the first 8 are the wall lamps, the same order as
    // lampSpots[]; the last one is the entrance light and never flickers)
    static const float glows[][2] = {
        { 150, 140 }, { 470, 140 }, { 825, 140 }, { 1105, 140 },
        { 1410, 140 }, { 150, 335 }, { 190, 505 }, { 1480, 420 },
        { 800, 780 }
    };

    for (int i = 0; i < (int)(sizeof(glows) / sizeof(glows[0])); i++)
        DrawGlow(glows[i][0], glows[i][1], 95.0f, LightFlicker(i));

    // Blood splatters
    static const float blood[][3] = {
        { 290, 205, 1.0f }, { 1120, 182, 1.0f }, { 1088, 373, 1.3f },
        { 1368, 465, 0.8f }, { 715, 650, 1.3f }, { 1110, 645, 1.2f },
        { 1262, 633, 0.8f }
    };

    for (int i = 0; i < (int)(sizeof(blood) / sizeof(blood[0])); i++)
        DrawBlood(blood[i][0], blood[i][1], blood[i][2]);

    // EMERGENCY sign painted on the floor
    Rectangle sign = PR(1190, 405, 195, 38);

    DrawRectangleRec(sign, (Color){ 238, 234, 232, 255 });
    DrawText("EMERGENCY", (int)(sign.x + 8), (int)(sign.y + 8), 22,
             (Color){ 200, 30, 40, 255 });

    // arrow head
    float ax = sign.x + sign.width - 26;
    float ay = sign.y + sign.height / 2;

    DrawTriangle((Vector2){ ax, ay - 11 },
                 (Vector2){ ax, ay + 11 },
                 (Vector2){ ax + 20, ay },
                 (Color){ 200, 30, 40, 255 });
}

// ---------------------------------------------------------------
// Things hanging on walls / standing in front of them
// (drawn after the walls, no collision)
// ---------------------------------------------------------------
static void DrawDecor(void)
{
    // Curtains
    static const float curtains[][4] = {
        { 293, 58, 42, 72 }, { 1310, 60, 46, 92 }, { 340, 602, 52, 92 }
    };

    for (int i = 0; i < (int)(sizeof(curtains) / sizeof(curtains[0])); i++)
    {
        DrawCurtain(PR(curtains[i][0], curtains[i][1],
                       curtains[i][2], curtains[i][3]));
    }

    // Wall lamps (they flicker, and glow a little when bright)
    for (int i = 0; i < LAMP_COUNT; i++)
    {
        float f = LightFlicker(i);
        Rectangle lamp = PR(lampSpots[i][0], lampSpots[i][1], 30, 7);

        // soft halo around the lamp
        DrawRectangleRec((Rectangle){ lamp.x - 4, lamp.y - 3,
                                      lamp.width + 8, lamp.height + 6 },
                         (Color){ 255, 236, 180, (unsigned char)(34.0f * f) });

        DrawRectangleRec(lamp,
                         (Color){ (unsigned char)(255.0f * (0.25f + 0.75f * f)),
                                  (unsigned char)(246.0f * (0.25f + 0.75f * f)),
                                  (unsigned char)(214.0f * (0.25f + 0.75f * f)),
                                  255 });
    }

    // RECEPTION sign on the front of the reception wall
    Rectangle wall = PR(640, 205, 453, 80);
    Rectangle plate = {
        PX(710), wall.y + wall.height - 44, PX(215), 38
    };

    DrawRectangleRounded(plate, 0.3f, 8, (Color){ 222, 228, 236, 255 });

    int textWidth = MeasureText("RECEPTION", 22);

    DrawText("RECEPTION",
             (int)(plate.x + (plate.width - textWidth) / 2),
             (int)(plate.y + 8), 22, (Color){ 40, 44, 56, 255 });

    DrawRedCross(plate.x + 16, plate.y + plate.height / 2, 11);
    DrawRedCross(plate.x + plate.width - 16, plate.y + plate.height / 2, 11);

    // Potted plants
    static const float plants[][2] = {
        { 683, 282 },    // reception, left of the desk
        { 948, 285 },    // reception, right of the desk
        { 240, 205 },    // next to the top-left hospital bed
        { 1528, 485 }    // emergency area
    };

    for (int i = 0; i < (int)(sizeof(plants) / sizeof(plants[0])); i++)
        DrawPlant(plants[i][0], plants[i][1]);
}

// ---------------------------------------------------------------
// Soft shadows on the floor next to walls and furniture
// ---------------------------------------------------------------
static void DrawShadows(Obstacle obstacles[])
{
    for (int i = 0; i < MAX_OBSTACLES; i++)
    {
        Rectangle b = obstacles[i].bounds;

        if (b.width <= 0 || b.height <= 0 || kinds[i] == K_BLOCKER)
            continue;

        float south = (kinds[i] == K_WALL) ? 24.0f : 12.0f;
        float east  = (kinds[i] == K_WALL) ? 16.0f : 8.0f;

        // shadow falling in front of (south of) the object
        DrawRectangleGradientV((int)(b.x + 4), (int)(b.y + b.height),
                               (int)b.width, (int)south,
                               (Color){ 0, 0, 0, 100 },
                               (Color){ 0, 0, 0, 0 });

        // dark contact shadow right where the object touches the floor
        DrawRectangleGradientV((int)b.x, (int)(b.y + b.height),
                               (int)b.width, 5,
                               (Color){ 0, 0, 0, 80 },
                               (Color){ 0, 0, 0, 0 });

        // shadow falling to the east
        DrawRectangleGradientH((int)(b.x + b.width), (int)(b.y + 8),
                               (int)east, (int)b.height,
                               (Color){ 0, 0, 0, 75 },
                               (Color){ 0, 0, 0, 0 });
    }
}

// Soft HALF glow below the lamp, with NO hard edge.
// It is drawn as thin vertical strips. In every strip the colour fades
// smoothly: it starts at zero right under the lamp (so there is no straight
// line at the top), is strongest a little below the lamp, and fades to zero
// again towards the round outer edge (so there is no visible circle line).
// c.a = how strong the colour is at its strongest point.
static void DrawSoftHalfCircle(float cx, float cy, float radius, Color c)
{
    const int strip = 3;           // width of one strip in pixels
    const float ramp = 40.0f;      // how far below the lamp the top fade lasts
    const float power = 1.7f;      // bigger = softer, tighter glow
    const float gain = 1.25f;      // overall strength

    for (int ox = -(int)radius; ox < (int)radius; ox += strip)
    {
        float mid = (float)ox + strip * 0.5f;

        if (fabsf(mid) >= radius)
            continue;

        float colH = sqrtf(radius * radius - mid * mid);

        // sample heights down this strip: 0, then a few steps to the edge
        float ys[7];
        int n = 0;

        ys[n++] = 0.0f;

        if (colH > ramp)
        {
            ys[n++] = ramp * 0.5f;
            ys[n++] = ramp;

            for (int k = 1; k <= 4; k++)
                ys[n++] = ramp + (colH - ramp) * (float)k / 4.0f;
        }
        else
        {
            ys[n++] = colH;
        }

        for (int i = 0; i + 1 < n; i++)
        {
            float alpha[2];

            for (int e = 0; e < 2; e++)
            {
                float y = ys[i + e];
                float d = sqrtf(mid * mid + y * y) / radius;
                float fall = 1.0f - d;

                if (fall < 0.0f)
                    fall = 0.0f;

                float top = y / ramp;

                if (top > 1.0f)
                    top = 1.0f;

                alpha[e] = powf(fall, power) * top * (float)c.a * gain;

                if (alpha[e] > 255.0f)
                    alpha[e] = 255.0f;
            }

            DrawRectangleGradientV((int)(cx + ox), (int)(cy + ys[i]), strip,
                                   (int)(ys[i + 1] - ys[i] + 1.0f),
                                   (Color){ c.r, c.g, c.b, (unsigned char)alpha[0] },
                                   (Color){ c.r, c.g, c.b, (unsigned char)alpha[1] });
        }
    }
}

// Dim the level, darken the screen edges (low-light horror mood), and
// make a big area around a lamp darker while that lamp flickers or is off
static void DrawLowLight(void)
{
    int w = (int)PX(PHOTO_W);
    int h = (int)PY(PHOTO_H);
    int edge = 170;

    unsigned char dim = (unsigned char)(255.0f * LEVEL_DIM);
    unsigned char vig = (unsigned char)(255.0f * LEVEL_VIGNETTE);

    DrawRectangle(0, 0, w, h, (Color){ 0, 0, 0, dim });

    DrawRectangleGradientV(0, 0, w, edge,
                           (Color){ 0, 0, 0, vig }, (Color){ 0, 0, 0, 0 });
    DrawRectangleGradientV(0, h - edge, w, edge,
                           (Color){ 0, 0, 0, 0 }, (Color){ 0, 0, 0, vig });
    DrawRectangleGradientH(0, 0, edge, h,
                           (Color){ 0, 0, 0, vig }, (Color){ 0, 0, 0, 0 });
    DrawRectangleGradientH(w - edge, 0, edge, h,
                           (Color){ 0, 0, 0, 0 }, (Color){ 0, 0, 0, vig });

    // blinking lamp: a HALF circle under the lamp. Dark on the dark steps,
    // warm light on the light steps (so dark and light are balanced)
    for (int i = 0; i < LAMP_COUNT; i++)
    {
        float f = LightFlicker(i);
        float cx = PX(lampSpots[i][0] + 15.0f);
        float cy = PY(lampSpots[i][1]) + 8.0f;

        if (f < 0.98f)
        {
            DrawSoftHalfCircle(cx, cy, FLICKER_RADIUS,
                               (Color){ 0, 0, 0,
                                        (unsigned char)((1.0f - f) * FLICKER_DARKNESS) });
        }
        else if (lampBlinking[i])
        {
            DrawSoftHalfCircle(cx, cy, FLICKER_RADIUS,
                               (Color){ 255, 226, 160,
                                        (unsigned char)FLICKER_LIGHT });
        }
    }
}

// ---------------------------------------------------------------
// Draw the whole level
// ---------------------------------------------------------------
void DrawObstacles(Obstacle obstacles[])
{
    DrawFloor();
    DrawShadows(obstacles);

    // Collect visible obstacles and sort them by their bottom edge,
    // so things lower on the screen are drawn in front (2.5D depth).
    int order[MAX_OBSTACLES];
    int n = 0;

    for (int i = 0; i < MAX_OBSTACLES; i++)
    {
        Rectangle b = obstacles[i].bounds;

        if (b.width <= 0 || b.height <= 0)
            continue;

        if (kinds[i] == K_BLOCKER)
            continue;

        order[n++] = i;
    }

    for (int i = 1; i < n; i++)
    {
        int key = order[i];
        float keyBottom =
            obstacles[key].bounds.y + obstacles[key].bounds.height;

        int j = i - 1;

        while (j >= 0 &&
               obstacles[order[j]].bounds.y +
               obstacles[order[j]].bounds.height > keyBottom)
        {
            order[j + 1] = order[j];
            j--;
        }

        order[j + 1] = key;
    }

    for (int i = 0; i < n; i++)
    {
        int idx = order[i];
        Rectangle r = obstacles[idx].bounds;

        switch (kinds[idx])
        {
            case K_WALL:
                DrawWallBlock(r);
                break;

            case K_BED:
                DrawBed(r, (Color){ 40, 100, 220, 255 });
                break;

            case K_REDBED:
                DrawStretcher(r);
                break;

            case K_DESK:
                DrawDesk(r);
                break;

            case K_CHAIRS:
                DrawChairs(r);
                break;

            case K_TABLE:
                DrawTable(r);
                break;

            case K_CABINET:
                DrawCabinet(r);
                break;

            case K_COUNTER:
                DrawCounter(r);
                break;

            case K_BOXES:
                DrawBoxes(r);
                break;

            case K_MACHINE:
                DrawMachine(r);
                break;

            default:
                break;
        }
    }

    DrawDecor();

    DrawLowLight();
}