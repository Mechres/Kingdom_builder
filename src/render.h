#ifndef RENDER_H
#define RENDER_H

#include "raylib.h"
#include "sim.h"

#define TILE_W 64.0f
#define TILE_H 32.0f

typedef struct {
    float x;
    float y;
} Vec2;

// Coordinate transformation
Vec2 GridToScreen(int gx, int gy, float zoom, Vec2 camOffset);
Vector2 ScreenToGrid(float sx, float sy, float zoom, Vec2 camOffset);

// Drawing
void DrawIsoTile(float cx, float cy, float w, float h, Color fill, Color border);

// Audio placeholders
void PlayBuildSound(void);
void PlayRemoveSound(void);
void PlayAgeUpSound(void);

#endif // RENDER_H
