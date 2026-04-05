#include "render.h"
#include "combat.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

static const Color UI_PANEL_BG = {40, 35, 30, 240};
static const Color UI_PANEL_ACCENT = {200, 150, 80, 255};
static const Color UI_PANEL_BORDER = {150, 120, 80, 200};
static const Color UI_TEXT_PRIMARY = {220, 214, 204, 255};
static const Color UI_STATE_ACTIVE = {150, 114, 68, 255};
static const Color UI_STATE_ACTIVE_BORDER = {230, 188, 116, 255};
static const Color UI_STATE_DANGER = {122, 60, 56, 245};
static const Color UI_STATE_DANGER_BORDER = {220, 120, 112, 240};

void InitializeFloatingTexts(FloatingTextSystem *fts) {
    for (int i = 0; i < MAX_FLOATING_TEXTS; i++) {
        fts->texts[i].active = false;
    }
}

void UpdateFloatingTexts(FloatingTextSystem *fts, float dt) {
    for (int i = 0; i < MAX_FLOATING_TEXTS; i++) {
        if (!fts->texts[i].active) continue;
        
        fts->texts[i].lifetime -= dt;
        fts->texts[i].y += fts->texts[i].vy * dt;
        
        if (fts->texts[i].lifetime <= 0.0f) {
            fts->texts[i].active = false;
        }
    }
}

void DrawFloatingTexts(FloatingTextSystem *fts, float zoom, Vec2 camOffset) {
    for (int i = 0; i < MAX_FLOATING_TEXTS; i++) {
        if (!fts->texts[i].active) continue;
        
        Vec2 screenPos = GridToScreen((int)fts->texts[i].x, (int)fts->texts[i].y, zoom, camOffset);
        float alpha = (fts->texts[i].lifetime / fts->texts[i].maxLifetime) * 255.0f;
        Color textColor = fts->texts[i].color;
        textColor.a = (unsigned char)alpha;
        
        DrawText(fts->texts[i].text, (int)screenPos.x - 20, (int)screenPos.y, 16, textColor);
    }
}

void EmitFloatingText(FloatingTextSystem *fts, float worldX, float worldY, const char *text, Color color) {
    for (int i = 0; i < MAX_FLOATING_TEXTS; i++) {
        if (fts->texts[i].active) continue;
        
        fts->texts[i].active = true;
        fts->texts[i].x = worldX;
        fts->texts[i].y = worldY;
        fts->texts[i].vy = -40.0f;
        fts->texts[i].lifetime = 1.5f;
        fts->texts[i].maxLifetime = 1.5f;
        fts->texts[i].color = color;
        snprintf(fts->texts[i].text, sizeof(fts->texts[i].text), "%s", text);
        return;
    }
}

Vec2 GridToScreen(int gx, int gy, float zoom, Vec2 camOffset) {
    Vec2 p = {0};
    float isoX = (gx - gy) * (TILE_W * 0.5f);
    float isoY = (gx + gy) * (TILE_H * 0.5f);
    p.x = (isoX + camOffset.x) * zoom;
    p.y = (isoY + camOffset.y) * zoom;
    return p;
}

void InitializePlacementAnims(PlacementAnimSystem *pas) {
    for (int i = 0; i < MAX_PLACEMENT_ANIMS; i++) {
        pas->anims[i].active = false;
    }
}

void UpdatePlacementAnims(PlacementAnimSystem *pas, float dt) {
    for (int i = 0; i < MAX_PLACEMENT_ANIMS; i++) {
        if (!pas->anims[i].active) continue;
        pas->anims[i].scaleTimer -= dt;
        if (pas->anims[i].scaleTimer <= 0.0f) {
            pas->anims[i].active = false;
        }
    }
}

float GetPlacementAnimScale(PlacementAnimSystem *pas, int x, int y) {
    for (int i = 0; i < MAX_PLACEMENT_ANIMS; i++) {
        if (!pas->anims[i].active || pas->anims[i].x != x || pas->anims[i].y != y) continue;
        float progress = 1.0f - (pas->anims[i].scaleTimer / pas->anims[i].maxScaleTime);
        return 0.5f + (progress * 0.5f);
    }
    return 1.0f;
}

