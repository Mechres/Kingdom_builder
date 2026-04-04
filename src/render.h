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

// Particle system
typedef struct {
    bool active;
    float x, y;
    float vx, vy;
    float lifetime;
    float maxLifetime;
    Color color;
} Particle;

#define MAX_PARTICLES 256

typedef struct {
    Particle particles[MAX_PARTICLES];
} ParticleSystem;

// Multi-placement system for drag-to-build
typedef struct {
    int startX, startY;
    int endX, endY;
    bool isDragging;
    int selectedTiles[900];
    int tileCount;
} DragPlacementState;

void InitializeDragPlacement(DragPlacementState *state);
void UpdateDragPlacement(DragPlacementState *state, int currentX, int currentY, bool isDragging);
void GetDragTiles(DragPlacementState *state, int tiles[900], int *outCount);

// Floating text system for resource feedback
typedef struct {
    bool active;
    float x, y;
    float vy;
    float lifetime;
    float maxLifetime;
    char text[32];
    Color color;
} FloatingText;

#define MAX_FLOATING_TEXTS 64

typedef struct {
    FloatingText texts[MAX_FLOATING_TEXTS];
} FloatingTextSystem;

void InitializeFloatingTexts(FloatingTextSystem *fts);
void UpdateFloatingTexts(FloatingTextSystem *fts, float dt);
void DrawFloatingTexts(FloatingTextSystem *fts, float zoom, Vec2 camOffset);
void EmitFloatingText(FloatingTextSystem *fts, float worldX, float worldY, const char *text, Color color);

// Placement animation system
typedef struct {
    bool active;
    int x, y;
    float scaleTimer;
    float maxScaleTime;
} PlacementAnim;

#define MAX_PLACEMENT_ANIMS 32

typedef struct {
    PlacementAnim anims[MAX_PLACEMENT_ANIMS];
} PlacementAnimSystem;

void InitializePlacementAnims(PlacementAnimSystem *pas);
void UpdatePlacementAnims(PlacementAnimSystem *pas, float dt);
float GetPlacementAnimScale(PlacementAnimSystem *pas, int x, int y);
void RegisterPlacementAnim(PlacementAnimSystem *pas, int x, int y);

// Texture cache system for sprite loading
typedef struct {
    Texture2D hut;
    Texture2D gatherer;
    Texture2D campfire;
    Texture2D road;
    Texture2D mine;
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
void DrawSpriteAtGrid(TextureCache *cache, Texture2D *sprite, int gx, int gy, float zoom, Vec2 camOffset, float scale);
void DrawSpriteRaw(Texture2D *sprite, float screenX, float screenY, float width, float height, float scale);

// Settings system
typedef struct {
    bool showSettingsMenu;
    bool gridOverlayEnabled;
    bool soundEnabled;
} GameSettings;

void InitializeGameSettings(GameSettings *settings);
void DrawSettingsMenu(GameSettings *settings, int screenWidth, int screenHeight);
bool HandleSettingsInput(GameSettings *settings, Vector2 mouse, bool mouseClicked);

// UI anchor system for responsive layouts
typedef struct {
    float x, y;
    float width, height;
} AnchorRect;

typedef enum {
    ANCHOR_TOP_LEFT = 0,
    ANCHOR_TOP_CENTER,
    ANCHOR_TOP_RIGHT,
    ANCHOR_CENTER_LEFT,
    ANCHOR_CENTER,
    ANCHOR_CENTER_RIGHT,
    ANCHOR_BOTTOM_LEFT,
    ANCHOR_BOTTOM_CENTER,
    ANCHOR_BOTTOM_RIGHT
} AnchorType;

AnchorRect GetAnchoredRect(AnchorType anchor, float offsetX, float offsetY, float width, float height, int screenWidth, int screenHeight);

// Coordinate transformation
Vec2 GridToScreen(int gx, int gy, float zoom, Vec2 camOffset);
Vector2 ScreenToGrid(float sx, float sy, float zoom, Vec2 camOffset);

// Drawing
void DrawIsoTile(float cx, float cy, float w, float h, Color fill, Color border);

// Particle system
void InitializeParticles(ParticleSystem *ps);
void UpdateParticles(ParticleSystem *ps, float dt);
void DrawParticles(ParticleSystem *ps, float zoom, Vec2 camOffset);
void EmitParticles(ParticleSystem *ps, float x, float y, int count, Color color, float speed);

// Combat unit rendering
struct CombatSystem;
void DrawCombatUnits(struct CombatSystem *combat, float zoom, Vec2 camOffset);

#endif // RENDER_H
