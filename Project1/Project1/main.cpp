#include <iostream>
#include <fstream>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

// =====================================================================
// CONSTANTS
// =====================================================================
const int CELL_SIZE  = 64;
const int MAP_ROWS   = 50;
const int MAP_COLS   = 80;
const int SCREEN_W   = 1280;
const int SCREEN_H   = 960;
const int WORLD_W    = MAP_COLS * CELL_SIZE;
const int WORLD_H    = MAP_ROWS * CELL_SIZE;

const float PLAYER_SPEED      = 5.0f;
const float JUMP_STRENGTH     = -22.0f;
const float GRAVITY_ACCEL     = 1.0f;
const float TERMINAL_VELOCITY = 20.0f;
const float PLAYER_SCALE      = 2.0f;

// Player hitbox offsets (from sprite top-left, in scaled-sprite pixels)
const int P_HB_OX = 8;
const int P_HB_OY = 4;
const int P_HB_W  = 48;
const int P_HB_H  = 56;

const int MAX_ANIM_FRAMES = 10;
const int MAX_ENEMIES     = 25;
const int MAX_PROJECTILES = 10;
const int MAX_CAPTURED    = 5;   // Level 2 cap; Level 1 uses get_max_captured()
const int MAX_LEVELS      = 3;
const int MAX_TENTACLES   = 6;
const int BOSS_LEVEL_INDEX = 2;  // 0-based index for Level 3 boss fight

// Enemy physics
const float GHOST_SPEED    = 1.5f;
const float SKELETON_SPEED = 2.5f;
const float SKELETON_JUMP  = -18.0f;

// Vacuum
const float VACUUM_RANGE  = 192.0f;
const float VACUUM_WIDTH  = 96.0f;
const float VACUUM_PULL   = 3.5f;
const float CAPTURE_DIST  = 32.0f;
const float DROP_THROUGH_TIME = 0.20f;

// Scoring (from PDF)
const int SCORE_GHOST      = 50;
const int SCORE_SKELETON   = 75;
const int SCORE_DEFEAT_2X  = 2;
const int SCORE_MULTI_2    = 200;
const int SCORE_MULTI_3    = 500;
const int SCORE_LEVEL_CLEAR = 1000;
const int SCORE_NO_DAMAGE   = 1500;

// =====================================================================
// ENUM REPLACEMENT CLASSES
// =====================================================================

/**
 * PlayerAnimState - type-safe wrapper for player animation states.
 * Provides getValue(), toString(), fromInt(), and operator int().
 */
class PlayerAnimState
{
private:
    int         value;
    const char* name;
    PlayerAnimState(int v, const char* n) : value(v), name(n) {}

public:
    PlayerAnimState() : value(0), name("P_IDLE") {}

    int         getValue()  const { return value; }
    const char* toString()  const { return name;  }
    bool operator==(const PlayerAnimState& o) const { return value == o.value; }
    bool operator!=(const PlayerAnimState& o) const { return value != o.value; }
    operator int() const { return value; }

    static const PlayerAnimState P_IDLE;
    static const PlayerAnimState P_WALK;
    static const PlayerAnimState P_JUMP;
    static const PlayerAnimState P_FALL;
    static const PlayerAnimState P_VACUUM_RIGHT;
    static const PlayerAnimState P_VACUUM_LEFT;
    static const PlayerAnimState P_VACUUM_UP;
    static const PlayerAnimState P_VACUUM_DOWN;
    static const PlayerAnimState P_SHOOT;
    static const PlayerAnimState P_HURT;
    
    static const int COUNT = 10;

    static PlayerAnimState fromInt(int v)
    {
        switch (v)
        {
            case 0: return P_IDLE;
            case 1: return P_WALK;
            case 2: return P_JUMP;
            case 3: return P_FALL;
            case 4: return P_VACUUM_RIGHT;
            case 5: return P_VACUUM_LEFT;
            case 6: return P_VACUUM_UP;
            case 7: return P_VACUUM_DOWN;
            case 8: return P_SHOOT;
            case 9: return P_HURT;
            default: return P_IDLE;
        }
    }
};

const PlayerAnimState PlayerAnimState::P_IDLE        (0,  "P_IDLE");
const PlayerAnimState PlayerAnimState::P_WALK        (1,  "P_WALK");
const PlayerAnimState PlayerAnimState::P_JUMP        (2,  "P_JUMP");
const PlayerAnimState PlayerAnimState::P_FALL        (3,  "P_FALL");
const PlayerAnimState PlayerAnimState::P_VACUUM_RIGHT(4,  "P_VACUUM_RIGHT");
const PlayerAnimState PlayerAnimState::P_VACUUM_LEFT (5,  "P_VACUUM_LEFT");
const PlayerAnimState PlayerAnimState::P_VACUUM_UP   (6,  "P_VACUUM_UP");
const PlayerAnimState PlayerAnimState::P_VACUUM_DOWN (7,  "P_VACUUM_DOWN");
const PlayerAnimState PlayerAnimState::P_SHOOT       (8,  "P_SHOOT");
const PlayerAnimState PlayerAnimState::P_HURT        (9,  "P_HURT");


/**
 * EnemyType - type-safe identifier for enemy types.
 */
class EnemyType
{
private:
    int         value;
    const char* name;
    EnemyType(int v, const char* n) : value(v), name(n) {}

public:
    EnemyType() : value(-1), name("INVALID_TYPE") {}

    int         getValue()  const { return value; }
    const char* toString()  const { return name;  }
    bool operator==(const EnemyType& o) const { return value == o.value; }
    bool operator!=(const EnemyType& o) const { return value != o.value; }
    operator int() const { return value; }

    static const EnemyType GHOST;
    static const EnemyType SKELETON;
    static const EnemyType MINION;
    static const EnemyType OCTOPUS;
    static const EnemyType ENEMY_TYPE_COUNT;
    static const EnemyType INVALID_TYPE;

    static EnemyType fromInt(int v)
    {
        switch (v)
        {
            case 0: return GHOST;
            case 1: return SKELETON;
            case 2: return MINION;
            case 3: return OCTOPUS;
            case 4: return ENEMY_TYPE_COUNT;
            default: return INVALID_TYPE;
        }
    }
};

const EnemyType EnemyType::GHOST            (0,  "GHOST");
const EnemyType EnemyType::SKELETON         (1,  "SKELETON");
const EnemyType EnemyType::MINION           (2,  "MINION");
const EnemyType EnemyType::OCTOPUS          (3,  "OCTOPUS");
const EnemyType EnemyType::ENEMY_TYPE_COUNT (4,  "ENEMY_TYPE_COUNT");
const EnemyType EnemyType::INVALID_TYPE     (-1, "INVALID_TYPE");


/**
 * EnemyAnimState - type-safe enemy animation states.
 */
class EnemyAnimState
{
private:
    int         value;
    const char* name;
    EnemyAnimState(int v, const char* n) : value(v), name(n) {}

public:
    EnemyAnimState() : value(0), name("E_WALK") {}

    int         getValue()  const { return value; }
    const char* toString()  const { return name;  }
    bool operator==(const EnemyAnimState& o) const { return value == o.value; }
    bool operator!=(const EnemyAnimState& o) const { return value != o.value; }
    operator int() const { return value; }

    static const EnemyAnimState E_WALK;
    static const EnemyAnimState E_IDLE;
    static const EnemyAnimState E_STUNNED;
    static const EnemyAnimState E_CAPTURED;
    static const EnemyAnimState E_DEATH;
    
    static const int COUNT = 5;

    static EnemyAnimState fromInt(int v)
    {
        switch (v)
        {
            case 0: return E_WALK;
            case 1: return E_IDLE;
            case 2: return E_STUNNED;
            case 3: return E_CAPTURED;
            case 4: return E_DEATH;
            default: return E_WALK;
        }
    }
};

const EnemyAnimState EnemyAnimState::E_WALK     (0, "E_WALK");
const EnemyAnimState EnemyAnimState::E_IDLE     (1, "E_IDLE");
const EnemyAnimState EnemyAnimState::E_STUNNED  (2, "E_STUNNED");
const EnemyAnimState EnemyAnimState::E_CAPTURED (3, "E_CAPTURED");
const EnemyAnimState EnemyAnimState::E_DEATH    (4, "E_DEATH");


/**
 * EnemyAIState - type-safe enemy AI states.
 */
class EnemyAIState
{
private:
    int         value;
    const char* name;
    EnemyAIState(int v, const char* n) : value(v), name(n) {}

public:
    EnemyAIState() : value(0), name("AI_PATROL") {}

    int         getValue()  const { return value; }
    const char* toString()  const { return name;  }
    bool operator==(const EnemyAIState& o) const { return value == o.value; }
    bool operator!=(const EnemyAIState& o) const { return value != o.value; }
    operator int() const { return value; }

    static const EnemyAIState AI_PATROL;
    static const EnemyAIState AI_PAUSE;
    static const EnemyAIState AI_STUNNED;
    static const EnemyAIState AI_CAPTURED;
    static const EnemyAIState AI_DEAD;

    static EnemyAIState fromInt(int v)
    {
        switch (v)
        {
            case 0: return AI_PATROL;
            case 1: return AI_PAUSE;
            case 2: return AI_STUNNED;
            case 3: return AI_CAPTURED;
            case 4: return AI_DEAD;
            default: return AI_DEAD;
        }
    }
};

const EnemyAIState EnemyAIState::AI_PATROL  (0, "AI_PATROL");
const EnemyAIState EnemyAIState::AI_PAUSE   (1, "AI_PAUSE");
const EnemyAIState EnemyAIState::AI_STUNNED (2, "AI_STUNNED");
const EnemyAIState EnemyAIState::AI_CAPTURED(3, "AI_CAPTURED");
const EnemyAIState EnemyAIState::AI_DEAD    (4, "AI_DEAD");


/**
 * GameState - top-level game state machine.
 */
class GameState
{
private:
    int         value;
    const char* name;
    GameState(int v, const char* n) : value(v), name(n) {}

public:
    GameState() : value(0), name("GS_PLAYING") {}

    int         getValue()  const { return value; }
    const char* toString()  const { return name;  }
    bool operator==(const GameState& o) const { return value == o.value; }
    bool operator!=(const GameState& o) const { return value != o.value; }
    operator int() const { return value; }

    static const GameState GS_MENU;
    static const GameState GS_PLAYING;
    static const GameState GS_LEVEL_CLEAR;
    static const GameState GS_GAME_OVER;
    static const GameState GS_WIN;
};

const GameState GameState::GS_MENU       (-1, "GS_MENU");
const GameState GameState::GS_PLAYING    (0, "GS_PLAYING");
const GameState GameState::GS_LEVEL_CLEAR(1, "GS_LEVEL_CLEAR");
const GameState GameState::GS_GAME_OVER  (2, "GS_GAME_OVER");
const GameState GameState::GS_WIN        (3, "GS_WIN");


// =====================================================================
// LEVEL DATA (generated): '#' solid, '-' one-way platform, '.' empty
// =====================================================================

void carve_platform(char** lvl, int row, int c0, int c1, char tile)
{
    if (row < 0 || row >= MAP_ROWS) return;
    if (c0 > c1) { int t = c0; c0 = c1; c1 = t; }
    if (c0 < 1) c0 = 1;
    if (c1 > MAP_COLS - 2) c1 = MAP_COLS - 2;
    for (int c = c0; c <= c1; ++c) lvl[row][c] = tile;
}

// Carve a vertical strip of solid tiles with periodic gaps (for pillars/towers).
void carve_pillar(char** lvl, int col, int r0, int r1, int gapEvery)
{
    if (col < 1 || col >= MAP_COLS - 1) return;
    if (r0 > r1) { int t = r0; r0 = r1; r1 = t; }
    for (int r = r0; r <= r1; ++r)
    {
        if (r < 1 || r >= MAP_ROWS - 1) continue;
        if (gapEvery > 1 && (r - r0) % gapEvery == gapEvery - 1) continue;
        lvl[r][col] = '#';
    }
}

// A flight of one-way ledges climbing diagonally. Each ledge is `len` wide,
// stepping `dCol` columns and `dRow` rows (negative dRow climbs upward).
void carve_stairs(char** lvl, int startRow, int startCol, int len,
                  int dRow, int dCol, int steps)
{
    int r = startRow, c = startCol;
    for (int i = 0; i < steps; ++i)
    {
        carve_platform(lvl, r, c, c + len - 1, '-');
        r += dRow;
        c += dCol;
    }
}

