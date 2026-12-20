

#ifndef CHARACTERS_H
#define CHARACTERS_H

#include "raylib.h"
#include <math.h>

// 1 = soft flashlight beam in front of the player, 0 = no beam
#ifndef CHAR_FLASHLIGHT
#define CHAR_FLASHLIGHT 1
#endif

// ---------------------------------------------------------------
// Effects (muzzle flash, hurt flash)
// ---------------------------------------------------------------
static float gCharMuzzle = 0.0f;   // seconds of muzzle flash left
static float gCharHurt = 0.0f;     // seconds of red hurt flash left

static inline void CharFireFlash(void)
{
    gCharMuzzle = 0.07f;
}

static inline void CharHurtFlash(void)
{
    gCharHurt = 0.35f;
}

static inline void CharUpdateEffects(float dt)
{
    if (gCharMuzzle > 0.0f)
    {
        gCharMuzzle -= dt;

        if (gCharMuzzle < 0.0f)
            gCharMuzzle = 0.0f;
    }

    if (gCharHurt > 0.0f)
    {
        gCharHurt -= dt;

        if (gCharHurt < 0.0f)
            gCharHurt = 0.0f;
    }
}


// Small helpers

static inline unsigned char CharClamp(float v)
{
    if (v < 0.0f) return 0;
    if (v > 255.0f) return 255;
    return (unsigned char)v;
}

// Make a colour lighter (f > 1) or darker (f < 1)
static inline Color CharShade(Color c, float f)
{
    return (Color){ CharClamp(c.r * f), CharClamp(c.g * f),
                    CharClamp(c.b * f), c.a };
}

// Blend colour a towards colour b (t = 0 -> a, t = 1 -> b)
static inline Color CharMix(Color a, Color b, float t)
{
    if (t < 0.0f)
        t = 0.0f;

    if (t > 1.0f)
        t = 1.0f;

    return (Color){ CharClamp(a.r + (b.r - a.r) * t),
                    CharClamp(a.g + (b.g - a.g) * t),
                    CharClamp(a.b + (b.b - a.b) * t),
                    a.a };
}

// Point o moved k steps along direction d
static inline Vector2 CharAdd(Vector2 o, Vector2 d, float k)
{
    return (Vector2){ o.x + d.x * k, o.y + d.y * k };
}

// Triangle that is drawn whichever way the points are listed
static inline void CharTri(Vector2 a, Vector2 b, Vector2 c, Color col)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);

    if (cross > 0.0f)
        DrawTriangle(a, c, b, col);
    else
        DrawTriangle(a, b, c, col);
}

// Soft round glow (a few transparent circles on top of each other)
static inline void CharGlow(Vector2 c, float radius, Color col, float alpha)
{
    for (int k = 0; k < 4; k++)
    {
        DrawCircleV(c, radius * (1.0f - 0.22f * k),
                    Fade(col, alpha * 0.35f));
    }
}

// A bar that starts at "start", points along "deg" and is centred on its
// own axis (thick = how wide it is)
static inline void CharBar(Vector2 start, float deg, float len, float thick,
                           Color col)
{
    DrawRectanglePro((Rectangle){ start.x, start.y, len, thick },
                     (Vector2){ 0.0f, thick * 0.5f }, deg, col);
}

// One leg: shaded trouser, optional knee pad, boot with sole + highlight
static inline void CharLeg(float cx, float topY, float footY, float w,
                           Color pants, Color boot, int kneePad, Color pad)
{
    float bootH = w * 1.0f;
    float legH = footY - topY - bootH;

    if (legH < 1.0f)
        legH = 1.0f;

    DrawRectangleGradientH((int)(cx - w * 0.5f), (int)topY, (int)w, (int)legH,
                           CharShade(pants, 1.25f), CharShade(pants, 0.6f));

    if (kneePad)
    {
        DrawRectangleRounded(
            (Rectangle){ cx - w * 0.5f - 0.5f, topY + legH * 0.42f,
                         w + 1.0f, legH * 0.3f },
            0.4f, 4, pad);
        DrawRectangle((int)(cx - w * 0.5f), (int)(topY + legH * 0.42f),
                      (int)w, 1, CharShade(pad, 1.6f));
    }

    Rectangle b = { cx - w * 0.5f - 1.0f, topY + legH, w + 2.0f, bootH };

    DrawRectangleRounded(b, 0.4f, 4, boot);
    DrawRectangle((int)(b.x + 2), (int)(b.y + 1), (int)(b.width - 4), 1,
                  CharShade(boot, 2.0f));
    DrawRectangle((int)(b.x + 1), (int)(b.y + b.height - 2),
                  (int)(b.width - 2), 2, CharShade(boot, 0.4f));
}



