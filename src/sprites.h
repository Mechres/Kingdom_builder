#ifndef SPRITES_H
#define SPRITES_H

#include "raylib.h"
#include "render.h"

// Texture cache system for sprite loading
typedef struct {
    Texture2D hut;
    Texture2D gatherer;
    Texture2D campfire;
    Texture2D road;
    Texture2D mine;
    Texture2D barracks;
    Texture2D workshop;
    Texture2D smelter;
    Texture2D tavern;
    Texture2D tree;
    Texture2D rock;
    Texture2D villager;
    Texture2D monument;
    bool loaded;
} TextureCache;

void InitializeTextureCache(TextureCache *cache);
void UnloadTextureCache(TextureCache *cache);

// Sprite drawing helpers
void DrawSpriteRaw(Texture2D *sprite, float screenX, float screenY, float width, float height, float scale);
void DrawSpriteAtGrid(Texture2D *sprite, int gx, int gy, float zoom, Vec2 camOffset, float scale);

#endif // SPRITES_H