void generate_level_layout(char** lvl, int levelIndex)
{
    for (int r = 0; r < MAP_ROWS; ++r)
        for (int c = 0; c < MAP_COLS; ++c)
            lvl[r][c] = '.';

    // Outer border (thick so the world feels framed)
    for (int c = 0; c < MAP_COLS; ++c)
    {
        lvl[0][c] = '#';
        lvl[1][c] = '#';
        lvl[MAP_ROWS - 1][c] = '#';
        lvl[MAP_ROWS - 2][c] = '#';
    }
    for (int r = 0; r < MAP_ROWS; ++r)
    {
        lvl[r][0] = '#';
        lvl[r][1] = '#';
        lvl[r][MAP_COLS - 1] = '#';
        lvl[r][MAP_COLS - 2] = '#';
    }

    if (levelIndex == 0)
    {
        // ---- LEVEL 1: "Ruined Ascent" ------------------------------------
        // Solid ground band.
        carve_platform(lvl, MAP_ROWS - 3, 1, MAP_COLS - 2, '#');
        carve_platform(lvl, MAP_ROWS - 4, 1, MAP_COLS - 2, '#');

        // Cosy spawn ledge bottom-left.
        carve_platform(lvl, MAP_ROWS - 7, 3, 12, '-');
        carve_platform(lvl, MAP_ROWS - 11, 4, 10, '-');

        // Left ascending staircase (one-way, jump up / drop down).
        carve_stairs(lvl, MAP_ROWS - 8, 14, 6, -3, 2, 6);

        // Central floating islands.
        carve_platform(lvl, MAP_ROWS - 10, 30, 40, '-');
        carve_platform(lvl, MAP_ROWS - 14, 34, 45, '-');
        carve_platform(lvl, MAP_ROWS - 18, 30, 41, '-');
        carve_platform(lvl, MAP_ROWS - 22, 35, 46, '-');
        carve_platform(lvl, MAP_ROWS - 26, 31, 42, '-');

        // Right long-bridge route descending.
        carve_stairs(lvl, MAP_ROWS - 9, 50, 9, -3, 3, 5);

        // Far-right tower with one-way landings.
        carve_pillar(lvl, 66, 8, MAP_ROWS - 5, 4);
        carve_platform(lvl, MAP_ROWS - 12, 67, 76, '-');
        carve_platform(lvl, MAP_ROWS - 17, 67, 76, '-');
        carve_platform(lvl, MAP_ROWS - 22, 67, 76, '-');

        // Sky-loop connectors across the top.
        carve_platform(lvl, 6, 10, 24, '-');
        carve_platform(lvl, 6, 30, 48, '-');
        carve_platform(lvl, 6, 54, 70, '-');
        carve_platform(lvl, 10, 20, 36, '-');
        carve_platform(lvl, 10, 44, 60, '-');

        // A couple of framing pillars (solid, sparse).
        carve_pillar(lvl, 26, MAP_ROWS - 16, MAP_ROWS - 5, 3);
        carve_pillar(lvl, 48, MAP_ROWS - 20, MAP_ROWS - 5, 4);
    }
    else if (levelIndex == 1)
    {
        // ---- LEVEL 2: "Sky Vaults" --------------------------------------
        carve_platform(lvl, MAP_ROWS - 3, 1, MAP_COLS - 2, '#');
        carve_platform(lvl, MAP_ROWS - 4, 1, MAP_COLS - 2, '#');

        // Dense lattice of staggered one-way ledges across the whole map.
        for (int band = 0; band < 9; ++band)
        {
            int row = 7 + band * 4;
            int off = (band % 2 == 0) ? 4 : 12;
            for (int c = off; c < MAP_COLS - 6; c += 18)
                carve_platform(lvl, row, c, c + 10, '-');
        }

        // Solid anchor islands.
        carve_platform(lvl, MAP_ROWS - 9, 6, 16, '#');
        carve_platform(lvl, MAP_ROWS - 13, 30, 42, '#');
        carve_platform(lvl, MAP_ROWS - 11, 58, 70, '#');

        // Two columns with gaps, splitting the arena into vaults.
        carve_pillar(lvl, 28, 6, MAP_ROWS - 5, 5);
        carve_pillar(lvl, 52, 6, MAP_ROWS - 5, 5);
    }
    else
    {
        // ---- LEVEL 3: Boss Arena ----------------------------------------
        carve_platform(lvl, MAP_ROWS - 3, 2, MAP_COLS - 3, '#');
        carve_platform(lvl, MAP_ROWS - 4, 2, MAP_COLS - 3, '#');

        // Tiered ring of one-way platforms to dodge around the boss.
        carve_platform(lvl, MAP_ROWS - 9,  8, 20, '-');
        carve_platform(lvl, MAP_ROWS - 9, 34, 46, '-');
        carve_platform(lvl, MAP_ROWS - 9, 60, 72, '-');

        carve_platform(lvl, MAP_ROWS - 15, 16, 28, '-');
        carve_platform(lvl, MAP_ROWS - 15, 52, 64, '-');

        carve_platform(lvl, MAP_ROWS - 21, 26, 38, '-');
        carve_platform(lvl, MAP_ROWS - 21, 42, 54, '-');

        carve_platform(lvl, MAP_ROWS - 27, 34, 46, '-');

        // Side walls with "teeth".
        for (int r = 6; r < MAP_ROWS - 4; ++r)
        {
            if (r % 2 == 0) lvl[r][3] = '#';
            if (r % 2 == 1) lvl[r][MAP_COLS - 4] = '#';
        }
    }
}

// Enemy counts per level (ghosts, skeletons) - Phase 1 PDF specs
const int LEVEL_GHOST_COUNT[MAX_LEVELS]    = { 12, 7, 0 };
const int LEVEL_SKELETON_COUNT[MAX_LEVELS] = {  6, 12, 0 };

// Capture capacity per level (Phase 1: 3 on Level 1, 5 on Level 2)
int get_max_captured(int levelIndex)
{
    if (levelIndex == 0) return 3;
    if (levelIndex == 1) return 5;
    return 5;
}


// =====================================================================
// STRUCTS
// =====================================================================

struct Animation
{
    IntRect frames[MAX_ANIM_FRAMES];
    int     frameCount;
    float   frameDuration;   // seconds per frame
};

struct Player
{
    float x, y;
    float vx, vy;
    bool  onGround;
    bool  facingRight;
    bool  jumpReleased;
    float dropTimer;

    int   health;
    int   score;
    bool  tookDamage;
    float hurtTimer;

    // Vacuum state
    bool vacuuming;
    int  vacuumDirX;   // -1, 0, 1
    int  vacuumDirY;   // -1, 0, 1

    // Captured enemies (LIFO)
    int       capturedCount;
    EnemyType capturedTypes[MAX_CAPTURED];

    // Animation
    Animation       anims[PlayerAnimState::COUNT];
    PlayerAnimState currentAnim;
    float           animTimer;

    Sprite  sprite;
    Texture texture;
};

struct Enemy
{
    float x, y;
    float vx, vy;
    bool  active;
    bool  facingRight;

    EnemyType    type;
    EnemyAIState aiState;

    float stateTimer;
    float pauseInterval;
    float pauseDuration;

    // Hitbox (from sprite top-left, pre-scale)
    int   hbOX, hbOY, hbW, hbH;
    float scale;

    // Animation
    Animation      anims[EnemyAnimState::COUNT];
    EnemyAnimState currentAnim;
    float          animTimer;

    Sprite  sprite;
    Texture texture;
};

struct Projectile
{
    float x, y;
    float vx, vy;
    bool  active;
    bool  rolling;

    EnemyType sourceType;
    float     rollingSpeed;

    int    hbW, hbH;
    Sprite sprite;
};

struct Boss
{
    float x, y;
    float vx, vy;
    int health;
    bool active;
    float stateTimer;
    float spawnTimer;
    float tentacleTimer;

    int hbOX, hbOY, hbW, hbH;
    Sprite sprite;
    Texture* texture;
};

struct Tentacle
{
    float x, y;
    float lifeTimer;
    float animTimer;
    int   segment;
    bool active;
    Sprite sprite;
};


// =====================================================================
// ANIMATION HELPERS
// =====================================================================

// Set a single frame in an animation
void set_frame(Animation& anim, int index, int sx, int sy, int sw, int sh)
{
    if (index >= 0 && index < MAX_ANIM_FRAMES)
        anim.frames[index] = IntRect(sx, sy, sw, sh);
}

// Return current frame rect; flips horizontally when facingRight
// (sprites on sheet face LEFT by default)
IntRect get_current_frame(Animation& anim, float timer, bool facingRight)
{
    int frameIndex = 0;
    if (anim.frameCount > 0 && anim.frameDuration > 0.0f)
        frameIndex = ((int)(timer / anim.frameDuration)) % anim.frameCount;

    IntRect rect = anim.frames[frameIndex];

    if (facingRight)
    {
        rect.left += rect.width;
        rect.width = -rect.width;
    }
    return rect;
}

int get_anim_frame_index(Animation& anim, float timer)
{
    if (anim.frameCount <= 0 || anim.frameDuration <= 0.0f) return 0;
    return ((int)(timer / anim.frameDuration)) % anim.frameCount;
}

void apply_enemy_sprite(Enemy& e, Texture& minionTex, Texture& minionTex2)
{
    Animation& anim = e.anims[e.currentAnim];
    int frameIndex  = get_anim_frame_index(anim, e.animTimer);
    IntRect fr      = anim.frames[frameIndex];

    if (e.type == EnemyType::MINION)
    {
        if (e.currentAnim == EnemyAnimState::E_WALK && frameIndex == 1)
            e.sprite.setTexture(minionTex2);
        else
            e.sprite.setTexture(minionTex);
    }

    if (e.facingRight)
    {
        fr.left += fr.width;
        fr.width = -fr.width;
    }
    e.sprite.setTextureRect(fr);
}

IntRect get_tentacle_segment_rect(int segment)
{
    if (segment == 0) return IntRect(2,   0, 34, 55);
    if (segment == 1) return IntRect(2,  55, 34, 55);
    return IntRect(2, 110, 34, 56);
}


// =====================================================================
// LEVEL FUNCTIONS
// =====================================================================

char** create_level(int rows, int cols)
{
    char** lvl = new char*[rows];
    for (int i = 0; i < rows; i++)
    {
        lvl[i] = new char[cols];
        for (int j = 0; j < cols; j++)
            lvl[i][j] = '.';
    }
    return lvl;
}

void load_level(char** lvl, const char data[][MAP_COLS + 1], int rows, int cols)
{
    for (int i = 0; i < rows; i++)
        for (int j = 0; j < cols; j++)
            lvl[i][j] = data[i][j];
}

void destroy_level(char** lvl, int rows)
{
    for (int i = 0; i < rows; i++)
        delete[] lvl[i];
    delete[] lvl;
}

void draw_level(RenderWindow& window, char** lvl,
                Sprite& bgSprite, Sprite& blockSprite, Sprite& platformSprite,
                int rows, int cols, int cell_size, float camX, float camY)
{
    // Parallax backdrop (moves a fraction of the camera, clamped to edges).
    float bgOX = -camX * 0.10f;
    float bgOY = -camY * 0.10f;
    if (bgOX < -520.0f) bgOX = -520.0f; if (bgOX > 0.0f) bgOX = 0.0f;
    if (bgOY < -420.0f) bgOY = -420.0f; if (bgOY > 0.0f) bgOY = 0.0f;
    bgSprite.setPosition(bgOX, bgOY);
    window.draw(bgSprite);
    int firstCol = (int)(camX / cell_size) - 1;
    int lastCol  = firstCol + (SCREEN_W / cell_size) + 3;
    int firstRow = (int)(camY / cell_size) - 1;
    int lastRow  = firstRow + (SCREEN_H / cell_size) + 3;
    if (firstCol < 0) firstCol = 0;
    if (firstRow < 0) firstRow = 0;
    if (lastCol >= cols) lastCol = cols - 1;
    if (lastRow >= rows) lastRow = rows - 1;

    for (int i = firstRow; i <= lastRow; i++)
        for (int j = firstCol; j <= lastCol; j++)
        {
            float sx = (float)(j * cell_size) - camX;
            float sy = (float)(i * cell_size) - camY;
            if (lvl[i][j] == '#')
            {
                blockSprite.setPosition(sx, sy);
                window.draw(blockSprite);
            }
            else if (lvl[i][j] == '-')
            {
                platformSprite.setPosition(sx, sy);
                window.draw(platformSprite);
            }
        }
}