// Arms + rifle (+ muzzle flash). sc = shoulder centre.
static inline void CharPlayerArmsAndGun(Vector2 sc, float s, float aim,
                                        Color jacket, Color skin)
{
    Vector2 dir = { cosf(aim), sinf(aim) };
    float sgn = (dir.x >= 0.0f) ? 1.0f : -1.0f;
    Vector2 up = { dir.y * sgn, -dir.x * sgn };      // "up" side of the gun
    Vector2 down = { -up.x, -up.y };
    float deg = aim * RAD2DEG;
    float downDeg = atan2f(down.y, down.x) * RAD2DEG;

    Color sleeve = CharShade(jacket, 0.85f);
    Color glove = { 40, 40, 46, 255 };

    Vector2 shoulderNear = { sc.x + 9.0f * s * sgn, sc.y };
    Vector2 shoulderFar  = { sc.x - 9.0f * s * sgn, sc.y };

    Vector2 g0 = { sc.x + dir.x * 7.0f * s,
                   sc.y + dir.y * 7.0f * s + 1.5f * s };

    Vector2 handBack  = { sc.x + dir.x * 9.0f * s,
                          sc.y + dir.y * 9.0f * s + 2.0f * s };
    Vector2 handFront = CharAdd(g0, dir, 17.0f * s);

    Color steelDark = { 58, 62, 72, 255 };
    Color steelLite = { 128, 136, 152, 255 };
    Color black = { 26, 28, 34, 255 };
    Color wood = { 96, 66, 46, 255 };

    // far arm (darker, behind the gun)
    DrawLineEx(shoulderFar, handBack, 6.0f * s, CharShade(sleeve, 0.55f));
    DrawLineEx(shoulderFar, handBack, 4.4f * s, CharShade(sleeve, 0.75f));

    // stock
    CharBar(CharAdd(g0, dir, -7.0f * s), deg, 8.5f * s, 4.4f * s, wood);
    CharBar(CharAdd(CharAdd(g0, dir, -7.0f * s), up, 1.4f * s), deg,
            8.5f * s, 1.2f * s, CharShade(wood, 1.5f));

    // grip and magazine (hang below the gun)
    CharBar(CharAdd(CharAdd(g0, dir, 3.0f * s), down, 1.5f * s), downDeg,
            5.5f * s, 3.0f * s, black);
    CharBar(CharAdd(CharAdd(g0, dir, 11.0f * s), down, 1.5f * s), downDeg + 8.0f * sgn,
            8.0f * s, 4.6f * s, CharShade(steelDark, 0.8f));
    CharBar(CharAdd(CharAdd(g0, dir, 11.0f * s), down, 1.5f * s), downDeg + 8.0f * sgn,
            8.0f * s, 1.2f * s, CharShade(steelDark, 1.5f));

    // receiver with a lit top edge
    CharBar(g0, deg, 17.0f * s, 5.6f * s, steelDark);
    CharBar(CharAdd(g0, up, 2.1f * s), deg, 17.0f * s, 1.5f * s, steelLite);

    // handguard, barrel, flash hider
    CharBar(CharAdd(g0, dir, 17.0f * s), deg, 9.0f * s, 4.6f * s,
            (Color){ 88, 94, 108, 255 });
    CharBar(CharAdd(CharAdd(g0, dir, 17.0f * s), up, 1.8f * s), deg,
            9.0f * s, 1.0f * s, steelLite);
    CharBar(CharAdd(g0, dir, 26.0f * s), deg, 7.0f * s, 2.4f * s, black);
    CharBar(CharAdd(g0, dir, 33.0f * s), deg, 3.2f * s, 3.6f * s,
            (Color){ 46, 48, 56, 255 });

    // sight with a red dot
    Vector2 sight = CharAdd(CharAdd(g0, dir, 10.0f * s), up, 3.8f * s);

    CharBar(sight, deg, 5.0f * s, 2.2f * s, black);
    DrawCircleV(CharAdd(CharAdd(sight, dir, 3.6f * s), up, 0.2f * s),
                0.9f * s, (Color){ 255, 50, 50, 255 });

    // near arm on top of the gun, with sleeve cuff and gloved hand
    DrawLineEx(shoulderNear, handFront, 6.2f * s, CharShade(sleeve, 0.6f));
    DrawLineEx(shoulderNear, handFront, 4.6f * s, sleeve);
    DrawLineEx(shoulderNear,
               (Vector2){ shoulderNear.x + (handFront.x - shoulderNear.x) * 0.4f,
                          shoulderNear.y + (handFront.y - shoulderNear.y) * 0.4f },
               1.6f * s, CharShade(sleeve, 1.35f));

    DrawCircleV(handBack, 3.0f * s, CharShade(glove, 0.8f));
    DrawCircleV(handFront, 3.2f * s, glove);
    DrawCircleV((Vector2){ handFront.x - 0.6f * s, handFront.y - 0.8f * s },
                1.1f * s, CharShade(glove, 2.2f));

    // muzzle flash (only for a split second after shooting)
    if (gCharMuzzle > 0.0f)
    {
        Vector2 tip = CharAdd(g0, dir, 36.0f * s);
        Vector2 perp = { -dir.y, dir.x };

        CharGlow(tip, 26.0f * s, (Color){ 255, 190, 70, 255 }, 1.0f);

        CharTri(CharAdd(tip, perp, 4.5f * s), CharAdd(tip, perp, -4.5f * s),
                CharAdd(tip, dir, 17.0f * s), (Color){ 255, 170, 40, 255 });
        CharTri(CharAdd(tip, perp, 2.6f * s), CharAdd(tip, perp, -2.6f * s),
                CharAdd(tip, dir, 11.0f * s), (Color){ 255, 240, 170, 255 });

        // side spikes
        CharTri(CharAdd(tip, dir, 3.0f * s), CharAdd(tip, perp, 11.0f * s),
                CharAdd(tip, dir, 6.0f * s), (Color){ 255, 200, 80, 230 });
        CharTri(CharAdd(tip, dir, 3.0f * s), CharAdd(tip, perp, -11.0f * s),
                CharAdd(tip, dir, 6.0f * s), (Color){ 255, 200, 80, 230 });

        DrawCircleV(tip, 3.0f * s, (Color){ 255, 255, 230, 255 });
    }
}

