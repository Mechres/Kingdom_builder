#include "sprites.h"

void InitializeTextureCache(TextureCache *cache) {
    cache->hut = LoadTexture("assets/sprites/hut.png");
    cache->gatherer = LoadTexture("assets/sprites/gatherer.png");
    cache->campfire = LoadTexture("assets/sprites/campfire.png");
    cache->road = LoadTexture("assets/sprites/road.png");
    cache->mine = LoadTexture("assets/sprites/mine.png");
    cache->barracks = LoadTexture("assets/sprites/barracks.png");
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
    UnloadTexture(cache->barracks);
    UnloadTexture(cache->workshop);
    UnloadTexture(cache->smelter);
    UnloadTexture(cache->tavern);
    UnloadTexture(cache->tree);
    UnloadTexture(cache->rock);
    UnloadTexture(cache->villager);
    UnloadTexture(cache->monument);
    cache->loaded = false;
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

void DrawSpriteAtGrid(Texture2D *sprite, int gx, int gy, float zoom, Vec2 camOffset, float scale) {
    if (sprite == NULL || sprite->id == 0) return;

    Vec2 p = GridToScreen(gx, gy, zoom, camOffset);
    float tw = TILE_W * zoom;
    float th = TILE_H * zoom;

    DrawSpriteRaw(sprite, p.x, p.y, tw * 0.35f, th * 0.65f, scale);
}