// =====================================================================
// COLLISION FUNCTIONS (pixel-perfect, per-step)
// =====================================================================

bool check_tile(char** lvl, float x, float y, int w, int h,
                int cell, int rows, int cols)
{
    int l = (int)x           / cell;
    int r = (int)(x + w - 1) / cell;
    int t = (int)y           / cell;
    int b = (int)(y + h - 1) / cell;

    if (l < 0)     l = 0;
    if (r >= cols) r = cols - 1;
    if (t < 0)     t = 0;
    if (b >= rows) b = rows - 1;

    for (int row = t; row <= b; row++)
        for (int col = l; col <= r; col++)
            if (lvl[row][col] == '#')
                return true;
    return false;
}

bool check_one_way_collision(char** lvl, float px, float nextPy, float prevPy,
                             int ox, int oy, int bw, int bh,
                             int cell, int rows, int cols)
{
    float prevBottom = prevPy + oy + bh;
    float nextBottom = nextPy + oy + bh;
    if (nextBottom <= prevBottom) return false;

    int row = (int)(nextBottom / cell);
    if (row < 0 || row >= rows) return false;
    float rowTop = (float)(row * cell);
    if (prevBottom > rowTop) return false;

    int lc = (int)(px + ox) / cell;
    int rc = (int)(px + ox + bw - 1) / cell;
    if (lc < 0) lc = 0;
    if (rc >= cols) rc = cols - 1;

    for (int c = lc; c <= rc; c++)
        if (lvl[row][c] == '-') return true;
    return false;
}

bool on_ground(char** lvl, float px, float py,
               int ox, int oy, int bw, int bh,
               int cell, int rows, int cols)
{
    float fy = py + oy + bh;
    int   cr = (int)fy / cell;
    if (cr < 0 || cr >= rows) return false;

    int lc = (int)(px + ox)          / cell;
    int rc = (int)(px + ox + bw - 1) / cell;
    if (lc < 0)     lc = 0;
    if (rc >= cols) rc = cols - 1;

    for (int c = lc; c <= rc; c++)
        if (lvl[cr][c] == '#') return true;
    return false;
}

bool on_ground_player(char** lvl, float px, float py, bool allowOneWay,
                      int ox, int oy, int bw, int bh,
                      int cell, int rows, int cols)
{
    float fy = py + oy + bh;
    int cr = (int)fy / cell;
    if (cr < 0 || cr >= rows) return false;

    int lc = (int)(px + ox) / cell;
    int rc = (int)(px + ox + bw - 1) / cell;
    if (lc < 0) lc = 0;
    if (rc >= cols) rc = cols - 1;
    for (int c = lc; c <= rc; c++)
    {
        if (lvl[cr][c] == '#') return true;
        if (allowOneWay && lvl[cr][c] == '-') return true;
    }
    return false;
}

bool floor_ahead(char** lvl, float px, float py, bool right,
                 int ox, int oy, int bw, int bh,
                 int cell, int rows, int cols)
{
    float cx = right ? (px + ox + bw + 2) : (px + ox - 2);
    int   col = (int)cx / cell;
    int   row = (int)(py + oy + bh) / cell;

    if (col < 0 || col >= cols || row < 0 || row >= rows) return false;
    return (lvl[row][col] == '#' || lvl[row][col] == '-');
}

void move_x(char** lvl, float& px, float py, float vx,
            int ox, int oy, int bw, int bh,
            int cell, int rows, int cols)
{
    if (vx == 0.0f) return;
    float dir   = (vx > 0.0f) ? 1.0f : -1.0f;
    int   steps = (int)(vx > 0.0f ? vx : -vx);

    for (int i = 0; i < steps; i++)
    {
        float tx = px + dir;
        if (check_tile(lvl, tx + ox, py + oy, bw, bh, cell, rows, cols))
            return;
        px = tx;
    }
}

bool move_y(char** lvl, float px, float& py, float vy,
            int ox, int oy, int bw, int bh,
            int cell, int rows, int cols)
{
    if (vy == 0.0f) return false;
    float dir   = (vy > 0.0f) ? 1.0f : -1.0f;
    int   steps = (int)(vy > 0.0f ? vy : -vy);

    for (int i = 0; i < steps; i++)
    {
        float ty = py + dir;
        if (check_tile(lvl, px + ox, ty + oy, bw, bh, cell, rows, cols))
            return true;
        py = ty;
    }
    return false;
}

bool move_player_y(char** lvl, float px, float& py, float vy, bool allowOneWay,
                   int ox, int oy, int bw, int bh,
                   int cell, int rows, int cols)
{
    if (vy == 0.0f) return false;
    float dir   = (vy > 0.0f) ? 1.0f : -1.0f;
    int   steps = (int)(vy > 0.0f ? vy : -vy);

    for (int i = 0; i < steps; i++)
    {
        float ty = py + dir;
        if (check_tile(lvl, px + ox, ty + oy, bw, bh, cell, rows, cols))
            return true;
        if (allowOneWay && dir > 0.0f &&
            check_one_way_collision(lvl, px, ty, py, ox, oy, bw, bh, cell, rows, cols))
            return true;
        py = ty;
    }
    return false;
}

bool aabb(float x1, float y1, int w1, int h1,
          float x2, float y2, int w2, int h2)
{
    return x1 < x2 + w2 && x1 + w1 > x2 &&
           y1 < y2 + h2 && y1 + h1 > y2;
}


// =====================================================================
// PLAYER ANIMATION INIT
// Spritesheet: Assets/Sprites/download.png  (1152 x 413)
// IntRects derived from alpha bounding boxes in each frame column.
// Character faces LEFT; horizontal flip uses negative width in get_current_frame.
// =====================================================================

void init_player_animations(Player& p)
{
    // --- P_IDLE ---
    p.anims[PlayerAnimState::P_IDLE].frameCount    = 2;
    p.anims[PlayerAnimState::P_IDLE].frameDuration = 0.5f;
    set_frame(p.anims[PlayerAnimState::P_IDLE], 0, 185, 42, 31, 39);
    set_frame(p.anims[PlayerAnimState::P_IDLE], 1, 220, 42, 31, 39);

    // --- P_WALK ---
    p.anims[PlayerAnimState::P_WALK].frameCount    = 5;
    p.anims[PlayerAnimState::P_WALK].frameDuration = 0.1f;
    set_frame(p.anims[PlayerAnimState::P_WALK], 0, 253, 42, 31, 39);
    set_frame(p.anims[PlayerAnimState::P_WALK], 1, 286, 42, 31, 39);
    set_frame(p.anims[PlayerAnimState::P_WALK], 2, 319, 42, 31, 39);
    set_frame(p.anims[PlayerAnimState::P_WALK], 3, 354, 39, 31, 41);
    set_frame(p.anims[PlayerAnimState::P_WALK], 4, 387, 39, 31, 42);

    // --- P_JUMP ---
    p.anims[PlayerAnimState::P_JUMP].frameCount    = 2;
    p.anims[PlayerAnimState::P_JUMP].frameDuration = 0.15f;
    set_frame(p.anims[PlayerAnimState::P_JUMP], 0,  20, 85, 32, 45);
    set_frame(p.anims[PlayerAnimState::P_JUMP], 1,  68, 85, 33, 43);

    // --- P_FALL ---
    p.anims[PlayerAnimState::P_FALL].frameCount    = 2;
    p.anims[PlayerAnimState::P_FALL].frameDuration = 0.2f;
    set_frame(p.anims[PlayerAnimState::P_FALL], 0, 118, 85, 32, 42);
    set_frame(p.anims[PlayerAnimState::P_FALL], 1, 170, 85, 29, 37);

    // --- P_VACUUM_RIGHT ---
    p.anims[PlayerAnimState::P_VACUUM_RIGHT].frameCount    = 4;
    p.anims[PlayerAnimState::P_VACUUM_RIGHT].frameDuration = 0.1f;
    set_frame(p.anims[PlayerAnimState::P_VACUUM_RIGHT], 0, 422, 39, 31, 41);
    set_frame(p.anims[PlayerAnimState::P_VACUUM_RIGHT], 1, 455, 39, 31, 42);
    set_frame(p.anims[PlayerAnimState::P_VACUUM_RIGHT], 2, 490, 39, 31, 42);
    set_frame(p.anims[PlayerAnimState::P_VACUUM_RIGHT], 3, 525, 31, 31, 42);

    // --- P_VACUUM_LEFT: same frames, flipped at draw time ---
    p.anims[PlayerAnimState::P_VACUUM_LEFT].frameCount    = 4;
    p.anims[PlayerAnimState::P_VACUUM_LEFT].frameDuration = 0.1f;
    set_frame(p.anims[PlayerAnimState::P_VACUUM_LEFT], 0, 422, 39, 31, 41);
    set_frame(p.anims[PlayerAnimState::P_VACUUM_LEFT], 1, 455, 39, 31, 42);
    set_frame(p.anims[PlayerAnimState::P_VACUUM_LEFT], 2, 490, 39, 31, 42);
    set_frame(p.anims[PlayerAnimState::P_VACUUM_LEFT], 3, 525, 31, 31, 42);

    // --- P_VACUUM_UP ---
    p.anims[PlayerAnimState::P_VACUUM_UP].frameCount    = 2;
    p.anims[PlayerAnimState::P_VACUUM_UP].frameDuration = 0.12f;
    set_frame(p.anims[PlayerAnimState::P_VACUUM_UP], 0, 560, 44, 31, 37);
    set_frame(p.anims[PlayerAnimState::P_VACUUM_UP], 1, 595, 46, 31, 35);

    // --- P_VACUUM_DOWN ---
    p.anims[PlayerAnimState::P_VACUUM_DOWN].frameCount    = 2;
    p.anims[PlayerAnimState::P_VACUUM_DOWN].frameDuration = 0.12f;
    set_frame(p.anims[PlayerAnimState::P_VACUUM_DOWN], 0, 632, 39, 26, 40);
    set_frame(p.anims[PlayerAnimState::P_VACUUM_DOWN], 1, 664, 40, 31, 39);

    // --- P_SHOOT ---
    p.anims[PlayerAnimState::P_SHOOT].frameCount    = 3;
    p.anims[PlayerAnimState::P_SHOOT].frameDuration = 0.1f;
    set_frame(p.anims[PlayerAnimState::P_SHOOT], 0, 739, 34, 34, 47);
    set_frame(p.anims[PlayerAnimState::P_SHOOT], 1, 782, 35, 37, 46);
    set_frame(p.anims[PlayerAnimState::P_SHOOT], 2, 834, 36, 29, 45);

    // --- P_HURT ---
    p.anims[PlayerAnimState::P_HURT].frameCount    = 2;
    p.anims[PlayerAnimState::P_HURT].frameDuration = 0.15f;
    set_frame(p.anims[PlayerAnimState::P_HURT], 0, 732, 90, 38, 40);
    set_frame(p.anims[PlayerAnimState::P_HURT], 1, 784, 86, 40, 44);
}

void init_player(Player& p)
{
    p.x          = 4.0f * CELL_SIZE;
    p.y          = (float)((MAP_ROWS - 4) * CELL_SIZE - P_HB_OY - P_HB_H);
    p.vx         = 0.0f;
    p.vy         = 0.0f;
    p.onGround   = true;
    p.facingRight= true;
    p.jumpReleased = true;
    p.dropTimer  = 0.0f;
    p.health     = 3;
    p.score      = 0;
    p.tookDamage = false;
    p.hurtTimer  = 0.0f;
    p.vacuuming  = false;
    p.vacuumDirX = 1;
    p.vacuumDirY = 0;
    p.capturedCount = 0;
    p.currentAnim   = PlayerAnimState::P_IDLE;
    p.animTimer     = 0.0f;

    for (int i = 0; i < MAX_CAPTURED; i++)
        p.capturedTypes[i] = EnemyType::INVALID_TYPE;

    init_player_animations(p);
}


// =====================================================================
// ENEMY ANIMATION INIT
// ghost.png / Skeleton.png / min1.png / min2.png - transparent backgrounds
// IntRects from alpha bounding-box analysis of each frame column.
// =====================================================================