static inline void DrawPlayerCharacter(Vector2 p, float r, float aim,
                                       float walk, bool moving)
{
    float s = (r / 20.0f) * 1.5f;
    Vector2 dir = { cosf(aim), sinf(aim) };
    float dx = dir.x;
    float dy = dir.y;

    float hurt = gCharHurt / 0.35f;

    if (hurt > 1.0f)
        hurt = 1.0f;

    Color jacket = CharMix(BLUE, RED, hurt * 0.55f);
    Color vest   = CharShade(jacket, 0.55f);
    Color pants  = CharMix((Color){ 44, 52, 80, 255 }, RED, hurt * 0.4f);
    Color boot   = { 30, 28, 34, 255 };
    Color skin   = CharMix((Color){ 238, 190, 150, 255 }, RED, hurt * 0.35f);
    Color helmet = { 30, 40, 70, 255 };
    Color pack   = { 78, 92, 70, 255 };

    float swing = moving ? sinf(walk) : 0.0f;
    float bob = moving ? fabsf(sinf(walk)) * 1.5f * s : 0.0f;

    // breathing when standing still
    float breathe = moving ? 0.0f : sinf((float)GetTime() * 2.5f) * 0.7f * s;

    float feetY = p.y + 17.0f * s;
    float by = p.y - bob - breathe;              // body height line
    float hipY = by + 5.0f * s;
    float lean = dx * 1.2f * s;

    bool facingAway = (dy < -0.35f);

#if CHAR_FLASHLIGHT
    // soft flashlight beam in front of the player
    {
        Vector2 o = CharAdd(p, dir, 22.0f * s);
        Vector2 perp = { -dy, dx };
        static const float len[3] = { 300.0f, 230.0f, 160.0f };
        static const float wid[3] = { 95.0f, 62.0f, 34.0f };
        static const float alp[3] = { 0.045f, 0.05f, 0.06f };

        for (int k = 0; k < 3; k++)
        {
            Vector2 e = CharAdd(o, dir, len[k]);

            CharTri(o, CharAdd(e, perp, wid[k]), CharAdd(e, perp, -wid[k]),
                    Fade((Color){ 255, 240, 190, 255 }, alp[k]));
        }
    }
#endif

    // red glow around the player while hurt
    if (hurt > 0.0f)
        CharGlow((Vector2){ p.x, p.y + 4.0f * s }, 34.0f * s, RED,
                 hurt * 0.7f);

    // shadow on the floor (falls a little to the east like the level)
    DrawEllipse((int)(p.x + 3.0f * s), (int)feetY, 18.0f * s, 6.5f * s,
                Fade(BLACK, 0.32f));
    DrawEllipse((int)(p.x + 2.0f * s), (int)feetY, 12.0f * s, 4.0f * s,
                Fade(BLACK, 0.3f));

    // legs (they swing while walking), with knee pads
    float footL = feetY - fmaxf(0.0f, swing) * 4.0f * s;
    float footR = feetY - fmaxf(0.0f, -swing) * 4.0f * s;

    CharLeg(p.x - 5.0f * s, hipY, footL, 7.0f * s, pants, boot, 1,
            (Color){ 30, 34, 50, 255 });
    CharLeg(p.x + 5.0f * s, hipY, footR, 7.0f * s, pants, boot, 1,
            (Color){ 30, 34, 50, 255 });

    // torso box
    Rectangle t = { p.x - 11.0f * s + lean, by - 13.0f * s,
                    22.0f * s, 20.0f * s };

    // backpack peeking out above the shoulders (seen from the front)
    if (!facingAway)
    {
        DrawRectangleRounded(
            (Rectangle){ t.x + 3.0f * s, t.y - 3.5f * s, t.width - 6.0f * s,
                         9.0f * s },
            0.35f, 5, CharShade(pack, 0.8f));
        DrawRectangle((int)(t.x + 4.0f * s), (int)(t.y - 3.0f * s),
                      (int)(t.width - 8.0f * s), 1, CharShade(pack, 1.5f));
    }

    // torso: darker copy underneath (thickness), jacket, highlight, belt
    DrawRectangleRounded((Rectangle){ t.x, t.y + 3.0f * s, t.width, t.height },
                         0.35f, 6, CharShade(jacket, 0.5f));
    DrawRectangleRounded(t, 0.35f, 6, jacket);
    DrawRectangleRounded(
        (Rectangle){ t.x + 3.0f * s, t.y + 2.0f * s, 6.0f * s, t.height * 0.55f },
        0.5f, 4, Fade(WHITE, 0.22f));

    // belt with a gold buckle
    DrawRectangle((int)t.x, (int)(by + 2.0f * s), (int)t.width, (int)(3.0f * s),
                  (Color){ 28, 30, 38, 255 });
    DrawRectangle((int)(t.x + t.width * 0.5f - 2.0f * s), (int)(by + 2.0f * s),
                  (int)(4.0f * s), (int)(3.0f * s), (Color){ 214, 190, 96, 255 });

    if (!facingAway)
    {
        // tactical vest with three pouches
        Rectangle v = { t.x + 1.5f * s, t.y + 1.0f * s, t.width - 3.0f * s,
                        t.height - 6.0f * s };

        DrawRectangleRounded(v, 0.3f, 5, vest);
        DrawRectangle((int)(v.x + 2.0f * s), (int)(v.y + 1.0f * s),
                      (int)(v.width - 4.0f * s), 1, CharShade(vest, 1.9f));

        for (int i = 0; i < 3; i++)
        {
            Rectangle pouch = { v.x + 2.0f * s + i * 6.2f * s,
                                v.y + v.height * 0.45f, 5.2f * s, 5.0f * s };

            DrawRectangleRounded(pouch, 0.3f, 4, CharShade(vest, 1.45f));
            DrawRectangle((int)pouch.x, (int)pouch.y, (int)pouch.width, 1,
                          CharShade(vest, 2.0f));
            DrawRectangle((int)(pouch.x + pouch.width * 0.5f - 0.5f),
                          (int)pouch.y + 1, 1, (int)(pouch.height * 0.5f),
                          CharShade(vest, 0.5f));
        }
    }

    // shoulder pads
    DrawCircleV((Vector2){ t.x + 1.0f * s, t.y + 3.0f * s }, 4.2f * s,
                CharShade(jacket, 0.62f));
    DrawCircleV((Vector2){ t.x + t.width - 1.0f * s, t.y + 3.0f * s }, 4.2f * s,
                CharShade(jacket, 0.62f));
    DrawCircleV((Vector2){ t.x + 0.2f * s, t.y + 2.0f * s }, 1.6f * s,
                Fade(WHITE, 0.3f));
    DrawCircleV((Vector2){ t.x + t.width - 1.8f * s, t.y + 2.0f * s }, 1.6f * s,
                Fade(WHITE, 0.3f));

    // seen from behind: the backpack covers the back
    if (facingAway)
    {
        Rectangle bp = { t.x + 2.0f * s, t.y + 0.5f * s, t.width - 4.0f * s,
                         t.height - 2.0f * s };

        DrawRectangleRounded(bp, 0.3f, 5, pack);
        DrawRectangleRounded(
            (Rectangle){ bp.x + 2.0f * s, bp.y + 2.0f * s, bp.width * 0.35f,
                         bp.height * 0.5f },
            0.4f, 4, Fade(WHITE, 0.15f));
        DrawRectangle((int)(bp.x + bp.width * 0.5f), (int)bp.y, 1,
                      (int)bp.height, CharShade(pack, 0.55f));
        DrawRectangle((int)bp.x, (int)(bp.y + bp.height * 0.55f),
                      (int)bp.width, 1, CharShade(pack, 0.55f));
    }

    Vector2 shoulderCentre = { t.x + t.width * 0.5f, by - 8.0f * s };

    // head position leans a little towards the aim direction
    Vector2 hc = { p.x + lean + dx * 2.0f * s, by - 20.0f * s + dy * 1.5f * s };
    float hr = 8.5f * s;

    // when aiming away from the camera the gun is hidden behind the head
    if (facingAway)
        CharPlayerArmsAndGun(shoulderCentre, s, aim, jacket, skin);

    // neck
    DrawRectangle((int)(hc.x - 2.5f * s), (int)(hc.y + hr * 0.6f),
                  (int)(5.0f * s), (int)(4.0f * s), CharShade(skin, 0.7f));

    // ears
    DrawCircleV((Vector2){ hc.x - hr, hc.y + 1.5f * s }, 2.0f * s,
                CharShade(skin, 0.85f));
    DrawCircleV((Vector2){ hc.x + hr, hc.y + 1.5f * s }, 2.0f * s,
                CharShade(skin, 0.85f));

    // head: darker copy underneath, face
    DrawCircleV((Vector2){ hc.x, hc.y + 2.0f * s }, hr,
                CharShade(skin, 0.7f));
    DrawCircleV(hc, hr, skin);

    if (facingAway)
    {
        // full helmet seen from behind, with a strap and a highlight
        DrawCircleV(hc, hr + 1.2f * s, helmet);
        DrawEllipse((int)(hc.x - 3.0f * s), (int)(hc.y - 4.5f * s), 3.2f * s,
                    1.6f * s, Fade(WHITE, 0.3f));
        DrawRectangle((int)(hc.x - hr), (int)(hc.y + 2.0f * s),
                      (int)(hr * 2.0f), (int)(1.6f * s),
                      CharShade(helmet, 0.6f));
    }
    else
    {
        // helmet (top half), brim and a highlight
        DrawCircleSector(hc, hr + 1.3f * s, 180.0f, 360.0f, 20, helmet);
        DrawEllipse((int)hc.x, (int)(hc.y - 0.5f * s), hr + 1.3f * s, 2.0f * s,
                    CharShade(helmet, 0.7f));
        DrawEllipse((int)(hc.x - 3.5f * s), (int)(hc.y - 6.0f * s), 3.0f * s,
                    1.4f * s, Fade(WHITE, 0.32f));

        // goggles pushed up on the helmet
        Rectangle gl = { hc.x - 6.0f * s + dx * 1.5f * s, hc.y - 4.4f * s,
                         12.0f * s, 3.4f * s };

        DrawRectangleRounded(gl, 0.5f, 4, (Color){ 22, 26, 38, 255 });
        DrawRectangleRounded(
            (Rectangle){ gl.x + 1.0f * s, gl.y + 0.7f * s, gl.width - 2.0f * s,
                         gl.height - 1.4f * s },
            0.5f, 4, (Color){ 60, 170, 200, 255 });
        DrawRectangle((int)(gl.x + 2.0f * s), (int)(gl.y + 1.0f * s),
                      (int)(3.0f * s), 1, Fade(WHITE, 0.85f));

        // eyes, nose shadow and a small mouth
        for (int side = -1; side <= 1; side += 2)
        {
            Vector2 e = { hc.x + side * 3.2f * s + dx * 2.5f * s,
                          hc.y + 2.2f * s + dy * 1.0f * s };

            DrawCircleV(e, 1.6f * s, (Color){ 245, 245, 245, 255 });
            DrawCircleV((Vector2){ e.x + dx * 0.5f * s, e.y },
                        0.9f * s, (Color){ 24, 20, 20, 255 });
        }

        DrawRectangle((int)(hc.x - 1.5f * s + dx * 2.0f * s),
                      (int)(hc.y + 5.6f * s), (int)(3.0f * s), 1,
                      CharShade(skin, 0.45f));

        // chin strap
        DrawLineEx((Vector2){ hc.x - hr + 0.5f * s, hc.y + 1.0f * s },
                   (Vector2){ hc.x - 2.5f * s, hc.y + hr - 0.5f * s },
                   1.0f * s, CharShade(helmet, 0.6f));
        DrawLineEx((Vector2){ hc.x + hr - 0.5f * s, hc.y + 1.0f * s },
                   (Vector2){ hc.x + 2.5f * s, hc.y + hr - 0.5f * s },
                   1.0f * s, CharShade(helmet, 0.6f));
    }

    if (!facingAway)
        CharPlayerArmsAndGun(shoulderCentre, s, aim, jacket, skin);
}