void RegisterPlacementAnim(PlacementAnimSystem *pas, int x, int y) {
    for (int i = 0; i < MAX_PLACEMENT_ANIMS; i++) {
        if (pas->anims[i].active) continue;
        pas->anims[i].active = true;
        pas->anims[i].x = x;
        pas->anims[i].y = y;
        pas->anims[i].scaleTimer = 0.3f;
        pas->anims[i].maxScaleTime = 0.3f;
        return;
    }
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
    DrawRectangle(menuX, menuY, menuWidth, menuHeight, UI_PANEL_BG);
    DrawRectangle(menuX, menuY, menuWidth, 3, UI_PANEL_ACCENT);
    DrawRectangleLines(menuX, menuY, menuWidth, menuHeight, UI_PANEL_BORDER);
    
    DrawText("SETTINGS", menuX + 20, menuY + 15, 20, (Color){238, 200, 124, 255});
    
    DrawText("Grid Overlay:", menuX + 20, menuY + 50, 14, UI_TEXT_PRIMARY);
    DrawText(settings->gridOverlayEnabled ? "[ON]" : "[OFF]", menuX + 180, menuY + 50, 14, 
             settings->gridOverlayEnabled ? UI_STATE_ACTIVE_BORDER : UI_STATE_DANGER_BORDER);
    
    DrawText("Sound:", menuX + 20, menuY + 80, 14, UI_TEXT_PRIMARY);
    DrawText(settings->soundEnabled ? "[ON]" : "[OFF]", menuX + 180, menuY + 80, 14, 
             settings->soundEnabled ? UI_STATE_ACTIVE_BORDER : UI_STATE_DANGER_BORDER);
    
    DrawText("Press S to close", menuX + 20, menuY + 130, 12, (Color){156, 148, 136, 220});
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

void InitializeTextureCache(TextureCache *cache) {
    cache->hut = LoadTexture("assets/sprites/hut.png");
    cache->gatherer = LoadTexture("assets/sprites/gatherer.png");
    cache->campfire = LoadTexture("assets/sprites/campfire.png");
    cache->road = LoadTexture("assets/sprites/road.png");
    cache->mine = LoadTexture("assets/sprites/mine.png");
    cache->workshop = LoadTexture("assets/sprites/workshop.png");
    cache->smelter = LoadTexture("assets/sprites/smelter.png");
    cache->tavern = LoadTexture("assets/sprites/tavern.png");
    cache->tree = LoadTexture("assets/sprites/tree.png");
    cache->rock = LoadTexture("assets/sprites/rock.png");
    cache->villager = LoadTexture("assets/sprites/villager.png");
    cache->monument = LoadTexture("assets/sprites/monument.png");
    cache->loaded = true;
}

void UnloadTextureCache(TextureCache *cache) {
    if (!cache->loaded) return;
    UnloadTexture(cache->hut);
    UnloadTexture(cache->gatherer);
    UnloadTexture(cache->campfire);
    UnloadTexture(cache->road);
    UnloadTexture(cache->mine);
    UnloadTexture(cache->workshop);
    UnloadTexture(cache->smelter);
    UnloadTexture(cache->tavern);
    UnloadTexture(cache->tree);
    UnloadTexture(cache->rock);
    UnloadTexture(cache->villager);
    UnloadTexture(cache->monument);
    cache->loaded = false;
}

// Combat unit rendering
void DrawCombatUnits(struct CombatSystem *combat, float zoom, Vec2 camOffset) {
    if (!combat || combat->unit_count == 0) return;
    
    for (int i = 0; i < combat->unit_count; i++) {
        Unit *u = &combat->units[i];
        if (!u->alive || u->hp <= 0) continue;
        
        // Convert grid position to screen position with smooth interpolation
        float worldX = (float)u->x + u->sub_x;
        float worldY = (float)u->y + u->sub_y;
        Vec2 screenPos = GridToScreen((int)worldX, (int)worldY, zoom, camOffset);
        
        // Determine unit color and size
        Color unitColor;
        float unitRadius;
        if (u->type == UNIT_TYPE_MILITIA) {
            if (u->militia_role == MILITIA_ROLE_GUARD) {
                unitColor = (Color){70, 130, 218, 255};
                unitRadius = 4.4f * zoom;
            } else if (u->militia_role == MILITIA_ROLE_SPEAR) {
                unitColor = (Color){105, 160, 232, 255};
                unitRadius = 4.0f * zoom;
            } else {
                unitColor = (Color){120, 188, 255, 255};
                unitRadius = 3.7f * zoom;
            }
        } else {
            if (u->type == UNIT_TYPE_BARBARIAN_BRUTE) {
                unitColor = (Color){174, 72, 68, 255};
                unitRadius = 4.4f * zoom;
            } else if (u->type == UNIT_TYPE_BARBARIAN_RAIDER) {
                unitColor = (Color){220, 118, 98, 255};
                unitRadius = 3.2f * zoom;
            } else {
                unitColor = (Color){196, 92, 88, 255};
                unitRadius = 3.7f * zoom;
            }
        }
        
        // Draw unit circle
        DrawCircle((int)screenPos.x, (int)screenPos.y, unitRadius, unitColor);
        if (u->type == UNIT_TYPE_MILITIA) {
            Color markColor = (Color){230, 240, 250, 240};
            if (u->militia_role == MILITIA_ROLE_GUARD) {
                DrawCircleLines((int)screenPos.x, (int)screenPos.y, unitRadius + 1.0f * zoom, markColor);
            } else if (u->militia_role == MILITIA_ROLE_SPEAR) {
                DrawLine((int)(screenPos.x - unitRadius), (int)(screenPos.y - unitRadius),
                         (int)(screenPos.x + unitRadius), (int)(screenPos.y + unitRadius), markColor);
            } else {
                DrawLine((int)(screenPos.x - unitRadius), (int)screenPos.y,
                         (int)(screenPos.x + unitRadius), (int)screenPos.y, markColor);
            }
        }
        
        // Draw health bar above unit
        float maxHealthBarWidth = 16.0f * zoom;
        float healthPercent = (float)u->hp / (float)u->max_hp;
        float healthBarWidth = maxHealthBarWidth * healthPercent;
        
        float barX = screenPos.x - (maxHealthBarWidth * 0.5f);
        float barY = screenPos.y - unitRadius - 8.0f * zoom;
        
        // Background (red)
        DrawRectangle((int)barX, (int)barY, (int)maxHealthBarWidth, (int)(3.0f * zoom), UI_STATE_DANGER);
        
        // Health fill (green)
        if (healthPercent > 0.3f) {
            DrawRectangle((int)barX, (int)barY, (int)healthBarWidth, (int)(3.0f * zoom), UI_STATE_ACTIVE);
        } else {
            DrawRectangle((int)barX, (int)barY, (int)healthBarWidth, (int)(3.0f * zoom), UI_PANEL_ACCENT);
        }
    }
}

void DrawSpriteRaw(Texture2D *sprite, float screenX, float screenY, float width, float height, float scale) {
    if (sprite == NULL || sprite->id == 0) return;
    
    width *= scale;
    height *= scale;
    Rectangle source = {0, 0, (float)sprite->width, (float)sprite->height};
    Rectangle dest = {screenX - width * 0.5f, screenY - height, width, height};
    Vector2 origin = {0, 0};
    
    DrawTexturePro(*sprite, source, dest, origin, 0.0f, WHITE);
}

void DrawSpriteAtGrid(TextureCache *cache, Texture2D *sprite, int gx, int gy, float zoom, Vec2 camOffset, float scale) {
    if (sprite == NULL || sprite->id == 0) return;
    
    Vec2 p = GridToScreen(gx, gy, zoom, camOffset);
    float tw = TILE_W * zoom;
    float th = TILE_H * zoom;
    
    DrawSpriteRaw(sprite, p.x, p.y, tw * 0.35f, th * 0.65f, scale);
}