void init_enemy_animations(Enemy& e)
{
    if (e.type == EnemyType::GHOST)
    {
        e.anims[EnemyAnimState::E_WALK].frameCount    = 4;
        e.anims[EnemyAnimState::E_WALK].frameDuration = 0.18f;
        set_frame(e.anims[EnemyAnimState::E_WALK], 0,   8,  9, 35, 29);
        set_frame(e.anims[EnemyAnimState::E_WALK], 1,  58,  9, 35, 29);
        set_frame(e.anims[EnemyAnimState::E_WALK], 2, 108,  9, 33, 29);
        set_frame(e.anims[EnemyAnimState::E_WALK], 3, 158,  9, 34, 29);

        e.anims[EnemyAnimState::E_IDLE].frameCount    = 2;
        e.anims[EnemyAnimState::E_IDLE].frameDuration = 0.3f;
        set_frame(e.anims[EnemyAnimState::E_IDLE], 0, 214,  8, 34, 30);
        set_frame(e.anims[EnemyAnimState::E_IDLE], 1, 268,  9, 30, 29);

        e.anims[EnemyAnimState::E_STUNNED].frameCount    = 2;
        e.anims[EnemyAnimState::E_STUNNED].frameDuration = 0.12f;
        set_frame(e.anims[EnemyAnimState::E_STUNNED], 0, 319,  9, 37, 29);
        set_frame(e.anims[EnemyAnimState::E_STUNNED], 1, 369, 10, 36, 28);

        e.anims[EnemyAnimState::E_CAPTURED].frameCount    = 1;
        e.anims[EnemyAnimState::E_CAPTURED].frameDuration = 1.0f;
        set_frame(e.anims[EnemyAnimState::E_CAPTURED], 0, 426, 11, 36, 27);

        e.anims[EnemyAnimState::E_DEATH].frameCount    = 3;
        e.anims[EnemyAnimState::E_DEATH].frameDuration = 0.18f;
        set_frame(e.anims[EnemyAnimState::E_DEATH], 0, 632,  8, 34, 30);
        set_frame(e.anims[EnemyAnimState::E_DEATH], 1, 684,  8, 32, 30);
        set_frame(e.anims[EnemyAnimState::E_DEATH], 2, 741,  9, 30, 27);
    }
    else if (e.type == EnemyType::SKELETON)
    {
        e.anims[EnemyAnimState::E_WALK].frameCount    = 8;
        e.anims[EnemyAnimState::E_WALK].frameDuration = 0.1f;
        set_frame(e.anims[EnemyAnimState::E_WALK], 0,   8, 34, 32, 38);
        set_frame(e.anims[EnemyAnimState::E_WALK], 1,  60, 34, 36, 38);
        set_frame(e.anims[EnemyAnimState::E_WALK], 2, 112, 34, 33, 38);
        set_frame(e.anims[EnemyAnimState::E_WALK], 3, 149, 34, 30, 38);
        set_frame(e.anims[EnemyAnimState::E_WALK], 4, 193, 33, 24, 39);
        set_frame(e.anims[EnemyAnimState::E_WALK], 5, 223, 34, 26, 38);
        set_frame(e.anims[EnemyAnimState::E_WALK], 6, 261, 33, 24, 39);
        set_frame(e.anims[EnemyAnimState::E_WALK], 7, 291, 34, 31, 38);

        e.anims[EnemyAnimState::E_IDLE].frameCount    = 4;
        e.anims[EnemyAnimState::E_IDLE].frameDuration = 0.2f;
        set_frame(e.anims[EnemyAnimState::E_IDLE], 0, 538, 30, 29, 42);
        set_frame(e.anims[EnemyAnimState::E_IDLE], 1, 570, 38, 31, 34);
        set_frame(e.anims[EnemyAnimState::E_IDLE], 2, 605, 30, 31, 42);
        set_frame(e.anims[EnemyAnimState::E_IDLE], 3, 659, 37, 31, 35);

        e.anims[EnemyAnimState::E_STUNNED].frameCount    = 4;
        e.anims[EnemyAnimState::E_STUNNED].frameDuration = 0.12f;
        set_frame(e.anims[EnemyAnimState::E_STUNNED], 0, 768, 33, 32, 39);
        set_frame(e.anims[EnemyAnimState::E_STUNNED], 1, 802, 31, 32, 41);
        set_frame(e.anims[EnemyAnimState::E_STUNNED], 2, 844, 38, 30, 34);
        set_frame(e.anims[EnemyAnimState::E_STUNNED], 3, 880, 40, 27, 32);

        e.anims[EnemyAnimState::E_CAPTURED].frameCount    = 1;
        e.anims[EnemyAnimState::E_CAPTURED].frameDuration = 1.0f;
        set_frame(e.anims[EnemyAnimState::E_CAPTURED], 0, 913, 49, 37, 22);

        e.anims[EnemyAnimState::E_DEATH].frameCount    = 3;
        e.anims[EnemyAnimState::E_DEATH].frameDuration = 0.2f;
        set_frame(e.anims[EnemyAnimState::E_DEATH], 0, 965, 51, 26, 13);
        set_frame(e.anims[EnemyAnimState::E_DEATH], 1, 1002, 41, 28, 31);
        set_frame(e.anims[EnemyAnimState::E_DEATH], 2, 1040, 40, 32, 32);
    }
    else if (e.type == EnemyType::MINION)
    {
        // min1.png frame 0; min2.png frame 1 during E_WALK (texture swapped at draw)
        e.anims[EnemyAnimState::E_WALK].frameCount    = 2;
        e.anims[EnemyAnimState::E_WALK].frameDuration = 0.25f;
        set_frame(e.anims[EnemyAnimState::E_WALK], 0, 0, 3, 60, 57);
        set_frame(e.anims[EnemyAnimState::E_WALK], 1, 2, 4, 61, 57);

        e.anims[EnemyAnimState::E_IDLE].frameCount    = 1;
        e.anims[EnemyAnimState::E_IDLE].frameDuration = 0.3f;
        set_frame(e.anims[EnemyAnimState::E_IDLE], 0, 0, 3, 60, 57);

        e.anims[EnemyAnimState::E_STUNNED].frameCount    = 1;
        e.anims[EnemyAnimState::E_STUNNED].frameDuration = 0.12f;
        set_frame(e.anims[EnemyAnimState::E_STUNNED], 0, 0, 3, 60, 57);

        e.anims[EnemyAnimState::E_CAPTURED].frameCount    = 1;
        e.anims[EnemyAnimState::E_CAPTURED].frameDuration = 1.0f;
        set_frame(e.anims[EnemyAnimState::E_CAPTURED], 0, 0, 3, 60, 57);

        e.anims[EnemyAnimState::E_DEATH].frameCount    = 1;
        e.anims[EnemyAnimState::E_DEATH].frameDuration = 0.18f;
        set_frame(e.anims[EnemyAnimState::E_DEATH], 0, 2, 4, 61, 57);
    }
}

void init_enemy(Enemy& e, EnemyType type, float sx, float sy,
                Texture& ghostTex, Texture& skelTex, Texture& minionTex)
{
    e.x           = sx;
    e.y           = sy;
    e.vx          = 0.0f;
    e.vy          = 0.0f;
    e.active      = true;
    e.facingRight = true;
    e.type        = type;
    e.aiState     = EnemyAIState::AI_PATROL;
    e.stateTimer  = 0.0f;
    e.currentAnim = EnemyAnimState::E_WALK;
    e.animTimer   = 0.0f;
    e.scale       = 2.0f;

    if (type == EnemyType::GHOST)
    {
        e.vx            = GHOST_SPEED;
        e.pauseInterval = 3.0f + (float)(rand() % 30) / 10.0f;
        e.pauseDuration = 0.5f + (float)(rand() % 10) / 10.0f;
        e.hbOX = 2; e.hbOY = 2; e.hbW = 30; e.hbH = 24;
        e.sprite.setTexture(ghostTex);
    }
    else if (type == EnemyType::SKELETON)
    {
        e.vx            = SKELETON_SPEED;
        e.pauseInterval = 2.0f + (float)(rand() % 20) / 10.0f;
        e.pauseDuration = 0.3f + (float)(rand() % 10) / 10.0f;
        e.hbOX = 2; e.hbOY = 2; e.hbW = 26; e.hbH = 32;
        e.sprite.setTexture(skelTex);
    }
    else if (type == EnemyType::MINION)
    {
        e.vx            = GHOST_SPEED;
        e.pauseInterval = 2.0f + (float)(rand() % 20) / 10.0f;
        e.pauseDuration = 0.4f + (float)(rand() % 10) / 10.0f;
        e.hbOX = 4; e.hbOY = 4; e.hbW = 24; e.hbH = 24;
        e.sprite.setTexture(minionTex);
    }

    e.sprite.setScale(e.scale, e.scale);
    init_enemy_animations(e);
}

// Spawn enemies for the given level (0-based index)
int spawn_enemies(Enemy enemies[], int levelIndex,
                  Texture& ghostTex, Texture& skelTex, Texture& minionTex)
{
    int count = 0;
    if (levelIndex == BOSS_LEVEL_INDEX)
        return 0;

    int gc = LEVEL_GHOST_COUNT[levelIndex];
    int sc = LEVEL_SKELETON_COUNT[levelIndex];

    int gSpacing = (MAP_COLS - 2) / (gc + 1);
    if (gSpacing < 1) gSpacing = 1;

    int rows4[4] = { 6, 16, 26, 36 };
    for (int i = 0; i < gc && count < MAX_ENEMIES; i++)
    {
        int col = 1 + gSpacing * (i + 1);
        if (col >= MAP_COLS - 1) col = MAP_COLS - 2;
        int row = rows4[i % 4];
        init_enemy(enemies[count++], EnemyType::GHOST,
                   (float)(col * CELL_SIZE),
                   (float)(row * CELL_SIZE) + 16.0f,
                   ghostTex, skelTex, minionTex);
    }

    int sRows[4] = { 10, 20, 30, 40 };
    int sSpacing = (MAP_COLS - 2) / (sc + 1);
    if (sSpacing < 1) sSpacing = 1;

    for (int i = 0; i < sc && count < MAX_ENEMIES; i++)
    {
        int col = 1 + sSpacing * (i + 1);
        if (col >= MAP_COLS - 1) col = MAP_COLS - 2;
        int row = sRows[i % 4];
        init_enemy(enemies[count++], EnemyType::SKELETON,
                   (float)(col * CELL_SIZE),
                   (float)(row * CELL_SIZE - 80),
                   ghostTex, skelTex, minionTex);
    }

    return count;
}

void clear_enemies(Enemy enemies[], int& enemyCount)
{
    for (int i = 0; i < enemyCount; i++)
        enemies[i].active = false;
    enemyCount = 0;
}

void init_boss(Boss& boss, Texture& octopusTex)
{
    boss.x            = WORLD_W / 2.0f - 80.0f;
    boss.y            = 48.0f;
    boss.vx           = 1.5f;
    boss.vy           = 0.0f;
    boss.health       = 5;
    boss.active       = true;
    boss.stateTimer   = 0.0f;
    boss.spawnTimer   = 0.0f;
    boss.tentacleTimer = 0.0f;
    boss.hbOX         = 16;
    boss.hbOY         = 16;
    boss.hbW          = 96;
    boss.hbH          = 72;
    boss.texture      = &octopusTex;
    boss.sprite.setTexture(octopusTex);
    boss.sprite.setTextureRect(IntRect(2, 0, 68, 67));
    boss.sprite.setScale(2.0f, 2.0f);
}

void spawn_boss_minion(Enemy enemies[], int& enemyCount,
                       Boss& boss, Texture& ghostTex,
                       Texture& skelTex, Texture& minionTex)
{
    if (!boss.active || enemyCount >= MAX_ENEMIES) return;

    float spawnX = boss.x + (float)(rand() % 80);
    float spawnY = boss.y + 120.0f;
    init_enemy(enemies[enemyCount], EnemyType::MINION,
               spawnX, spawnY, ghostTex, skelTex, minionTex);
    enemyCount++;
}

void update_boss(Boss& boss, Enemy enemies[], int& enemyCount,
                 Texture& ghostTex, Texture& skelTex,
                 Texture& minionTex, float dt)
{
    if (!boss.active) return;

    boss.stateTimer += dt;
    boss.spawnTimer += dt;

    boss.x += boss.vx;
    if (boss.x < 64.0f || boss.x > WORLD_W - 192.0f)
        boss.vx = -boss.vx;

    if (boss.spawnTimer >= 2.5f)
    {
        spawn_boss_minion(enemies, enemyCount, boss, ghostTex, skelTex, minionTex);
        boss.spawnTimer = 0.0f;
    }
}