// ---------------------------------------------------------------
// ZOMBIE: 4 different looks, glowing sunken eyes, groaning mouth,
// limping shambling walk, arms with claws reaching for the player.
//   p       = centre of the zombie (same as the old circle)
//   r       = radius (18 for the zombies)
//   aim     = direction to the player, in radians
//   walk    = walking animation phase
//   variant = which look (pass the zombie's index: 0, 1, 2, 3, ...)
//   hit     = seconds of white "I was shot" flash left (0 = none)
// ---------------------------------------------------------------

// One reaching arm: skin arm, torn sleeve over the top half, claws
static inline void CharZombieArm(Vector2 sh, Vector2 hand, float s,
                                 Color skin, Color skinDark, Color sleeve,
                                 Vector2 dir)
{
    Vector2 mid = { sh.x + (hand.x - sh.x) * 0.5f,
                    sh.y + (hand.y - sh.y) * 0.5f };
    Vector2 perp = { -dir.y, dir.x };

    DrawLineEx(sh, hand, 5.8f * s, skinDark);
    DrawLineEx(sh, hand, 4.2f * s, skin);

    DrawLineEx(sh, mid, 6.6f * s, CharShade(sleeve, 0.65f));
    DrawLineEx(sh, mid, 5.0f * s, sleeve);

    // ragged end of the sleeve
    DrawCircleV(mid, 2.6f * s, CharShade(sleeve, 0.8f));

    DrawCircleV(hand, 3.0f * s, skinDark);
    DrawCircleV(hand, 2.2f * s, skin);

    // claws
    for (int k = -1; k <= 1; k++)
    {
        Vector2 tip = { hand.x + dir.x * 5.5f * s + perp.x * k * 2.3f * s,
                        hand.y + dir.y * 5.5f * s + perp.y * k * 2.3f * s };

        DrawLineEx(hand, tip, 1.4f * s, CharShade(skinDark, 0.6f));
        DrawCircleV(tip, 0.8f * s, (Color){ 220, 214, 190, 255 });
    }
}

