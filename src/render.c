#include "render.h"
#include <math.h>
#include <stdlib.h>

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

// Particle system implementation
void InitializeParticles(ParticleSystem *ps) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        ps->particles[i].active = false;
    }
}

void UpdateParticles(ParticleSystem *ps, float dt) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!ps->particles[i].active) continue;
        
        ps->particles[i].x += ps->particles[i].vx * dt;
        ps->particles[i].y += ps->particles[i].vy * dt;
        ps->particles[i].lifetime -= dt;
        ps->particles[i].vy += 9.8f * dt;
        
        if (ps->particles[i].lifetime <= 0) {
            ps->particles[i].active = false;
        }
    }
}

void DrawParticles(ParticleSystem *ps, float zoom, Vec2 camOffset) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!ps->particles[i].active) continue;
        
        Vec2 screenPos = GridToScreen((int)ps->particles[i].x, (int)ps->particles[i].y, zoom, camOffset);
        float alpha = ps->particles[i].lifetime / ps->particles[i].maxLifetime;
        Color particleColor = ps->particles[i].color;
        particleColor.a = (unsigned char)(alpha * 255);
        
        DrawCircle((int)screenPos.x, (int)screenPos.y, 2.0f * zoom, particleColor);
    }
}

void EmitParticles(ParticleSystem *ps, float x, float y, int count, Color color, float speed) {
    for (int i = 0; i < count; i++) {
        for (int j = 0; j < MAX_PARTICLES; j++) {
            if (!ps->particles[j].active) {
                ps->particles[j].active = true;
                ps->particles[j].x = x;
                ps->particles[j].y = y;
                float angle = (2.0f * 3.14159f * i) / count;
                ps->particles[j].vx = cosf(angle) * speed;
                ps->particles[j].vy = sinf(angle) * speed - 2.0f;
                ps->particles[j].lifetime = 1.0f + (float)GetRandomValue(0, 10) * 0.1f;
                ps->particles[j].maxLifetime = ps->particles[j].lifetime;
                ps->particles[j].color = color;
                break;
            }
        }
    }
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

void InitializeDragPlacement(DragPlacementState *state) {
    state->startX = -1;
    state->startY = -1;
    state->endX = -1;
    state->endY = -1;
    state->isDragging = false;
    state->tileCount = 0;
}

void UpdateDragPlacement(DragPlacementState *state, int currentX, int currentY, bool isDragging) {
    if (isDragging && !state->isDragging) {
        state->startX = currentX;
        state->startY = currentY;
    }
    
    state->isDragging = isDragging;
    state->endX = currentX;
    state->endY = currentY;
}

void GetDragTiles(DragPlacementState *state, int tiles[900], int *outCount) {
    *outCount = 0;
    
    if (!state->isDragging) {
        return;
    }
    
    int minX = state->startX < state->endX ? state->startX : state->endX;
    int maxX = state->startX < state->endX ? state->endX : state->startX;
    int minY = state->startY < state->endY ? state->startY : state->endY;
    int maxY = state->startY < state->endY ? state->endY : state->startY;
    
    for (int x = minX; x <= maxX && x < MAP_W; x++) {
        for (int y = minY; y <= maxY && y < MAP_H; y++) {
            if (x >= 0 && y >= 0 && *outCount < 900) {
                tiles[*outCount] = x * MAP_H + y;
                (*outCount)++;
            }
        }
    }
}

void InitializeGameSettings(GameSettings *settings) {
    settings->showSettingsMenu = false;
    settings->gridOverlayEnabled = false;
    settings->soundEnabled = true;
}

void DrawSettingsMenu(GameSettings *settings, int screenWidth, int screenHeight) {
    if (!settings->showSettingsMenu) return;
    
    int menuWidth = 300;
    int menuHeight = 180;
    int menuX = (screenWidth - menuWidth) / 2;
    int menuY = (screenHeight - menuHeight) / 2;
    
    DrawRectangle(menuX - 5, menuY - 5, menuWidth + 10, menuHeight + 10, (Color){0, 0, 0, 200});
    DrawRectangle(menuX, menuY, menuWidth, menuHeight, (Color){40, 40, 60, 255});
    
    DrawText("SETTINGS", menuX + 20, menuY + 15, 20, WHITE);
    
    DrawText("Grid Overlay:", menuX + 20, menuY + 50, 14, WHITE);
    DrawText(settings->gridOverlayEnabled ? "[ON]" : "[OFF]", menuX + 180, menuY + 50, 14, 
             settings->gridOverlayEnabled ? GREEN : RED);
    
    DrawText("Sound:", menuX + 20, menuY + 80, 14, WHITE);
    DrawText(settings->soundEnabled ? "[ON]" : "[OFF]", menuX + 180, menuY + 80, 14, 
             settings->soundEnabled ? GREEN : RED);
    
    DrawText("Press S to close", menuX + 20, menuY + 130, 12, GRAY);
}

bool HandleSettingsInput(GameSettings *settings, Vector2 mouse, bool mouseClicked) {
    if (!settings->showSettingsMenu) return false;
    
    int menuWidth = 300;
    int menuHeight = 180;
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    int menuX = (screenWidth - menuWidth) / 2;
    int menuY = (screenHeight - menuHeight) / 2;
    
    Rectangle gridToggle = {menuX + 180, menuY + 45, 80, 20};
    Rectangle soundToggle = {menuX + 180, menuY + 75, 80, 20};
    
    if (mouseClicked) {
        if (CheckCollisionPointRec(mouse, gridToggle)) {
            settings->gridOverlayEnabled = !settings->gridOverlayEnabled;
            return true;
        }
        if (CheckCollisionPointRec(mouse, soundToggle)) {
            settings->soundEnabled = !settings->soundEnabled;
            return true;
        }
    }
    
    return true;
}

AnchorRect GetAnchoredRect(AnchorType anchor, float offsetX, float offsetY, float width, float height, int screenWidth, int screenHeight) {
    AnchorRect rect = {0};
    rect.width = width;
    rect.height = height;
    
    switch (anchor) {
        case ANCHOR_TOP_LEFT:
            rect.x = offsetX;
            rect.y = offsetY;
            break;
        case ANCHOR_TOP_CENTER:
            rect.x = (screenWidth - width) * 0.5f + offsetX;
            rect.y = offsetY;
            break;
        case ANCHOR_TOP_RIGHT:
            rect.x = screenWidth - width + offsetX;
            rect.y = offsetY;
            break;
        case ANCHOR_CENTER_LEFT:
            rect.x = offsetX;
            rect.y = (screenHeight - height) * 0.5f + offsetY;
            break;
        case ANCHOR_CENTER:
            rect.x = (screenWidth - width) * 0.5f + offsetX;
            rect.y = (screenHeight - height) * 0.5f + offsetY;
            break;
        case ANCHOR_CENTER_RIGHT:
            rect.x = screenWidth - width + offsetX;
            rect.y = (screenHeight - height) * 0.5f + offsetY;
            break;
        case ANCHOR_BOTTOM_LEFT:
            rect.x = offsetX;
            rect.y = screenHeight - height + offsetY;
            break;
        case ANCHOR_BOTTOM_CENTER:
            rect.x = (screenWidth - width) * 0.5f + offsetX;
            rect.y = screenHeight - height + offsetY;
            break;
        case ANCHOR_BOTTOM_RIGHT:
            rect.x = screenWidth - width + offsetX;
            rect.y = screenHeight - height + offsetY;
            break;
    }
    
    return rect;
}