void init_tentacle(Tentacle& t, Texture& tentacleTex)
{
    t.active     = false;
    t.lifeTimer  = 0.0f;
    t.animTimer  = 0.0f;
    t.segment    = 0;
    t.x          = 0.0f;
    t.y          = 0.0f;
    t.sprite.setTexture(tentacleTex);
    t.sprite.setTextureRect(get_tentacle_segment_rect(0));
    t.sprite.setScale(1.5f, 1.5f);
}

void spawn_tentacle(Tentacle tentacles[], int maxTentacles,
                    Texture& tentacleTex)
{
    for (int i = 0; i < maxTentacles; i++)
    {
        if (!tentacles[i].active)
        {
            tentacles[i].active    = true;
            tentacles[i].lifeTimer = 1.5f + (float)(rand() % 20) / 10.0f;
            tentacles[i].animTimer = 0.0f;
            tentacles[i].segment   = rand() % 3;
            tentacles[i].x         = (float)(64 + (rand() % (MAP_COLS - 4)) * CELL_SIZE);
            tentacles[i].y         = (float)(128 + (rand() % 8) * CELL_SIZE);
            tentacles[i].sprite.setTexture(tentacleTex);
            tentacles[i].sprite.setTextureRect(get_tentacle_segment_rect(tentacles[i].segment));
            tentacles[i].sprite.setPosition(tentacles[i].x, tentacles[i].y);
            return;
        }
    }
}

void update_tentacles(Tentacle tentacles[], int maxTentacles,
                      Boss& boss, Texture& tentacleTex, float dt)
{
    if (!boss.active) return;

    boss.tentacleTimer += dt;
    if (boss.tentacleTimer >= 4.0f)
    {
        spawn_tentacle(tentacles, maxTentacles, tentacleTex);
        boss.tentacleTimer = 0.0f;
    }

    for (int i = 0; i < maxTentacles; i++)
    {
        if (!tentacles[i].active) continue;
        tentacles[i].lifeTimer -= dt;
        tentacles[i].animTimer += dt;
        if (tentacles[i].animTimer >= 0.12f)
        {
            tentacles[i].animTimer = 0.0f;
            tentacles[i].segment   = (tentacles[i].segment + 1) % 3;
            tentacles[i].sprite.setTextureRect(get_tentacle_segment_rect(tentacles[i].segment));
        }
        if (tentacles[i].lifeTimer <= 0.0f)
            tentacles[i].active = false;
    }
}

void reset_player_for_level(Player& player)
{
    player.x             = 4.0f * CELL_SIZE;
    player.y             = (float)((MAP_ROWS - 4) * CELL_SIZE - P_HB_OY - P_HB_H);
    player.vx            = 0.0f;
    player.vy            = 0.0f;
    player.onGround      = true;
    player.facingRight   = true;
    player.jumpReleased  = true;
    player.dropTimer     = 0.0f;
    player.health        = 3;
    player.tookDamage    = false;
    player.hurtTimer     = 0.0f;
    player.vacuuming     = false;
    player.vacuumDirX    = 1;
    player.vacuumDirY    = 0;
    player.capturedCount = 0;
    player.currentAnim   = PlayerAnimState::P_IDLE;
    player.animTimer     = 0.0f;

    for (int i = 0; i < MAX_CAPTURED; i++)
        player.capturedTypes[i] = EnemyType::INVALID_TYPE;
}


// =====================================================================
// ENEMY AI UPDATE
// =====================================================================

void update_enemy(Enemy& e, char** lvl, float dt)
{
    if (!e.active) return;
    if (e.aiState == EnemyAIState::AI_CAPTURED ||
        e.aiState == EnemyAIState::AI_DEAD) return;

    e.stateTimer += dt;
    e.animTimer  += dt;

    // Stunned: stay still, show stunned animation
    if (e.aiState == EnemyAIState::AI_STUNNED)
    {
        e.currentAnim = EnemyAnimState::E_STUNNED;
        return;
    }

    // ---- GHOST / MINION AI ----
    if (e.type == EnemyType::GHOST || e.type == EnemyType::MINION)
    {
        if (e.aiState == EnemyAIState::AI_PATROL)
        {
            e.currentAnim = EnemyAnimState::E_WALK;
            float spd  = e.facingRight ? GHOST_SPEED : -GHOST_SPEED;
            float nx   = e.x + spd;
            float hx   = nx + e.hbOX;
            float hy   = e.y + e.hbOY;

            if (check_tile(lvl, hx, hy, e.hbW, e.hbH, CELL_SIZE, MAP_ROWS, MAP_COLS))
                e.facingRight = !e.facingRight;
            else
                e.x = nx;

            if (e.stateTimer >= e.pauseInterval)
            {
                e.aiState    = EnemyAIState::AI_PAUSE;
                e.stateTimer = 0.0f;
            }
        }
        else if (e.aiState == EnemyAIState::AI_PAUSE)
        {
            e.currentAnim = EnemyAnimState::E_IDLE;
            if (e.stateTimer >= e.pauseDuration)
            {
                e.aiState       = EnemyAIState::AI_PATROL;
                e.stateTimer    = 0.0f;
                if (rand() % 3 == 0) e.facingRight = !e.facingRight;
                e.pauseInterval = 3.0f + (float)(rand() % 30) / 10.0f;
            }
        }
    }
    // ---- SKELETON AI ----
    else if (e.type == EnemyType::SKELETON)
    {
        // Apply gravity
        e.vy += GRAVITY_ACCEL;
        if (e.vy > TERMINAL_VELOCITY) e.vy = TERMINAL_VELOCITY;

        if (e.aiState == EnemyAIState::AI_PATROL)
        {
            e.currentAnim = EnemyAnimState::E_WALK;
            float spd = e.facingRight ? SKELETON_SPEED : -SKELETON_SPEED;
            float tx  = e.x + spd;

            bool wallAhead = check_tile(lvl, tx + e.hbOX, e.y + e.hbOY,
                                        e.hbW, e.hbH, CELL_SIZE, MAP_ROWS, MAP_COLS);
            bool edgeAhead = !floor_ahead(lvl, e.x, e.y, e.facingRight,
                                          e.hbOX, e.hbOY, e.hbW, e.hbH,
                                          CELL_SIZE, MAP_ROWS, MAP_COLS);

            if (wallAhead)
            {
                e.facingRight = !e.facingRight;
            }
            else if (edgeAhead)
            {
                if (rand() % 4 == 0 && on_ground(lvl, e.x, e.y,
                                                  e.hbOX, e.hbOY, e.hbW, e.hbH,
                                                  CELL_SIZE, MAP_ROWS, MAP_COLS))
                    e.vy = SKELETON_JUMP;
                else
                    e.facingRight = !e.facingRight;
            }
            else
            {
                e.x = tx;
            }

            if (e.stateTimer >= e.pauseInterval)
            {
                e.aiState    = EnemyAIState::AI_PAUSE;
                e.stateTimer = 0.0f;
            }
        }
        else if (e.aiState == EnemyAIState::AI_PAUSE)
        {
            e.currentAnim = EnemyAnimState::E_IDLE;
            if (e.stateTimer >= e.pauseDuration)
            {
                e.aiState       = EnemyAIState::AI_PATROL;
                e.stateTimer    = 0.0f;
                if (rand() % 3 == 0) e.facingRight = !e.facingRight;
                e.pauseInterval = 2.0f + (float)(rand() % 20) / 10.0f;
            }
        }

        // Vertical movement with collision
        if (move_y(lvl, e.x, e.y, e.vy,
                   e.hbOX, e.hbOY, e.hbW, e.hbH,
                   CELL_SIZE, MAP_ROWS, MAP_COLS))
            e.vy = 0.0f;
    }
}


// =====================================================================
// PROJECTILE FUNCTIONS
// =====================================================================

void init_projectile(Projectile& pr)
{
    pr.active       = false;
    pr.rolling      = false;
    pr.x = pr.y     = 0.0f;
    pr.vx = pr.vy   = 0.0f;
    pr.rollingSpeed = 8.0f;
    pr.hbW = 32; pr.hbH = 32;
    pr.sourceType   = EnemyType::INVALID_TYPE;
}

void fire_projectile(Projectile projs[], int maxProj,
                     Player& p, Texture& ghostTex,
                     Texture& skelTex, Texture& minionTex)
{
    if (p.capturedCount <= 0) return;

    int slot = -1;
    for (int i = 0; i < maxProj; i++)
        if (!projs[i].active) { slot = i; break; }
    if (slot == -1) return;

    // Pop LIFO
    p.capturedCount--;
    EnemyType type = p.capturedTypes[p.capturedCount];
    p.capturedTypes[p.capturedCount] = EnemyType::INVALID_TYPE;

    Projectile& pr = projs[slot];
    pr.active     = true;
    pr.sourceType = type;
    pr.x = p.x + P_HB_OX;
    pr.y = p.y + P_HB_OY;
    pr.vy = 0.0f;

    // Inherit vacuum direction
    if (p.vacuumDirY == -1)
    {
        pr.vx = 0;  pr.vy = -pr.rollingSpeed;  pr.rolling = false;
    }
    else if (p.vacuumDirY == 1)
    {
        pr.vx = 0;  pr.vy = pr.rollingSpeed;   pr.rolling = false;
    }
    else
    {
        pr.vx      = p.facingRight ? pr.rollingSpeed : -pr.rollingSpeed;
        pr.vy      = 0.0f;
        pr.rolling = true;
    }

    if (type == EnemyType::GHOST)
    {
        pr.sprite.setTexture(ghostTex);
        pr.sprite.setTextureRect(IntRect(426, 11, 36, 27));
    }
    else if (type == EnemyType::MINION)
    {
        pr.sprite.setTexture(minionTex);
        pr.sprite.setTextureRect(IntRect(0, 3, 60, 57));
    }
    else
    {
        pr.sprite.setTexture(skelTex);
        pr.sprite.setTextureRect(IntRect(913, 49, 37, 22));
    }
    pr.sprite.setScale(2.0f, 2.0f);
}

void update_projectile(Projectile& pr, char** lvl)
{
    if (!pr.active) return;

    if (pr.rolling)
    {
        float nx = pr.x + pr.vx;
        if (check_tile(lvl, nx + 4, pr.y + 4, pr.hbW, pr.hbH,
                       CELL_SIZE, MAP_ROWS, MAP_COLS))
            pr.vx = -pr.vx;
        else
            pr.x = nx;

        if (!on_ground(lvl, pr.x, pr.y, 4, 4, pr.hbW, pr.hbH,
                       CELL_SIZE, MAP_ROWS, MAP_COLS))
        {
            pr.vy += GRAVITY_ACCEL;
            if (pr.vy > TERMINAL_VELOCITY) pr.vy = TERMINAL_VELOCITY;
        }
        else
        {
            pr.vy = 0.0f;
        }
    }
    else
    {
        pr.x  += pr.vx;
        pr.vy += GRAVITY_ACCEL * 0.5f;
    }

    if (move_y(lvl, pr.x, pr.y, pr.vy,
               4, 4, pr.hbW, pr.hbH,
               CELL_SIZE, MAP_ROWS, MAP_COLS))
    {
        if (!pr.rolling && pr.vy > 0)
        {
            pr.rolling = true;
            pr.vx = (pr.vx != 0.0f) ? (pr.vx > 0 ? pr.rollingSpeed : -pr.rollingSpeed)
                                     : pr.rollingSpeed;
        }
        pr.vy = 0.0f;
    }

    if (pr.x < -200 || pr.x > WORLD_W + 200 ||
        pr.y < -200 || pr.y > WORLD_H + 200)
        pr.active = false;
}


int get_capture_score(EnemyType type)
{
    if (type == EnemyType::GHOST) return SCORE_GHOST;
    if (type == EnemyType::SKELETON) return SCORE_SKELETON;
    return 50;
}

int get_defeat_score(EnemyType type)
{
    return get_capture_score(type);
}