static inline void DrawZombieCharacter(Vector2 p, float r, float aim,
                                       float walk, int variant, float hit)
{
    float s = (r / 20.0f) * 1.7f;
    Vector2 dir = { cosf(aim), sinf(aim) };
    float dx = dir.x;
    float dy = dir.y;
    float now = (float)GetTime();

    int v = ((variant % 4) + 4) % 4;

    static const Color skins[4] = {
        { 112, 168, 92, 255 }, { 130, 160, 122, 255 },
        { 152, 170, 98, 255 }, { 98, 162, 134, 255 }
    };
    static const Color gowns[4] = {
        { 170, 190, 200, 255 },   // patient gown
        { 66, 150, 126, 255 },    // green scrubs
        { 218, 220, 214, 255 },   // doctor coat
        { 180, 162, 208, 255 }    // pyjamas
    };
    static const Color hairs[4] = {
        { 46, 40, 34, 255 }, { 70, 64, 58, 255 },
        { 150, 150, 146, 255 }, { 40, 30, 44, 255 }
    };

    // white flash when the zombie is shot
    float h = hit / 0.15f;

    if (h > 1.0f)
        h = 1.0f;

    if (h < 0.0f)
        h = 0.0f;

    Color skin     = CharMix(skins[v], WHITE, h * 0.75f);
    Color skinDark = CharMix(CharShade(skins[v], 0.58f), WHITE, h * 0.6f);
    Color gown     = CharMix(gowns[v], WHITE, h * 0.75f);
    Color pants    = CharMix((v == 2) ? (Color){ 50, 54, 64, 255 }
                                      : (Color){ 84, 74, 66, 255 },
                             WHITE, h * 0.6f);
    Color boot     = { 38, 32, 30, 255 };
    Color hair     = CharMix(hairs[v], WHITE, h * 0.6f);
    Color blood    = { 140, 18, 24, 255 };

    // walking: limp (the left leg drags), sway, bob
    float swing = sinf(walk);
    float sway = sinf(walk * 0.5f) * 1.8f * s;
    float bob = fabsf(swing) * 1.2f * s;

    float feetY = p.y + 17.0f * s;
    float by = p.y - bob;
    float hipY = by + 5.0f * s;
    float cx = p.x + sway;

    bool facingAway = (dy < -0.35f);

    // sickly green glow on the floor around the zombie
    CharGlow((Vector2){ p.x, feetY - 4.0f * s }, 26.0f * s,
             (Color){ 90, 220, 90, 255 }, 0.22f * (1.0f - h));

    // shadow on the floor
    DrawEllipse((int)(p.x + 3.0f * s), (int)feetY, 18.0f * s, 6.5f * s,
                Fade(BLACK, 0.34f));

    // legs: the left one only drags a little, the right takes big steps
    float footL = feetY - fmaxf(0.0f, swing) * 1.5f * s;
    float footR = feetY - fmaxf(0.0f, -swing) * 3.5f * s;

    CharLeg(cx - 5.0f * s, hipY, footL, 7.0f * s, pants, boot, 0, pants);
    CharLeg(cx + 5.0f * s, hipY, footR, 7.0f * s, pants, boot, 0, pants);

    // wounds on the legs: bloody bite and a bandage
    DrawEllipse((int)(cx + 5.0f * s), (int)(hipY + 8.0f * s), 2.6f * s,
                3.2f * s, blood);
    DrawRectangle((int)(cx - 8.5f * s), (int)(hipY + 7.0f * s), (int)(7.0f * s),
                  (int)(3.0f * s), (Color){ 222, 216, 198, 255 });
    DrawRectangle((int)(cx - 8.5f * s), (int)(hipY + 8.0f * s), (int)(3.0f * s),
                  (int)(1.5f * s), blood);

    // torso: darker copy underneath, then the clothes
    Rectangle t = { cx - 11.0f * s, by - 12.0f * s, 22.0f * s, 19.0f * s };

    DrawRectangleRounded((Rectangle){ t.x, t.y + 3.0f * s, t.width, t.height },
                         0.3f, 6, CharShade(gown, 0.55f));
    DrawRectangleRounded(t, 0.3f, 6, gown);
    DrawRectangleRounded(
        (Rectangle){ t.x + 3.0f * s, t.y + 2.0f * s, 5.0f * s, t.height * 0.5f },
        0.5f, 4, Fade(WHITE, 0.25f));

    // clothes details for each look
    if (v == 0)
    {
        // gown: ties at the neck and side
        DrawRectangle((int)(cx - 1.0f * s), (int)(t.y + 1.0f * s), 2,
                      (int)(5.0f * s), CharShade(gown, 0.6f));
        DrawCircleV((Vector2){ t.x + t.width - 3.0f * s, t.y + 8.0f * s },
                    1.2f * s, CharShade(gown, 0.6f));
    }
    else if (v == 1)
    {
        // scrubs: V neck and chest pocket
        CharTri((Vector2){ cx - 4.0f * s, t.y }, (Vector2){ cx + 4.0f * s, t.y },
                (Vector2){ cx, t.y + 6.0f * s }, skinDark);
        DrawRectangle((int)(cx + 3.0f * s), (int)(t.y + 8.0f * s),
                      (int)(5.0f * s), (int)(4.0f * s), CharShade(gown, 0.7f));
    }
    else if (v == 2)
    {
        // doctor coat: open front, shirt, stethoscope
        DrawRectangle((int)(cx - 3.0f * s), (int)t.y, (int)(6.0f * s),
                      (int)(t.height - 1.0f * s), (Color){ 90, 130, 170, 255 });
        DrawLineEx((Vector2){ cx - 4.0f * s, t.y + 1.0f * s },
                   (Vector2){ cx - 3.0f * s, t.y + 9.0f * s }, 1.2f * s,
                   (Color){ 30, 30, 36, 255 });
        DrawLineEx((Vector2){ cx + 4.0f * s, t.y + 1.0f * s },
                   (Vector2){ cx + 3.0f * s, t.y + 9.0f * s }, 1.2f * s,
                   (Color){ 30, 30, 36, 255 });
        DrawCircleV((Vector2){ cx, t.y + 10.0f * s }, 1.8f * s,
                    (Color){ 150, 156, 170, 255 });
    }
    else
    {
        // pyjamas: stripes
        for (int i = 1; i < 5; i++)
        {
            DrawRectangle((int)t.x + 1, (int)(t.y + i * t.height / 5.0f),
                          (int)(t.width - 2), 1, CharShade(gown, 0.7f));
        }
    }

    // torn hem
    float hemY = t.y + t.height - 1.0f * s;

    for (int i = 0; i < 4; i++)
    {
        float x0 = t.x + i * t.width / 4.0f;
        float x1 = x0 + t.width / 4.0f;
        float tip = (3.0f + (i % 2) * 3.0f) * s;

        CharTri((Vector2){ x0, hemY }, (Vector2){ (x0 + x1) * 0.5f, hemY + tip },
                (Vector2){ x1, hemY }, CharShade(gown, 0.85f));
    }

    // exposed ribs wound (looks, 0 and 2) or blood stains (looks 1 and 3)
    if (v == 0 || v == 2)
    {
        DrawEllipse((int)(cx + 4.0f * s), (int)(by + 0.0f * s), 4.2f * s,
                    5.2f * s, (Color){ 96, 10, 16, 255 });

        for (int i = 0; i < 3; i++)
        {
            DrawRectangle((int)(cx + 1.0f * s), (int)(by - 3.0f * s + i * 3.0f * s),
                          (int)(6.0f * s), 1, (Color){ 232, 226, 206, 255 });
        }
    }
    else
    {
        DrawEllipse((int)(cx - 3.0f * s), (int)(by - 2.0f * s), 5.0f * s,
                    4.0f * s, blood);
        DrawEllipse((int)(cx + 5.0f * s), (int)(by + 3.0f * s), 3.0f * s,
                    2.5f * s, CharShade(blood, 0.8f));
    }

    Vector2 shoulderCentre = { cx, by - 7.0f * s };

    // head tilts and wobbles while walking, bobs a bit when groaning
    float groan = 0.5f + 0.5f * sinf(now * 3.0f + (float)v * 1.7f);
    float headSway = sinf(walk * 0.5f + 1.0f) * 2.2f * s;

    Vector2 hc = { cx + dx * 3.0f * s + headSway,
                   by - 16.0f * s + dy * 2.0f * s - groan * 0.8f * s };
    float hr = 8.5f * s;

    // arms reaching out towards the player
    Vector2 perp = { -dy, dx };
    float reach = 16.0f * s + swing * 1.5f * s;

    Vector2 base = { shoulderCentre.x + dir.x * reach,
                     shoulderCentre.y + dir.y * reach };
    Vector2 handA = { base.x + perp.x * 4.5f * s, base.y + perp.y * 4.5f * s };
    Vector2 handB = { base.x - perp.x * 4.5f * s, base.y - perp.y * 4.5f * s };

    Vector2 shoulderL = { shoulderCentre.x - 9.0f * s, shoulderCentre.y };
    Vector2 shoulderR = { shoulderCentre.x + 9.0f * s, shoulderCentre.y };

    Vector2 handL = (handA.x < handB.x) ? handA : handB;
    Vector2 handR = (handA.x < handB.x) ? handB : handA;

    if (facingAway)
    {
        CharZombieArm(shoulderL, handL, s, skin, skinDark, gown, dir);
        CharZombieArm(shoulderR, handR, s, skin, skinDark, gown, dir);
    }

    // neck
    DrawRectangle((int)(hc.x - 2.5f * s), (int)(hc.y + hr * 0.6f),
                  (int)(5.0f * s), (int)(5.0f * s), skinDark);

    // head: darker copy underneath, face
    DrawCircleV((Vector2){ hc.x, hc.y + 2.0f * s }, hr, skinDark);
    DrawCircleV(hc, hr, skin);

    // ears
    DrawCircleV((Vector2){ hc.x - hr, hc.y + 1.5f * s }, 2.0f * s, skinDark);
    DrawCircleV((Vector2){ hc.x + hr, hc.y + 1.5f * s }, 2.0f * s, skinDark);
    DrawCircleV(hc, hr, skin);

    // hair (look 1 is mostly bald)
    if (facingAway)
    {
        DrawCircleV(hc, hr, hair);

        // wound on the back of the head
        DrawEllipse((int)(hc.x + 2.0f * s), (int)(hc.y - 1.0f * s), 3.2f * s,
                    2.4f * s, blood);
    }
    else if (v != 1)
    {
        DrawCircleSector(hc, hr, 195.0f, 345.0f, 16, hair);
    }

    float tuft = (v == 1) ? 0.5f : 1.0f;

    DrawCircleV((Vector2){ hc.x - 5.0f * s, hc.y - 7.0f * s }, 3.0f * s * tuft, hair);
    DrawCircleV((Vector2){ hc.x + 0.5f * s, hc.y - 9.0f * s }, 3.2f * s * tuft, hair);
    DrawCircleV((Vector2){ hc.x + 5.5f * s, hc.y - 6.5f * s }, 2.8f * s * tuft, hair);

    if (!facingAway)
    {
        // bandage across the forehead (looks 1 and 3)
        if (v == 1 || v == 3)
        {
            DrawLineEx((Vector2){ hc.x - 8.0f * s, hc.y - 3.0f * s },
                       (Vector2){ hc.x + 8.0f * s, hc.y - 5.0f * s }, 3.2f * s,
                       (Color){ 226, 220, 204, 255 });
            DrawCircleV((Vector2){ hc.x + 2.0f * s, hc.y - 4.2f * s },
                        1.4f * s, blood);
        }

        // cracked skin on the cheek
        DrawLineEx((Vector2){ hc.x - 6.5f * s, hc.y + 1.0f * s },
                   (Vector2){ hc.x - 3.5f * s, hc.y + 3.5f * s }, 1.0f * s,
                   CharShade(skinDark, 0.7f));
        DrawLineEx((Vector2){ hc.x - 3.5f * s, hc.y + 3.5f * s },
                   (Vector2){ hc.x - 4.5f * s, hc.y + 5.5f * s }, 1.0f * s,
                   CharShade(skinDark, 0.7f));

        // sunken eye sockets with flickering red glowing eyes
        float flicker = 0.75f + 0.25f * sinf(now * 9.0f + (float)v * 2.0f);

        for (int side = -1; side <= 1; side += 2)
        {
            Vector2 e = { hc.x + side * 3.4f * s + dx * 2.2f * s,
                          hc.y + 0.8f * s + dy * 1.0f * s };

            DrawCircleV(e, 3.4f * s, CharShade(skinDark, 0.55f));
            CharGlow(e, 6.5f * s, RED, 0.8f * flicker);
            DrawCircleV(e, 2.0f * s, (Color){ 255, 60, 40, 255 });
            DrawCircleV(e, 0.9f * s, (Color){ 255, 220, 160, 255 });
        }

        // groaning mouth: opens and closes, teeth and bloody drool
        Vector2 m = { hc.x + dx * 2.2f * s, hc.y + 5.0f * s + dy * 1.0f * s };
        float open = 1.4f + groan * 1.6f;

        DrawEllipse((int)m.x, (int)m.y, 3.6f * s, open * s,
                    (Color){ 70, 10, 14, 255 });

        DrawRectangle((int)(m.x - 2.6f * s), (int)(m.y - open * s * 0.9f),
                      (int)(1.4f * s), (int)(1.3f * s),
                      (Color){ 230, 226, 205, 255 });
        DrawRectangle((int)(m.x + 0.8f * s), (int)(m.y - open * s * 0.9f),
                      (int)(1.4f * s), (int)(1.3f * s),
                      (Color){ 230, 226, 205, 255 });

        int dripW = (int)(1.5f * s);

        if (dripW < 1)
            dripW = 1;

        DrawRectangle((int)m.x, (int)(m.y + open * s * 0.6f), dripW,
                      (int)((3.0f + groan * 3.0f) * s), blood);
    }

    if (!facingAway)
    {
        CharZombieArm(shoulderL, handL, s, skin, skinDark, gown, dir);
        CharZombieArm(shoulderR, handR, s, skin, skinDark, gown, dir);
    }
}

#endif