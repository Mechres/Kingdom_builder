#include "render.h"
#include <math.h>

Vec2 GridToScreen(int gx, int gy, float zoom, Vec2 camOffset) {
    Vec2 p = {0};
    float isoX = (gx - gy) * (TILE_W * 0.5f);
    float isoY = (gx + gy) * (TILE_H * 0.5f);
    p.x = (isoX + camOffset.x) * zoom;
    p.y = (isoY + camOffset.y) * zoom;
    return p;
}

Vector2 ScreenToGrid(float sx, float sy, float zoom, Vec2 camOffset) {
    float wx = sx / zoom - camOffset.x;
    float wy = sy / zoom - camOffset.y;

    float gx = (wx / (TILE_W * 0.5f) + wy / (TILE_H * 0.5f)) * 0.5f;
    float gy = (wy / (TILE_H * 0.5f) - wx / (TILE_W * 0.5f)) * 0.5f;

    return (Vector2){floorf(gx), floorf(gy)};
}

void DrawIsoTile(float cx, float cy, float w, float h, Color fill, Color border) {
    Vector2 top = {cx, cy - h * 0.5f};
    Vector2 right = {cx + w * 0.5f, cy};
    Vector2 bottom = {cx, cy + h * 0.5f};
    Vector2 left = {cx - w * 0.5f, cy};

    DrawTriangle(top, right, left, fill);
    DrawTriangle(bottom, right, left, fill);

    DrawLineV(top, right, border);
    DrawLineV(right, bottom, border);
    DrawLineV(bottom, left, border);
    DrawLineV(left, top, border);
}

void PlayBuildSound(void) {
    // Placeholder for build sound - future: load from WAV file
}

void PlayRemoveSound(void) {
    // Placeholder for remove sound - future: load from WAV file
}

void PlayAgeUpSound(void) {
    // Placeholder for age-up fanfare sound - future: load from WAV file
}