// =====================================================================
// UNIT TESTS  (run at startup to verify enum classes)
// =====================================================================
void run_tests()
{
    PlayerAnimState s = PlayerAnimState::P_WALK;
    if (s != PlayerAnimState::P_WALK)    throw runtime_error("P_WALK eq failed");
    if (s.getValue() != 1)               throw runtime_error("P_WALK value failed");

    int count = 0;
    for (int i = 0; i < PlayerAnimState::COUNT; i++)
    {
        PlayerAnimState ps = PlayerAnimState::fromInt(i);
        if (ps.getValue() == i) count++;
    }
    if (count != 10) throw runtime_error("PlayerAnimState iteration failed");

    EnemyType et = EnemyType::GHOST;
    if (string(et.toString()) != "GHOST") throw runtime_error("EnemyType toString failed");

    cout << "All tests passed." << endl;
}


// =====================================================================
// MAIN
// =====================================================================
int main()
{
    run_tests();
    srand(42);

    RenderWindow window(VideoMode(SCREEN_W, SCREEN_H), "Tumble POP",
                        Style::Close | Style::Titlebar);
    window.setFramerateLimit(60);

    // ------------------------------------------------------------------
    // TEXTURES
    // ------------------------------------------------------------------
    Texture bgTex, blockTex, pillarTex, playerTex, ghostTex, skelTex, lifeTex;
    Texture menuBgTex, startTex, octopusTex, minionTex, minionTex2, tentacleTex;

    bgTex.loadFromFile    ("Assets/Sprites/bg.png");
    blockTex.loadFromFile ("Assets/Sprites/block1.png");
    pillarTex.loadFromFile("Assets/Sprites/pillar.png");
    playerTex.loadFromFile("Assets/Sprites/download.png");
    ghostTex.loadFromFile ("Assets/Sprites/ghost.png");
    skelTex.loadFromFile  ("Assets/Sprites/Skeleton.png");
    lifeTex.loadFromFile  ("Assets/Sprites/life.png");
    
    menuBgTex.loadFromFile("Assets/Sprites/bgs.png");
    startTex.loadFromFile ("Assets/Sprites/start.png");
    octopusTex.loadFromFile("Assets/Octopus.png");
    minionTex.loadFromFile("Assets/min1.png");
    minionTex2.loadFromFile("Assets/min2.png");
    tentacleTex.loadFromFile("Assets/Tentacles.png");

    // life.png: 5 heart states on transparent background (alpha-derived rects)
    const int HEART_FRAME_W = 158;
    const int HEART_FRAME_H = 136;
    const int HEART_FULL_X  = 24;
    const int HEART_EMPTY_X = 796;
    const int HEART_TOP_Y   = 51;

    // ------------------------------------------------------------------
    // SPRITES
    // ------------------------------------------------------------------
    // Scaled slightly larger than the screen so it can parallax-scroll
    // without revealing its edges.
    Sprite bgSprite;
    bgSprite.setTexture(bgTex);
    bgSprite.setScale((float)(SCREEN_W + 520) / (float)bgTex.getSize().x,
                      (float)(SCREEN_H + 420) / (float)bgTex.getSize().y);

    Sprite menuBgSprite;
    menuBgSprite.setTexture(menuBgTex);
    menuBgSprite.setScale((float)SCREEN_W / (float)menuBgTex.getSize().x,
                          (float)SCREEN_H / (float)menuBgTex.getSize().y);

    Sprite startSprite;
    startSprite.setTexture(startTex);
    startSprite.setPosition(SCREEN_W / 2.0f - startTex.getSize().x / 2.0f,
                            SCREEN_H / 2.0f + 100.0f);

    Sprite blockSprite;
    Sprite platformSprite;
    blockSprite.setTexture(blockTex);
    platformSprite.setTexture(pillarTex);

    // Life / health hearts (3 hearts)
    Sprite heartSprite[3];
    for (int i = 0; i < 3; i++)
    {
        heartSprite[i].setTexture(lifeTex);
        heartSprite[i].setTextureRect(IntRect(HEART_FULL_X, HEART_TOP_Y,
                                              HEART_FRAME_W, HEART_FRAME_H));
        heartSprite[i].setScale(0.18f, 0.18f);
        heartSprite[i].setPosition(SCREEN_W - 110.0f + i * 32.0f, 8.0f);
    }

    // ------------------------------------------------------------------
    // FONT & HUD TEXT
    // ------------------------------------------------------------------
    Font hudFont;
    hudFont.loadFromFile("Assets/Font/arial.ttf");

    Text scoreText;
    scoreText.setFont(hudFont);
    scoreText.setCharacterSize(24);
    scoreText.setFillColor(Color::White);
    scoreText.setPosition(10.0f, 8.0f);

    Text capturedText;
    capturedText.setFont(hudFont);
    capturedText.setCharacterSize(20);
    capturedText.setFillColor(Color::Yellow);
    capturedText.setPosition(10.0f, 36.0f);

    Text levelText;
    levelText.setFont(hudFont);
    levelText.setCharacterSize(20);
    levelText.setFillColor(Color(200, 200, 255));
    levelText.setPosition(SCREEN_W / 2.0f - 60.0f, 8.0f);

    // ---- SELECTION SCREEN UI ----------------------------------------
    auto centerText = [](Text& t, float cx, float y)
    {
        FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2.0f, b.top + b.height / 2.0f);
        t.setPosition(cx, y);
    };

    Text menuTitle;
    menuTitle.setFont(hudFont);
    menuTitle.setCharacterSize(96);
    menuTitle.setStyle(Text::Bold);
    menuTitle.setFillColor(Color(255, 238, 130));
    menuTitle.setString("TUMBLE  POP");

    Text menuTitleShadow = menuTitle;
    menuTitleShadow.setFillColor(Color(20, 10, 40, 200));

    Text menuSubtitle;
    menuSubtitle.setFont(hudFont);
    menuSubtitle.setCharacterSize(30);
    menuSubtitle.setFillColor(Color(180, 220, 255));
    menuSubtitle.setString("D E L U X E   E D I T I O N");

    Text menuPrompt;
    menuPrompt.setFont(hudFont);
    menuPrompt.setCharacterSize(34);
    menuPrompt.setStyle(Text::Bold);
    menuPrompt.setFillColor(Color::White);
    menuPrompt.setString("PRESS  ENTER  TO  START");

    Text menuControls;
    menuControls.setFont(hudFont);
    menuControls.setCharacterSize(19);
    menuControls.setFillColor(Color(190, 200, 230));
    menuControls.setString("Arrows: Move / Jump (Up) / Drop (Down)    WASD: Aim Vacuum    Space: Suck    E: Shoot    Q: Burst");

    // Character cards
    const float CARD_W = 380.0f, CARD_H = 470.0f, CARD_Y = 300.0f;
    const float cardCX[2] = { 330.0f, 950.0f };   // 0 = yellow, 1 = green

    RectangleShape card[2];
    for (int i = 0; i < 2; i++)
    {
        card[i].setSize(Vector2f(CARD_W, CARD_H));
        card[i].setOrigin(CARD_W / 2.0f, CARD_H / 2.0f);
        card[i].setPosition(cardCX[i], CARD_Y + CARD_H / 2.0f);
        card[i].setFillColor(Color(18, 16, 38, 200));
    }

    // Character previews (cropped from the player sheet; faces left -> flip)
    Sprite prevSprite[2];
    IntRect prevRect[2] = { IntRect(185, 218, 31, 39), IntRect(185, 42, 31, 39) };
    for (int i = 0; i < 2; i++)
    {
        prevSprite[i].setTexture(playerTex);
        IntRect r = prevRect[i];
        r.left += r.width; r.width = -r.width;   // face right
        prevSprite[i].setTextureRect(r);
        prevSprite[i].setScale(6.5f, 6.5f);
        prevSprite[i].setOrigin(15.5f, 19.5f);
        prevSprite[i].setPosition(cardCX[i], CARD_Y + 150.0f);
    }

    Text cardName[2];
    const char* cardNameStr[2] = { "YELLOW  POPPER", "GREEN  POPPER" };
    Color cardAccent[2] = { Color(255, 214, 90), Color(150, 240, 150) };
    for (int i = 0; i < 2; i++)
    {
        cardName[i].setFont(hudFont);
        cardName[i].setCharacterSize(30);
        cardName[i].setStyle(Text::Bold);
        cardName[i].setString(cardNameStr[i]);
    }

    Text cardStat[2];
    cardStat[0].setString("SPEED      ****\nVACUUM    **\nA quick, nimble\nbug-buster.");
    cardStat[1].setString("SPEED      **\nVACUUM    ****\nStrong pull,\nsteady pace.");
    for (int i = 0; i < 2; i++)
    {
        cardStat[i].setFont(hudFont);
        cardStat[i].setCharacterSize(22);
        cardStat[i].setFillColor(Color(220, 225, 240));
        FloatRect b = cardStat[i].getLocalBounds();
        cardStat[i].setOrigin(b.left + b.width / 2.0f, 0.0f);
        cardStat[i].setPosition(cardCX[i], CARD_Y + 290.0f);
    }

    Text overlayText;
    overlayText.setFont(hudFont);
    overlayText.setCharacterSize(48);
    overlayText.setFillColor(Color::White);

    // ------------------------------------------------------------------
    // MUSIC  (two tracks: level music + bonus/win track)
    // ------------------------------------------------------------------
    Music trackLevel, trackWin;
    trackLevel.openFromFile("Assets/Sound/mus.ogg");
    trackLevel.setVolume(35.0f);
    trackLevel.setLoop(true);

    trackWin.openFromFile("Assets/Sound/1.ogg");
    trackWin.setVolume(50.0f);
    trackWin.setLoop(false);

    // ------------------------------------------------------------------
    // LEVEL SYSTEM STATE
    // ------------------------------------------------------------------
    int       currentLevel   = 0;
    GameState gameState      = GameState::GS_MENU;
    float     overlayTimer   = 0.0f;
    bool      noDamageRun    = true;
    bool      menuStartReady = true;
    int       selectedCharacter = 0; // 0 yellow, 1 green
    bool      menuSelectReleased = true;
    float     menuTime          = 0.0f;

    // ------------------------------------------------------------------
    // LEVEL GRID
    // ------------------------------------------------------------------
    char** lvl = create_level(MAP_ROWS, MAP_COLS);
    generate_level_layout(lvl, currentLevel);

    // ------------------------------------------------------------------
    // PLAYER
    // ------------------------------------------------------------------
    Player player;
    player.texture = playerTex;
    player.sprite.setTexture(player.texture);
    player.sprite.setScale(PLAYER_SCALE, PLAYER_SCALE);
    init_player(player);

    // ------------------------------------------------------------------
    // ENEMIES / BOSS / TENTACLES
    // ------------------------------------------------------------------
    Enemy enemies[MAX_ENEMIES];
    int   enemyCount = 0;

    Boss boss;
    boss.active = false;

    Tentacle tentacles[MAX_TENTACLES];
    for (int i = 0; i < MAX_TENTACLES; i++)
        init_tentacle(tentacles[i], tentacleTex);

    // ------------------------------------------------------------------
    // PROJECTILES
    // ------------------------------------------------------------------
    Projectile projs[MAX_PROJECTILES];
    for (int i = 0; i < MAX_PROJECTILES; i++)
        init_projectile(projs[i]);

    // ------------------------------------------------------------------
    // GAME CLOCK
    // ------------------------------------------------------------------
    Clock gameClock;
    float shootCooldown = 0.0f;
    float camX = 0.0f;
    float camY = 0.0f;
    Event ev;

    // ==================================================================
    // GAME LOOP
    // ==================================================================
    while (window.isOpen())
    {
        float dt = gameClock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;
        float speedMul = 1.0f;
        float vacuumMul = 1.0f;
        bool allowOneWay = true;

        // ---- EVENTS ----
        while (window.pollEvent(ev))
        {
            if (ev.type == Event::Closed)
                window.close();
        }
        if (Keyboard::isKeyPressed(Keyboard::Escape))
            window.close();

        // ---- MENU STATE ----
        if (gameState == GameState::GS_MENU)
        {
            menuTime += dt;
            bool leftSelect = Keyboard::isKeyPressed(Keyboard::Left);
            bool rightSelect = Keyboard::isKeyPressed(Keyboard::Right);
            if ((leftSelect || rightSelect) && menuSelectReleased)
            {
                if (leftSelect) selectedCharacter = 0;
                if (rightSelect) selectedCharacter = 1;
                menuSelectReleased = false;
            }
            if (!leftSelect && !rightSelect)
                menuSelectReleased = true;

            bool startKey = Keyboard::isKeyPressed(Keyboard::Enter);
            if (startKey && menuStartReady)
            {
                gameState      = GameState::GS_PLAYING;
                currentLevel   = 0;
                noDamageRun    = true;
                generate_level_layout(lvl, currentLevel);
                player.score = 0;
                reset_player_for_level(player);
                player.vacuumDirX = 1;
                // Tint the in-game model to match the chosen popper.
                player.sprite.setColor(selectedCharacter == 0
                                       ? Color(255, 232, 140) : Color::White);
                clear_enemies(enemies, enemyCount);
                enemyCount = spawn_enemies(enemies, currentLevel,
                                           ghostTex, skelTex, minionTex);
                boss.active = false;
                for (int i = 0; i < MAX_PROJECTILES; i++)
                    init_projectile(projs[i]);
                trackLevel.play();
                menuStartReady = false;
            }
            if (!startKey)
                menuStartReady = true;

            goto render;
        }

        // ---- OVERLAY STATES (LEVEL CLEAR / GAME OVER / WIN) ----
        if (gameState != GameState::GS_PLAYING)
        {
            overlayTimer -= dt;

            if (gameState == GameState::GS_LEVEL_CLEAR && overlayTimer <= 0.0f)
            {
                currentLevel++;
                if (currentLevel >= MAX_LEVELS)
                {
                    gameState    = GameState::GS_WIN;
                    overlayTimer = 5.0f;
                    trackLevel.stop();
                    trackWin.play();
                }
                else
                {
                    generate_level_layout(lvl, currentLevel);

                    for (int i = 0; i < MAX_PROJECTILES; i++)
                        init_projectile(projs[i]);

                    clear_enemies(enemies, enemyCount);
                    enemyCount = spawn_enemies(enemies, currentLevel,
                                               ghostTex, skelTex, minionTex);

                    if (currentLevel == BOSS_LEVEL_INDEX)
                    {
                        init_boss(boss, octopusTex);
                        for (int i = 0; i < MAX_TENTACLES; i++)
                            tentacles[i].active = false;
                    }
                    else
                    {
                        boss.active = false;
                    }

                    reset_player_for_level(player);
                    noDamageRun  = true;
                    gameState    = GameState::GS_PLAYING;
                    overlayTimer = 0.0f;
                }
            }
            else if (gameState == GameState::GS_GAME_OVER && overlayTimer <= 0.0f)
            {
                window.close();
            }
            else if (gameState == GameState::GS_WIN && overlayTimer <= 0.0f)
            {
                window.close();
            }

            // Still render the overlay; skip gameplay update
            goto render;
        }

        // ================================================================
        // INPUT
        // ================================================================
        speedMul  = (selectedCharacter == 0) ? 1.5f : 1.0f;
        vacuumMul = (selectedCharacter == 1) ? 1.2f : 1.0f;
        player.vx = 0.0f;

        if (Keyboard::isKeyPressed(Keyboard::Left))
        {
            player.vx = -PLAYER_SPEED * speedMul;
            player.facingRight = false;
        }
        if (Keyboard::isKeyPressed(Keyboard::Right))
        {
            player.vx = PLAYER_SPEED * speedMul;
            player.facingRight = true;
        }

        {   // Jump (Up)
            bool jumpKey = Keyboard::isKeyPressed(Keyboard::Up);
            if (jumpKey && player.onGround && player.jumpReleased)
            {
                player.vy = JUMP_STRENGTH;
                player.onGround  = false;
                player.jumpReleased = false;
            }
            if (!jumpKey) player.jumpReleased = true;
        }

        // Hold Down to phase down through one-way platforms (continuous).
        if (Keyboard::isKeyPressed(Keyboard::Down))
            player.dropTimer = DROP_THROUGH_TIME;

        // Vacuum direction (WASD) - default to facing when no key held
        player.vacuumDirX = player.facingRight ? 1 : -1;
        player.vacuumDirY = 0;
        if (Keyboard::isKeyPressed(Keyboard::W)) { player.vacuumDirX = 0;  player.vacuumDirY = -1; }
        if (Keyboard::isKeyPressed(Keyboard::S)) { player.vacuumDirX = 0;  player.vacuumDirY =  1; }
        if (Keyboard::isKeyPressed(Keyboard::A)) { player.vacuumDirX = -1; player.vacuumDirY =  0; }
        if (Keyboard::isKeyPressed(Keyboard::D)) { player.vacuumDirX =  1; player.vacuumDirY =  0; }

        // Vacuum suck (Space)
        player.vacuuming = Keyboard::isKeyPressed(Keyboard::Space);

        // Single shot (E)
        shootCooldown -= dt;
        if (Keyboard::isKeyPressed(Keyboard::E) && shootCooldown <= 0.0f)
        {
            fire_projectile(projs, MAX_PROJECTILES, player,
                            ghostTex, skelTex, minionTex);
            shootCooldown = 0.3f;
            player.currentAnim = PlayerAnimState::P_SHOOT;
            player.animTimer   = 0.0f;
        }

        // Burst all (Q)
        if (Keyboard::isKeyPressed(Keyboard::Q) &&
            player.capturedCount > 0 && shootCooldown <= 0.0f)
        {
            while (player.capturedCount > 0)
                fire_projectile(projs, MAX_PROJECTILES, player,
                            ghostTex, skelTex, minionTex);
            shootCooldown = 0.5f;
        }

        // ================================================================
        // PLAYER PHYSICS
        // ================================================================
        if (!player.onGround)
        {
            player.vy += GRAVITY_ACCEL;
            if (player.vy > TERMINAL_VELOCITY) player.vy = TERMINAL_VELOCITY;
        }
        if (player.dropTimer > 0.0f) player.dropTimer -= dt;

        move_x(lvl, player.x, player.y, player.vx,
               P_HB_OX, P_HB_OY, P_HB_W, P_HB_H,
               CELL_SIZE, MAP_ROWS, MAP_COLS);

        allowOneWay = (player.dropTimer <= 0.0f);
        if (move_player_y(lvl, player.x, player.y, player.vy, allowOneWay,
                          P_HB_OX, P_HB_OY, P_HB_W, P_HB_H,
                          CELL_SIZE, MAP_ROWS, MAP_COLS))
        {
            if (player.vy > 0.0f) player.onGround = true;
            player.vy = 0.0f;
        }
        else
        {
            player.onGround = on_ground_player(lvl, player.x, player.y, allowOneWay,
                                               P_HB_OX, P_HB_OY, P_HB_W, P_HB_H,
                                               CELL_SIZE, MAP_ROWS, MAP_COLS);
        }

        // ================================================================
        // PLAYER ANIMATION STATE
        // ================================================================
        player.animTimer += dt;

        if (player.hurtTimer > 0.0f)
        {
            player.currentAnim  = PlayerAnimState::P_HURT;
            player.hurtTimer   -= dt;
        }
        else if (player.vacuuming)
        {
            if      (player.vacuumDirY == -1) player.currentAnim = PlayerAnimState::P_VACUUM_UP;
            else if (player.vacuumDirY ==  1) player.currentAnim = PlayerAnimState::P_VACUUM_DOWN;
            else if (player.vacuumDirX == -1) player.currentAnim = PlayerAnimState::P_VACUUM_LEFT;
            else                              player.currentAnim = PlayerAnimState::P_VACUUM_RIGHT;
        }
        else if (!player.onGround && player.vy < 0) player.currentAnim = PlayerAnimState::P_JUMP;
        else if (!player.onGround && player.vy > 0) player.currentAnim = PlayerAnimState::P_FALL;
        else if (player.vx != 0.0f)                 player.currentAnim = PlayerAnimState::P_WALK;
        else if (player.currentAnim != PlayerAnimState::P_SHOOT)
                                                     player.currentAnim = PlayerAnimState::P_IDLE;

        // ================================================================
        // VACUUM CAPTURE LOGIC
        // ================================================================
        if (player.vacuuming && player.capturedCount < get_max_captured(currentLevel))
        {
            float vacuumRange = VACUUM_RANGE * vacuumMul;
            float vacuumWidth = VACUUM_WIDTH * vacuumMul;
            float vacuumPull  = VACUUM_PULL * vacuumMul;
            float vacX = player.x + P_HB_OX;
            float vacY = player.y + P_HB_OY;

            if      (player.vacuumDirX ==  1) vacX += P_HB_W;
            else if (player.vacuumDirX == -1) vacX -= vacuumRange;
            else                              vacX -= vacuumWidth / 4.0f;

            if      (player.vacuumDirY == -1) vacY -= vacuumRange;
            else if (player.vacuumDirY ==  1) vacY += P_HB_H;
            else                              vacY -= vacuumWidth / 4.0f;

            float vacW = (player.vacuumDirX != 0) ? vacuumRange : (float)P_HB_W + vacuumWidth / 2.0f;
            float vacH = (player.vacuumDirY != 0) ? vacuumRange : (float)P_HB_H + vacuumWidth / 2.0f;

            for (int i = 0; i < enemyCount; i++)
            {
                if (!enemies[i].active) continue;
                if (enemies[i].aiState == EnemyAIState::AI_CAPTURED ||
                    enemies[i].aiState == EnemyAIState::AI_DEAD) continue;

                float ex = enemies[i].x + enemies[i].hbOX * enemies[i].scale;
                float ey = enemies[i].y + enemies[i].hbOY * enemies[i].scale;
                float ew = enemies[i].hbW * enemies[i].scale;
                float eh = enemies[i].hbH * enemies[i].scale;

                if (aabb(vacX, vacY, (int)vacW, (int)vacH, ex, ey, (int)ew, (int)eh))
                {
                    enemies[i].aiState    = EnemyAIState::AI_STUNNED;
                    enemies[i].currentAnim = EnemyAnimState::E_STUNNED;

                    float cx  = player.x + P_HB_OX - ex;
                    float cy  = player.y + P_HB_OY - ey;
                    float dst = (float)sqrt(cx * cx + cy * cy);

                    if (dst > 1.0f)
                    {
                        enemies[i].x += (cx / dst) * vacuumPull;
                        enemies[i].y += (cy / dst) * vacuumPull;
                    }

                    if (dst < CAPTURE_DIST)
                    {
                        enemies[i].aiState = EnemyAIState::AI_CAPTURED;
                        enemies[i].active  = false;
                        player.score += get_capture_score(enemies[i].type);
                        player.capturedTypes[player.capturedCount] = enemies[i].type;
                        player.capturedCount++;
                    }
                }
            }
        }

        // ================================================================
        // BOSS UPDATE (Level 3)
        // ================================================================
        if (boss.active)
        {
            update_boss(boss, enemies, enemyCount,
                        ghostTex, skelTex, minionTex, dt);
            update_tentacles(tentacles, MAX_TENTACLES, boss, tentacleTex, dt);
        }

        // ================================================================
        // ENEMY UPDATE
        // ================================================================
        for (int i = 0; i < enemyCount; i++)
            update_enemy(enemies[i], lvl, dt);

        // ================================================================
        // PROJECTILE UPDATE
        // ================================================================
        for (int i = 0; i < MAX_PROJECTILES; i++)
            update_projectile(projs[i], lvl);

        // ================================================================
        // PROJECTILE vs ENEMY
        // ================================================================
        for (int i = 0; i < MAX_PROJECTILES; i++)
        {
            if (!projs[i].active) continue;
            for (int j = 0; j < enemyCount; j++)
            {
                if (!enemies[j].active) continue;
                if (enemies[j].aiState == EnemyAIState::AI_CAPTURED ||
                    enemies[j].aiState == EnemyAIState::AI_DEAD) continue;

                float px1 = projs[i].x + 4;
                float py1 = projs[i].y + 4;
                float ex1 = enemies[j].x + enemies[j].hbOX * enemies[j].scale;
                float ey1 = enemies[j].y + enemies[j].hbOY * enemies[j].scale;
                float ew1 = enemies[j].hbW * enemies[j].scale;
                float eh1 = enemies[j].hbH * enemies[j].scale;

                if (aabb(px1, py1, projs[i].hbW, projs[i].hbH,
                         ex1, ey1, (int)ew1, (int)eh1))
                {
                    int pts = get_defeat_score(enemies[j].type);
                    player.score += pts * SCORE_DEFEAT_2X;

                    enemies[j].aiState    = EnemyAIState::AI_DEAD;
                    enemies[j].active     = false;
                    enemies[j].currentAnim = EnemyAnimState::E_DEATH;
                    projs[i].active       = false;
                    break;
                }
            }
        }

        // ================================================================
        // PROJECTILE vs BOSS
        // ================================================================
        if (boss.active)
        {
            for (int i = 0; i < MAX_PROJECTILES; i++)
            {
                if (!projs[i].active) continue;

                float px1 = projs[i].x + 4.0f;
                float py1 = projs[i].y + 4.0f;
                float bx1 = boss.x + (float)boss.hbOX * 2.0f;
                float by1 = boss.y + (float)boss.hbOY * 2.0f;
                float bw  = (float)boss.hbW * 2.0f;
                float bh  = (float)boss.hbH * 2.0f;

                if (aabb(px1, py1, projs[i].hbW, projs[i].hbH,
                         bx1, by1, (int)bw, (int)bh))
                {
                    boss.health--;
                    player.score += 100;
                    projs[i].active = false;
                    if (boss.health <= 0)
                        boss.active = false;
                }
            }
        }

        // ================================================================
        // PLAYER vs ENEMY (damage)
        // ================================================================
        if (player.hurtTimer <= 0.0f)
        {
            for (int i = 0; i < enemyCount; i++)
            {
                if (!enemies[i].active) continue;
                if (enemies[i].aiState == EnemyAIState::AI_STUNNED) continue;

                float px1 = player.x + P_HB_OX;
                float py1 = player.y + P_HB_OY;
                float ex1 = enemies[i].x + enemies[i].hbOX * enemies[i].scale;
                float ey1 = enemies[i].y + enemies[i].hbOY * enemies[i].scale;
                float ew1 = enemies[i].hbW * enemies[i].scale;
                float eh1 = enemies[i].hbH * enemies[i].scale;

                if (aabb(px1, py1, P_HB_W, P_HB_H, ex1, ey1, (int)ew1, (int)eh1))
                {
                    player.health--;
                    player.tookDamage = true;
                    noDamageRun       = false;
                    player.hurtTimer  = 1.5f;
                    if (player.score >= 50) player.score -= 50;
                    break;
                }
            }

            if (player.hurtTimer <= 0.0f && boss.active)
            {
                float px1 = player.x + P_HB_OX;
                float py1 = player.y + P_HB_OY;
                float bx1 = boss.x + (float)boss.hbOX * 2.0f;
                float by1 = boss.y + (float)boss.hbOY * 2.0f;
                float bw  = (float)boss.hbW * 2.0f;
                float bh  = (float)boss.hbH * 2.0f;

                if (aabb(px1, py1, P_HB_W, P_HB_H, bx1, by1, (int)bw, (int)bh))
                {
                    player.health--;
                    player.tookDamage = true;
                    noDamageRun       = false;
                    player.hurtTimer  = 1.5f;
                    if (player.score >= 50) player.score -= 50;
                }
            }

            if (player.hurtTimer <= 0.0f)
            {
                for (int t = 0; t < MAX_TENTACLES; t++)
                {
                    if (!tentacles[t].active) continue;

                    float tx1 = tentacles[t].x;
                    float ty1 = tentacles[t].y;
                    float tw  = 48.0f;
                    float th  = 48.0f;
                    float px1 = player.x + P_HB_OX;
                    float py1 = player.y + P_HB_OY;

                    if (aabb(px1, py1, P_HB_W, P_HB_H, tx1, ty1, (int)tw, (int)th))
                    {
                        player.health--;
                        player.tookDamage = true;
                        noDamageRun       = false;
                        player.hurtTimer  = 1.5f;
                        if (player.score >= 50) player.score -= 50;
                        break;
                    }
                }
            }
        }

        // ================================================================
        // LEVEL CLEAR CHECK
        // ================================================================
        {
            bool levelComplete = false;

            if (currentLevel == BOSS_LEVEL_INDEX)
            {
                levelComplete = !boss.active;
            }
            else
            {
                bool allGone = true;
                for (int i = 0; i < enemyCount; i++)
                {
                    if (enemies[i].aiState != EnemyAIState::AI_DEAD &&
                        enemies[i].aiState != EnemyAIState::AI_CAPTURED)
                    {
                        allGone = false;
                        break;
                    }
                }
                levelComplete = allGone;
            }

            if (levelComplete && gameState == GameState::GS_PLAYING)
            {
                player.score += SCORE_LEVEL_CLEAR;
                if (noDamageRun) player.score += SCORE_NO_DAMAGE;

                gameState    = GameState::GS_LEVEL_CLEAR;
                overlayTimer = 2.5f;

                // Switch music on level 3 or when winning
                if (currentLevel == MAX_LEVELS - 1)
                {
                    trackLevel.stop();
                    trackWin.play();
                }
            }
        }

        // ================================================================
        // GAME OVER CHECK
        // ================================================================
        if (player.health <= 0 && gameState == GameState::GS_PLAYING)
        {
            gameState    = GameState::GS_GAME_OVER;
            overlayTimer = 3.0f;
            trackLevel.stop();
        }

        // ================================================================
        // RENDER
        // ================================================================
        render:

        camX = player.x - SCREEN_W / 2.0f;
        camY = player.y - SCREEN_H / 2.0f;
        if (camX < 0.0f) camX = 0.0f;
        if (camY < 0.0f) camY = 0.0f;
        if (camX > WORLD_W - SCREEN_W) camX = (float)(WORLD_W - SCREEN_W);
        if (camY > WORLD_H - SCREEN_H) camY = (float)(WORLD_H - SCREEN_H);

        window.clear(Color(20, 20, 30));

        if (gameState == GameState::GS_MENU)
        {
            window.draw(menuBgSprite);

            float pulse = 0.5f + 0.5f * sinf(menuTime * 3.0f);

            // Title with drop shadow + gentle bob
            float titleY = 110.0f + 6.0f * sinf(menuTime * 1.6f);
            centerText(menuTitle, SCREEN_W / 2.0f, titleY);
            centerText(menuTitleShadow, SCREEN_W / 2.0f + 5.0f, titleY + 5.0f);
            window.draw(menuTitleShadow);
            window.draw(menuTitle);
            centerText(menuSubtitle, SCREEN_W / 2.0f, 185.0f);
            window.draw(menuSubtitle);

            // Character cards
            for (int i = 0; i < 2; i++)
            {
                bool sel = (selectedCharacter == i);
                card[i].setOutlineThickness(sel ? 5.0f : 2.0f);
                Color oc = cardAccent[i];
                if (sel)
                    oc.a = (Uint8)(160 + 95 * pulse);
                else
                    oc = Color(90, 95, 130, 180);
                card[i].setOutlineColor(oc);
                card[i].setFillColor(sel ? Color(34, 30, 64, 220)
                                         : Color(16, 14, 30, 190));
                float lift = sel ? 8.0f : 0.0f;
                card[i].setPosition(cardCX[i], CARD_Y + CARD_H / 2.0f - lift);
                window.draw(card[i]);

                // selection glow bar above the card
                if (sel)
                {
                    RectangleShape bar(Vector2f(CARD_W - 40.0f, 6.0f));
                    bar.setOrigin((CARD_W - 40.0f) / 2.0f, 3.0f);
                    bar.setPosition(cardCX[i], CARD_Y - 18.0f - lift);
                    Color bc = cardAccent[i]; bc.a = (Uint8)(140 + 115 * pulse);
                    bar.setFillColor(bc);
                    window.draw(bar);
                }

                prevSprite[i].setColor(sel ? Color::White : Color(155, 155, 170));
                prevSprite[i].setScale(sel ? 6.2f : 5.6f, sel ? 6.2f : 5.6f);
                prevSprite[i].setPosition(cardCX[i], CARD_Y + 130.0f - lift);
                window.draw(prevSprite[i]);

                cardName[i].setFillColor(sel ? cardAccent[i] : Color(170, 175, 195));
                centerText(cardName[i], cardCX[i], CARD_Y + 272.0f - lift);
                window.draw(cardName[i]);

                cardStat[i].setPosition(cardCX[i], CARD_Y + 312.0f - lift);
                window.draw(cardStat[i]);
            }

            // "VS" between the cards
            // Pulsing start prompt
            menuPrompt.setFillColor(Color(255, 255, 255,
                                          (Uint8)(120 + 135 * pulse)));
            centerText(menuPrompt, SCREEN_W / 2.0f, SCREEN_H - 110.0f);
            window.draw(menuPrompt);

            centerText(menuControls, SCREEN_W / 2.0f, SCREEN_H - 55.0f);
            window.draw(menuControls);
        }
        else
        {
        // Level + background
        draw_level(window, lvl, bgSprite, blockSprite, platformSprite,
                   MAP_ROWS, MAP_COLS, CELL_SIZE, camX, camY);

        // Boss
        if (boss.active)
        {
            boss.sprite.setPosition(boss.x - camX, boss.y - camY);
            window.draw(boss.sprite);
        }

        // Tentacles
        for (int t = 0; t < MAX_TENTACLES; t++)
        {
            if (!tentacles[t].active) continue;
            tentacles[t].sprite.setPosition(tentacles[t].x - camX, tentacles[t].y - camY);
            window.draw(tentacles[t].sprite);
        }

        // Enemies
        for (int i = 0; i < enemyCount; i++)
        {
            if (!enemies[i].active) continue;
            Enemy& e = enemies[i];
            apply_enemy_sprite(e, minionTex, minionTex2);
            e.sprite.setPosition(e.x - camX, e.y - camY);
            window.draw(e.sprite);
        }

        // Projectiles
        for (int i = 0; i < MAX_PROJECTILES; i++)
        {
            if (!projs[i].active) continue;
            projs[i].sprite.setPosition(projs[i].x - camX, projs[i].y - camY);
            window.draw(projs[i].sprite);
        }

        // Player (flicker when invulnerable)
        bool showPlayer = true;
        if (player.hurtTimer > 0.0f)
        {
            int tick = (int)(player.hurtTimer * 10);
            showPlayer = (tick % 2 == 0);
        }
        if (showPlayer)
        {
            IntRect pfr = get_current_frame(player.anims[player.currentAnim],
                                            player.animTimer, player.facingRight);
            player.sprite.setTextureRect(pfr);
            player.sprite.setPosition(player.x - camX, player.y - camY);
            window.draw(player.sprite);
        }

        // ---- HUD ----
        // Score
        {
            char buf[64];
            sprintf_s(buf, "SCORE: %d", player.score);
            scoreText.setString(buf);
            window.draw(scoreText);
        }

        // Captured count
        {
            char buf[48];
            sprintf_s(buf, "CAPTURED: %d / %d", player.capturedCount,
                      get_max_captured(currentLevel));
            capturedText.setString(buf);
            window.draw(capturedText);
        }

        // Level number
        {
            char buf[32];
            sprintf_s(buf, "LEVEL  %d / %d", currentLevel + 1, MAX_LEVELS);
            levelText.setString(buf);
            window.draw(levelText);
        }

        // Hearts (life)
        for (int i = 0; i < 3; i++)
        {
            int frameX = (i < player.health) ? HEART_FULL_X : HEART_EMPTY_X;
            heartSprite[i].setTextureRect(IntRect(frameX, HEART_TOP_Y,
                                                  HEART_FRAME_W, HEART_FRAME_H));
            window.draw(heartSprite[i]);
        }

        // ---- OVERLAY MESSAGES ----
        if (gameState == GameState::GS_LEVEL_CLEAR)
        {
            overlayText.setString("LEVEL CLEAR!");
            overlayText.setFillColor(Color::Green);
            overlayText.setPosition(SCREEN_W / 2.0f - 140.0f, SCREEN_H / 2.0f - 30.0f);
            window.draw(overlayText);
        }
        else if (gameState == GameState::GS_GAME_OVER)
        {
            overlayText.setString("GAME OVER");
            overlayText.setFillColor(Color::Red);
            overlayText.setPosition(SCREEN_W / 2.0f - 120.0f, SCREEN_H / 2.0f - 30.0f);
            window.draw(overlayText);
        }
        else if (gameState == GameState::GS_WIN)
        {
            overlayText.setString("YOU WIN!");
            overlayText.setFillColor(Color::Yellow);
            overlayText.setPosition(SCREEN_W / 2.0f - 100.0f, SCREEN_H / 2.0f - 30.0f);
            window.draw(overlayText);
        }

        } // end gameplay render (non-menu)

        window.display();
    }

    // ------------------------------------------------------------------
    // CLEANUP
    // ------------------------------------------------------------------
    trackLevel.stop();
    trackWin.stop();
    destroy_level(lvl, MAP_ROWS);

    return 0;
}
