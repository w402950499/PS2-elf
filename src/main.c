/*
 * DINO BRAWL - PS2 homebrew beat 'em up prototype
 * 状态：未编译验证（编写环境无 PS2SDK）。构建步骤见 README.md。
 * 纯代码生成画面：无贴图、无外部素材。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <libpad.h>

#define SCR_W 640.0f
#define SCR_H 448.0f
#define GROUND_TOP 300.0f
#define GROUND_DEPTH 116.0f
#define MAX_ENEMIES 6

/* ==== 3 个可调参数（改完重新 make） ==== */
#define KNOB_ENEMY_HP   100   /* 敌人血量百分比：50 ~ 200 */
#define KNOB_PLAYER_ATK 100   /* 玩家攻击力百分比：50 ~ 200 */
#define KNOB_STAGE_TIME 99    /* 每阶段时限（秒）：30 ~ 180 */

#define RGB(r, g, b)      GS_SETREG_RGBA((r), (g), (b), 0x80)
#define RGBA(r, g, b, a)  GS_SETREG_RGBA((r), (g), (b), (a))

/* 屏幕状态 */
#define SC_TITLE      0
#define SC_PLAY       1
#define SC_PAUSE      2
#define SC_STAGECLEAR 3
#define SC_GAMEOVER   4
#define SC_CLEAR      5

/* 角色动作状态 */
#define ST_IDLE   0
#define ST_PUNCH  1
#define ST_KICK   2
#define ST_HURT   3
#define ST_DYING  4
#define ST_FLY    5
#define ST_WINDUP 6

typedef struct {
    float x, d, z;
    float vx, vz;
    int hp, maxhp;
    int facing, state, t, hitDone, cooldown;
    int combo, comboTimer, kind, alive, invuln, anim;
    float flash;
} Fighter;

typedef struct {
    int count;
    int maxAlive;
    int enemies[8];   /* 1 小兵 2 壮汉 3 首领 */
} StageDef;

typedef struct {
    int screen;
    int stage;
    int score, hiScore, lives;
    int timerSec, timerFrames;
    int msgTimer;
    int frame;
    int spawned;
    int spawnTimer;
    int kills;
    Fighter enemies[MAX_ENEMIES];
} Game;

static const StageDef STAGES[3] = {
    {5, 2, {1, 1, 1, 1, 1}},
    {6, 3, {1, 1, 2, 1, 1, 2}},
    {3, 2, {1, 1, 3}}
};

static const int BASE_HP[4]   = {100, 26, 64, 200};
static const float SPD[4]     = {0.0f, 1.15f, 0.85f, 0.95f};
static const int DMG[4]       = {0, 5, 9, 15};
static const int RANGE[4]     = {0, 36, 42, 54};
static const int WINDUP[4]    = {0, 22, 28, 36};
static const int COOL[4]      = {0, 70, 90, 90};
static const float D_ALIGN[4] = {0.0f, 0.12f, 0.12f, 0.16f};

static const unsigned char SKY_TOP[3][3] = {{42, 34, 88}, {14, 18, 48}, {44, 8, 20}};
static const unsigned char SKY_BOT[3][3] = {{236, 140, 82}, {86, 108, 170}, {214, 86, 48}};
static const unsigned char FAR_C[3][3]   = {{128, 76, 72}, {40, 46, 84}, {78, 28, 34}};
static const unsigned char NEAR_C[3][3]  = {{98, 58, 58}, {28, 32, 60}, {56, 20, 26}};
static const unsigned char GND_C[3][3]   = {{156, 106, 70}, {78, 84, 108}, {98, 48, 40}};
static const unsigned char GND_D[3][3]   = {{116, 76, 52}, {54, 58, 80}, {68, 32, 28}};

/* ================= 工具函数 ================= */

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static float fabsf_(float v) {
    return v < 0.0f ? -v : v;
}

static unsigned int g_rng = 0x9E3779B9u;

static int rnd_range(int n) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return (int)((g_rng >> 8) % (unsigned int)n);
}

static void fmt_num(char *out, int v, int digits) {
    int i;
    out[digits] = 0;
    for (i = digits - 1; i >= 0; i--) {
        out[i] = (char)('0' + (v % 10));
        v /= 10;
    }
}

/* ================= 3x5 点阵字库 ================= */

static const char *FONT[41][5] = {
    {"111", "101", "101", "101", "111"}, /* 0 */
    {"010", "110", "010", "010", "111"}, /* 1 */
    {"111", "001", "111", "100", "111"}, /* 2 */
    {"111", "001", "111", "001", "111"}, /* 3 */
    {"101", "101", "111", "001", "001"}, /* 4 */
    {"111", "100", "111", "001", "111"}, /* 5 */
    {"111", "100", "111", "101", "111"}, /* 6 */
    {"111", "001", "001", "010", "010"}, /* 7 */
    {"111", "101", "111", "101", "111"}, /* 8 */
    {"111", "101", "111", "001", "111"}, /* 9 */
    {"000", "000", "111", "000", "000"}, /* - */
    {"000", "010", "000", "010", "000"}, /* : */
    {"001", "001", "010", "100", "100"}, /* / */
    {"000", "000", "000", "000", "010"}, /* . */
    {"010", "010", "010", "000", "010"}, /* ! */
    {"010", "101", "111", "101", "101"}, /* A */
    {"110", "101", "110", "101", "110"}, /* B */
    {"111", "100", "100", "100", "111"}, /* C */
    {"110", "101", "101", "101", "110"}, /* D */
    {"111", "100", "111", "100", "111"}, /* E */
    {"111", "100", "111", "100", "100"}, /* F */
    {"111", "100", "101", "101", "111"}, /* G */
    {"101", "101", "111", "101", "101"}, /* H */
    {"111", "010", "010", "010", "111"}, /* I */
    {"001", "001", "001", "101", "111"}, /* J */
    {"101", "101", "110", "101", "101"}, /* K */
    {"100", "100", "100", "100", "111"}, /* L */
    {"101", "111", "111", "101", "101"}, /* M */
    {"110", "101", "101", "101", "101"}, /* N */
    {"111", "101", "101", "101", "111"}, /* O */
    {"111", "101", "111", "100", "100"}, /* P */
    {"111", "101", "101", "111", "001"}, /* Q */
    {"110", "101", "110", "101", "101"}, /* R */
    {"111", "100", "111", "001", "111"}, /* S */
    {"111", "010", "010", "010", "010"}, /* T */
    {"101", "101", "101", "101", "111"}, /* U */
    {"101", "101", "101", "101", "010"}, /* V */
    {"101", "101", "111", "111", "101"}, /* W */
    {"101", "101", "010", "101", "101"}, /* X */
    {"101", "101", "010", "010", "010"}, /* Y */
    {"111", "001", "010", "100", "111"}  /* Z */
};

static int font_index(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c == '-') return 10;
    if (c == ':') return 11;
    if (c == '/') return 12;
    if (c == '.') return 13;
    if (c == '!') return 14;
    if (c >= 'A' && c <= 'Z') return 15 + (c - 'A');
    return -1;
}

static void rect(GSGLOBAL *gs, float x, float y, float w, float h, u64 color) {
    if (w < 0.0f) { x += w; w = -w; }
    if (h < 0.0f) { y += h; h = -h; }
    gsKit_prim_sprite(gs, x, y, x + w, y + h, 1, color);
}

static void draw_text(GSGLOBAL *gs, float x, float y, const char *s, float px, u64 color) {
    while (*s) {
        int gi = font_index(*s);
        if (gi >= 0) {
            int row, col;
            for (row = 0; row < 5; row++) {
                for (col = 0; col < 3; col++) {
                    if (FONT[gi][row][col] == '1') {
                        rect(gs, x + (float)col * px, y + (float)row * px, px, px, color);
                    }
                }
            }
        }
        x += 4.0f * px;
        s++;
    }
}

static float text_w(const char *s, float px) {
    int n = (int)strlen(s);
    if (n <= 0) return 0.0f;
    return (float)n * 4.0f * px - px;
}

static void draw_center(GSGLOBAL *gs, const char *s, float y, float px, u64 color) {
    draw_text(gs, (SCR_W - text_w(s, px)) * 0.5f, y, s, px, color);
}

/* ================= 游戏逻辑 ================= */

static void init_player(Fighter *p) {
    memset(p, 0, sizeof(*p));
    p->kind = 0;
    p->maxhp = 100;
    p->hp = 100;
    p->x = 90.0f;
    p->d = 0.55f;
    p->facing = 1;
    p->alive = 1;
    p->state = ST_IDLE;
}

static void spawn_enemy(Fighter *e, int kind, int stage) {
    memset(e, 0, sizeof(*e));
    e->kind = kind;
    e->maxhp = BASE_HP[kind] + (BASE_HP[kind] * stage) / 10;
    e->maxhp = (e->maxhp * KNOB_ENEMY_HP) / 100;
    if (e->maxhp < 1) e->maxhp = 1;
    e->hp = e->maxhp;
    if (kind == 3) {
        e->x = 536.0f;
        e->d = 0.5f;
    } else {
        e->x = 582.0f + (float)rnd_range(28);
        e->d = 0.10f + 0.008f * (float)rnd_range(106);
    }
    e->facing = -1;
    e->alive = 1;
    e->state = ST_IDLE;
    e->cooldown = 30 + rnd_range(40);
}

static void start_stage(Game *g, Fighter *p) {
    int i;
    for (i = 0; i < MAX_ENEMIES; i++) memset(&g->enemies[i], 0, sizeof(Fighter));
    p->x = 80.0f;
    p->d = 0.55f;
    p->z = 0.0f;
    p->vz = 0.0f;
    p->vx = 0.0f;
    p->hp = p->maxhp;
    p->state = ST_IDLE;
    p->t = 0;
    p->hitDone = 0;
    p->combo = 0;
    p->comboTimer = 0;
    p->invuln = 60;
    p->anim = 0;
    p->facing = 1;
    g->spawned = 0;
    g->spawnTimer = 40;
    g->kills = 0;
    g->timerSec = KNOB_STAGE_TIME;
    g->timerFrames = 0;
    g->msgTimer = 0;
    g->screen = SC_PLAY;
}

static void start_game(Game *g, Fighter *p) {
    g->score = 0;
    g->lives = 3;
    g->stage = 0;
    init_player(p);
    start_stage(g, p);
}

static void lose_life(Game *g, Fighter *p) {
    g->lives--;
    if (g->lives <= 0) {
        g->lives = 0;
        g->screen = SC_GAMEOVER;
        g->msgTimer = 0;
        if (g->score > g->hiScore) g->hiScore = g->score;
        return;
    }
    p->hp = p->maxhp;
    p->invuln = 150;
    p->state = ST_IDLE;
    p->t = 0;
    p->vx = 0.0f;
    p->z = 0.0f;
    p->vz = 0.0f;
    p->x = 70.0f;
    p->d = 0.55f;
    p->combo = 0;
    p->comboTimer = 0;
    g->timerSec = KNOB_STAGE_TIME;
    g->timerFrames = 0;
}

static void hurt_player(Fighter *p, Game *g, int dmg, float dir) {
    if (p->invuln > 0 || p->state == ST_DYING) return;
    p->hp -= dmg;
    p->flash = 5.0f;
    p->invuln = 36;
    p->combo = 0;
    p->comboTimer = 0;
    p->state = ST_HURT;
    p->t = 14;
    p->vx = dir * 4.5f;
    p->z = 0.0f;
    p->vz = 0.0f;
    if (p->hp <= 0) {
        p->hp = 0;
        lose_life(g, p);
    }
}

static void resolve_player_hit(Fighter *p, Game *g) {
    int i;
    int range, dmg, knock;
    if (p->state == ST_PUNCH) {
        int c = p->combo;
        if (c < 1) c = 1;
        if (c > 3) c = 3;
        dmg = (c == 1) ? 6 : ((c == 2) ? 8 : 12);
        range = 34 + c * 4;
        knock = 3 + c;
    } else if (p->state == ST_KICK) {
        dmg = 14;
        range = 46;
        knock = 7;
    } else {
        dmg = 16;
        range = 44;
        knock = 8;
    }
    dmg = (dmg * KNOB_PLAYER_ATK) / 100;
    if (dmg < 1) dmg = 1;

    for (i = 0; i < MAX_ENEMIES; i++) {
        Fighter *e = &g->enemies[i];
        float dx;
        if (!e->alive || e->state == ST_DYING) continue;
        dx = (e->x - p->x) * (float)p->facing;
        if (dx > -10.0f && dx < (float)range + (e->kind == 3 ? 14.0f : 0.0f) &&
            fabsf_(e->d - p->d) < 0.15f) {
            e->hp -= dmg;
            e->flash = 4.0f;
            g->score += dmg * 10;
            if (e->hp <= 0) {
                e->hp = 0;
                e->state = ST_DYING;
                e->t = 28;
                e->vx = (float)p->facing * 5.5f;
                g->score += (e->kind == 3) ? 2000 : ((e->kind == 2) ? 600 : 300);
                g->kills++;
            } else {
                e->state = ST_HURT;
                e->t = 12;
                e->vx = (float)p->facing * (float)knock * (e->kind == 3 ? 0.35f : 1.0f);
                e->facing = -p->facing;
            }
        }
    }
}

static void update_player(Fighter *p, Game *g, u32 pressed, u32 held) {
    if (p->flash > 0.0f) p->flash -= 1.0f;
    if (p->invuln > 0) p->invuln--;
    if (p->comboTimer > 0) {
        p->comboTimer--;
        if (p->comboTimer == 0) p->combo = 0;
    }

    /* 受击硬直 */
    if (p->state == ST_HURT) {
        p->t--;
        p->x += p->vx;
        p->vx *= 0.82f;
        p->x = clampf(p->x, 26.0f, 614.0f);
        if (p->t <= 0) { p->state = ST_IDLE; p->t = 0; }
        return;
    }

    /* 跳跃物理 */
    if (p->z > 0.0f || p->vz > 0.0f) {
        p->z += p->vz;
        p->vz -= 0.62f;
        if (p->z <= 0.0f) {
            p->z = 0.0f;
            p->vz = 0.0f;
            if (p->state == ST_FLY) { p->state = ST_IDLE; p->t = 0; }
        }
    }

    /* 攻击动作进行中 */
    if (p->state == ST_PUNCH || p->state == ST_KICK || p->state == ST_FLY) {
        int hitFrame, dur;
        p->t++;
        hitFrame = (p->state == ST_PUNCH) ? 5 : 7;
        dur = (p->state == ST_FLY) ? 24 : 16;
        if (!p->hitDone && p->t >= hitFrame) {
            p->hitDone = 1;
            resolve_player_hit(p, g);
            if (p->z <= 0.0f) p->x += (float)p->facing * 5.0f;
        }
        if (p->t >= dur && p->z <= 0.0f) { p->state = ST_IDLE; p->t = 0; }
        p->x = clampf(p->x, 26.0f, 614.0f);
        p->d = clampf(p->d, 0.04f, 0.96f);
        return;
    }

    p->state = ST_IDLE;

    if (held & PAD_LEFT) p->facing = -1;
    else if (held & PAD_RIGHT) p->facing = 1;

    /* 出招输入 */
    if (pressed & PAD_CROSS) {
        if (p->z > 8.0f) {
            p->state = ST_FLY;
            p->t = 0;
            p->hitDone = 0;
            p->vz -= 1.0f;
        } else if (p->z <= 0.0f) {
            p->combo = (p->comboTimer > 0) ? (p->combo + 1) : 1;
            if (p->combo > 3) p->combo = 3;
            p->comboTimer = 42;
            p->state = ST_PUNCH;
            p->t = 0;
            p->hitDone = 0;
            return;
        }
    } else if ((pressed & PAD_SQUARE) && p->z <= 0.0f) {
        p->state = ST_KICK;
        p->t = 0;
        p->hitDone = 0;
        return;
    } else if ((pressed & PAD_CIRCLE) && p->z <= 0.0f) {
        p->vz = 8.0f;
        p->z = 0.1f;
    }

    /* 移动 */
    {
        int mvx = 0, mvd = 0;
        if (held & PAD_LEFT) mvx--;
        if (held & PAD_RIGHT) mvx++;
        if (held & PAD_UP) mvd--;
        if (held & PAD_DOWN) mvd++;
        if (p->z <= 0.0f) {
            p->x += (float)mvx * 2.6f;
            p->d += (float)mvd * 0.0075f;
        } else {
            p->x += (float)mvx * 2.0f;
            p->d += (float)mvd * 0.005f;
        }
        if (mvx != 0 || mvd != 0) p->anim++;
        else p->anim = 0;
    }
    p->x = clampf(p->x, 26.0f, 614.0f);
    p->d = clampf(p->d, 0.04f, 0.96f);
}

static int count_attackers(const Game *g) {
    int i, n = 0;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (g->enemies[i].alive && g->enemies[i].state == ST_WINDUP) n++;
    }
    return n;
}

static void update_enemy(Fighter *e, Fighter *p, Game *g) {
    float dx, dd;
    if (e->flash > 0.0f) e->flash -= 1.0f;
    if (!e->alive) return;

    if (e->state == ST_DYING) {
        e->t--;
        e->x += e->vx;
        e->vx *= 0.86f;
        if (e->t <= 0) { e->alive = 0; e->state = ST_IDLE; }
        return;
    }
    if (e->state == ST_HURT) {
        e->t--;
        e->x += e->vx;
        e->vx *= 0.84f;
        e->x = clampf(e->x, 20.0f, 620.0f);
        if (e->t <= 0) { e->state = ST_IDLE; e->t = 0; }
        return;
    }
    if (e->cooldown > 0) e->cooldown--;

    dx = p->x - e->x;
    dd = p->d - e->d;
    e->facing = (dx < 0.0f) ? -1 : 1;

    if (e->state == ST_WINDUP) {
        e->t--;
        if (e->t <= 0) {
            if (p->z < 12.0f && fabsf_(dx) < (float)RANGE[e->kind] + 8.0f &&
                fabsf_(dd) < D_ALIGN[e->kind] + 0.04f) {
                hurt_player(p, g, DMG[e->kind], (float)e->facing);
            }
            e->state = ST_IDLE;
            e->cooldown = COOL[e->kind] + rnd_range(24);
        }
        return;
    }

    {
        float want = (float)RANGE[e->kind] - 6.0f;
        float adx = fabsf_(dx);
        if (adx > want) {
            e->x += (dx < 0.0f ? -1.0f : 1.0f) * SPD[e->kind];
            e->anim++;
        } else if (adx < want - 16.0f && e->kind != 3) {
            e->x += (dx < 0.0f ? 1.0f : -1.0f) * SPD[e->kind] * 0.45f;
            e->anim++;
        } else {
            e->anim = 0;
        }
        if (fabsf_(dd) > 0.012f) {
            e->d += (dd < 0.0f ? -1.0f : 1.0f) * 0.0055f;
        }
        if (e->cooldown == 0 && adx < (float)RANGE[e->kind] &&
            fabsf_(dd) < D_ALIGN[e->kind]) {
            if (e->kind == 3 || count_attackers(g) < (g->stage >= 1 ? 2 : 1)) {
                e->state = ST_WINDUP;
                e->t = WINDUP[e->kind];
                e->anim = 0;
            }
        }
    }
    e->x = clampf(e->x, 20.0f, 620.0f);
    e->d = clampf(e->d, 0.04f, 0.96f);
}

static void separate_enemies(Game *g) {
    int i, j;
    for (i = 0; i < MAX_ENEMIES; i++) {
        Fighter *a = &g->enemies[i];
        if (!a->alive || a->state == ST_DYING) continue;
        for (j = i + 1; j < MAX_ENEMIES; j++) {
            Fighter *b = &g->enemies[j];
            float dx, dd;
            if (!b->alive || b->state == ST_DYING) continue;
            dx = b->x - a->x;
            dd = b->d - a->d;
            if (fabsf_(dx) < 24.0f && fabsf_(dd) < 0.06f) {
                if (dx >= 0.0f) { a->x -= 0.8f; b->x += 0.8f; }
                else { a->x += 0.8f; b->x -= 0.8f; }
                a->x = clampf(a->x, 20.0f, 620.0f);
                b->x = clampf(b->x, 20.0f, 620.0f);
            }
        }
    }
}

static void update_play(Game *g, Fighter *p, u32 pressed, u32 held) {
    int i, active = 0;
    const StageDef *sd = &STAGES[g->stage];

    update_player(p, g, pressed, held);

    for (i = 0; i < MAX_ENEMIES; i++) update_enemy(&g->enemies[i], p, g);
    separate_enemies(g);

    for (i = 0; i < MAX_ENEMIES; i++) {
        if (g->enemies[i].alive) active++;
    }
    if (g->spawned < sd->count) {
        if (g->spawnTimer > 0) g->spawnTimer--;
        else if (active < sd->maxAlive) {
            int kind = sd->enemies[g->spawned];
            for (i = 0; i < MAX_ENEMIES; i++) {
                if (!g->enemies[i].alive) {
                    spawn_enemy(&g->enemies[i], kind, g->stage);
                    break;
                }
            }
            g->spawned++;
            g->spawnTimer = 55;
        }
    }

    g->timerFrames++;
    if (g->timerFrames >= 60) {
        g->timerFrames = 0;
        if (g->timerSec > 0) g->timerSec--;
        if (g->timerSec == 0 && g->screen == SC_PLAY) lose_life(g, p);
    }
    if (g->screen != SC_PLAY) return;

    active = 0;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (g->enemies[i].alive) active++;
    }
    if (g->spawned >= sd->count && active == 0) {
        g->score += 1000 + g->timerSec * 10;
        g->msgTimer = 0;
        if (g->stage >= 2) {
            g->screen = SC_CLEAR;
            if (g->score > g->hiScore) g->hiScore = g->score;
        } else {
            g->screen = SC_STAGECLEAR;
        }
    }
}

/* ================= 渲染 ================= */

static void draw_background(GSGLOBAL *gs, int stage, int frame) {
    int i;
    float bandH = GROUND_TOP / 8.0f;
    const unsigned char *gcol = GND_C[stage];
    const unsigned char *gdark = GND_D[stage];
    const unsigned char *far = FAR_C[stage];
    const unsigned char *nearc = NEAR_C[stage];

    for (i = 0; i < 8; i++) {
        float t = (float)i / 7.0f;
        int r = (int)((float)SKY_TOP[stage][0] + ((float)SKY_BOT[stage][0] - (float)SKY_TOP[stage][0]) * t);
        int g = (int)((float)SKY_TOP[stage][1] + ((float)SKY_BOT[stage][1] - (float)SKY_TOP[stage][1]) * t);
        int b = (int)((float)SKY_TOP[stage][2] + ((float)SKY_BOT[stage][2] - (float)SKY_TOP[stage][2]) * t);
        rect(gs, 0.0f, (float)i * bandH, SCR_W, bandH + 1.0f, RGB(r, g, b));
    }

    if (stage == 0) {
        rect(gs, 458.0f, 88.0f, 100.0f, 100.0f, RGBA(255, 170, 104, 0x30));
        rect(gs, 474.0f, 72.0f, 68.0f, 68.0f, RGBA(255, 206, 130, 0x50));
        rect(gs, 490.0f, 88.0f, 36.0f, 36.0f, RGBA(255, 240, 196, 0x80));
        for (i = 0; i < 6; i++) {
            float w = 86.0f + 22.0f * (float)(i % 3);
            float x = 4.0f + 106.0f * (float)i;
            float h = 92.0f + 46.0f * (float)((i * 5 + 1) % 4) / 3.0f;
            rect(gs, x, GROUND_TOP - h, w, h, RGB(far[0], far[1], far[2]));
            rect(gs, x + w * 0.22f, GROUND_TOP - h - 12.0f, w * 0.56f, 14.0f, RGB(far[0], far[1], far[2]));
        }
        for (i = 0; i < 4; i++) {
            float h = 54.0f + 18.0f * (float)((i * 3) % 3);
            if (i == 1 || i == 3) continue;
            rect(gs, -20.0f + 190.0f * (float)i, GROUND_TOP - h, 130.0f, h,
                 RGB(nearc[0], nearc[1], nearc[2]));
        }
    } else if (stage == 1) {
        rect(gs, 96.0f, 62.0f, 60.0f, 60.0f, RGBA(190, 210, 240, 0x40));
        rect(gs, 108.0f, 74.0f, 36.0f, 36.0f, RGBA(226, 236, 250, 0x80));
        rect(gs, 0.0f, 120.0f, 120.0f, GROUND_TOP - 120.0f, RGB(far[0], far[1], far[2]));
        rect(gs, 520.0f, 96.0f, 120.0f, GROUND_TOP - 96.0f, RGB(far[0], far[1], far[2]));
        rect(gs, 120.0f, 176.0f, 400.0f, GROUND_TOP - 176.0f, RGB(nearc[0], nearc[1], nearc[2]));
        rect(gs, 160.0f, GROUND_TOP - 62.0f, 14.0f, 62.0f, RGB(210, 204, 186));
        rect(gs, 460.0f, GROUND_TOP - 62.0f, 14.0f, 62.0f, RGB(210, 204, 186));
        rect(gs, 156.0f, GROUND_TOP - 72.0f, 132.0f, 12.0f, RGB(210, 204, 186));
        rect(gs, 350.0f, GROUND_TOP - 72.0f, 132.0f, 12.0f, RGB(210, 204, 186));
    } else {
        rect(gs, 250.0f, 40.0f, 150.0f, GROUND_TOP - 40.0f, RGB(far[0], far[1], far[2]));
        rect(gs, 274.0f, 84.0f, 102.0f, GROUND_TOP - 84.0f, RGB(far[0] + 14, far[1] + 6, far[2] + 6));
        rect(gs, 298.0f, 128.0f, 54.0f, GROUND_TOP - 128.0f, RGB(far[0] + 28, far[1] + 14, far[2] + 10));
        rect(gs, 300.0f, 54.0f, 48.0f, 10.0f, RGBA(255, 150, 60, 0x70));
        rect(gs, 0.0f, 150.0f, 110.0f, GROUND_TOP - 150.0f, RGB(nearc[0], nearc[1], nearc[2]));
        rect(gs, 530.0f, 120.0f, 110.0f, GROUND_TOP - 120.0f, RGB(nearc[0], nearc[1], nearc[2]));
        for (i = 0; i < 10; i++) {
            float ex = 60.0f + 54.0f * (float)i;
            float ey = GROUND_TOP - 20.0f - (float)((frame * 2 + i * 37) % 200);
            rect(gs, ex, ey, 4.0f, 4.0f, RGBA(255, 150, 50, 0x70));
        }
    }

    /* 地面 */
    rect(gs, 0.0f, GROUND_TOP, SCR_W, SCR_H - GROUND_TOP, RGB(gcol[0], gcol[1], gcol[2]));
    for (i = 1; i <= 4; i++) {
        float y = GROUND_TOP + (float)i * (GROUND_DEPTH / 4.0f);
        rect(gs, 0.0f, y, SCR_W, 2.0f, RGBA(0, 0, 0, 0x14));
    }
    rect(gs, 0.0f, GROUND_TOP, SCR_W, 3.0f, RGBA(0, 0, 0, 0x20));
    rect(gs, 0.0f, SCR_H - 14.0f, SCR_W, 14.0f, RGBA(0, 0, 0, 0x2c));
    rect(gs, 14.0f, GROUND_TOP + 4.0f, 5.0f, GROUND_DEPTH - 2.0f, RGBA(0, 0, 0, 0x26));
    rect(gs, 621.0f, GROUND_TOP + 4.0f, 5.0f, GROUND_DEPTH - 2.0f, RGBA(0, 0, 0, 0x26));

    if (stage == 1) {
        for (i = 0; i < 8; i++) {
            rect(gs, 20.0f + 78.0f * (float)i, GROUND_TOP + 2.0f, 2.0f, GROUND_DEPTH - 12.0f,
                 RGBA(0, 0, 0, 0x18));
        }
    } else if (stage == 2) {
        rect(gs, 60.0f, GROUND_TOP + 24.0f, 90.0f, 3.0f, RGBA(255, 140, 50, 0x70));
        rect(gs, 470.0f, GROUND_TOP + 62.0f, 110.0f, 3.0f, RGBA(255, 140, 50, 0x60));
        rect(gs, 250.0f, GROUND_TOP + 96.0f, 70.0f, 3.0f, RGBA(255, 140, 50, 0x58));
    } else {
        rect(gs, 48.0f, GROUND_TOP + 10.0f, 26.0f, 10.0f, RGB(gdark[0], gdark[1], gdark[2]));
        rect(gs, 560.0f, GROUND_TOP + 80.0f, 34.0f, 12.0f, RGB(gdark[0], gdark[1], gdark[2]));
        rect(gs, 330.0f, GROUND_TOP + 46.0f, 16.0f, 7.0f, RGB(gdark[0], gdark[1], gdark[2]));
    }
}

static void draw_fighter(GSGLOBAL *gs, const Fighter *f, int frame) {
    float s = 0.82f + 0.34f * f->d;
    float fx = f->x;
    float gy = GROUND_TOP + f->d * GROUND_DEPTH;
    float fy = gy - f->z;
    float bw, bh, legY, torsoY, headY;
    u64 c_body, c_trim, c_skin, c_leg, c_hair;
    int flash = f->flash > 0.0f;
    int face = f->facing;
    int bob;

    if (f->kind == 2) s *= 1.22f;
    if (f->kind == 3) s *= 1.75f;

    if (f->kind == 0) {
        c_body = RGB(54, 150, 140); c_trim = RGB(214, 170, 70);
        c_skin = RGB(236, 186, 148); c_leg = RGB(70, 74, 110); c_hair = RGB(60, 40, 34);
    } else if (f->kind == 1) {
        c_body = RGB(150, 64, 80); c_trim = RGB(70, 40, 50);
        c_skin = RGB(210, 170, 140); c_leg = RGB(60, 48, 60); c_hair = RGB(36, 24, 28);
    } else if (f->kind == 2) {
        c_body = RGB(100, 72, 150); c_trim = RGB(190, 170, 90);
        c_skin = RGB(206, 166, 140); c_leg = RGB(48, 42, 66); c_hair = RGB(30, 22, 30);
    } else {
        c_body = RGB(190, 182, 160); c_trim = RGB(150, 60, 70);
        c_skin = RGB(120, 96, 86); c_leg = RGB(70, 54, 60); c_hair = RGB(60, 40, 48);
    }
    if (flash) {
        c_body = c_trim = c_skin = c_leg = c_hair = RGB(255, 255, 255);
    }

    if (f->kind == 0 && f->invuln > 0 && ((frame / 3) % 2) == 0) return;

    bw = 22.0f * s;
    bh = 60.0f * s;
    bob = ((f->anim / 6) % 2);

    /* 影子 */
    if (f->z < 60.0f) {
        float sw = bw * 1.15f * (1.0f - f->z / 140.0f);
        rect(gs, fx - sw * 0.5f, gy - 4.0f, sw, 6.0f, RGBA(0, 0, 0, 0x34));
    }

    /* 倒地 */
    if (f->state == ST_DYING) {
        rect(gs, fx - bw * 1.1f, gy - bh * 0.26f, bw * 2.2f, bh * 0.24f, c_body);
        rect(gs, (face > 0 ? fx + bw * 1.0f : fx - bw * 1.35f), gy - bh * 0.30f,
             bw * 0.36f, bh * 0.26f, c_skin);
        rect(gs, fx - bw * 0.6f, gy - bh * 0.10f, bw * 1.2f, bh * 0.10f, c_leg);
        return;
    }

    legY = fy - bh * 0.34f + (bob ? 2.0f * s : 0.0f);
    torsoY = fy - bh * 0.74f;
    headY = fy - bh * 0.98f;

    /* 腿和靴子 */
    rect(gs, fx - bw * 0.42f, legY, bw * 0.36f, bh * 0.36f, c_leg);
    rect(gs, fx + bw * 0.06f, legY, bw * 0.36f, bh * 0.36f, c_leg);
    rect(gs, fx - bw * 0.46f, fy - bh * 0.06f, bw * 0.42f, bh * 0.07f, c_trim);
    rect(gs, fx + bw * 0.04f, fy - bh * 0.06f, bw * 0.42f, bh * 0.07f, c_trim);

    /* 躯干和腰带 */
    rect(gs, fx - bw * 0.5f, torsoY, bw, bh * 0.43f, c_body);
    rect(gs, fx - bw * 0.52f, torsoY + bh * 0.34f, bw * 1.04f, bh * 0.07f, c_trim);

    /* 头和头发 */
    rect(gs, fx - bw * 0.26f + (float)face * 2.0f * s, headY, bw * 0.52f, bh * 0.25f, c_skin);
    rect(gs, fx - bw * 0.30f + (float)face * 2.0f * s, headY - bh * 0.04f, bw * 0.60f, bh * 0.09f, c_hair);
    rect(gs, fx + (float)face * bw * 0.10f - 1.5f * s, headY + bh * 0.10f, 4.0f * s, 3.0f * s, RGB(20, 20, 26));

    /* 手臂 */
    if (f->state == ST_PUNCH) {
        float reach = (f->kind == 0 ? 26.0f : 20.0f) * s;
        float ax = (face > 0) ? fx + bw * 0.25f : fx - bw * 0.25f - reach;
        rect(gs, ax, torsoY + bh * 0.10f, reach, 8.0f * s, c_skin);
        rect(gs, ax + (face > 0 ? reach - 9.0f * s : 0.0f), torsoY + bh * 0.08f,
             9.0f * s, 11.0f * s, c_trim);
    } else if (f->state == ST_WINDUP) {
        float ax = fx - bw * 0.25f + (float)face * bw * 0.35f;
        rect(gs, ax, torsoY - bh * 0.18f, 8.0f * s, bh * 0.30f, c_skin);
    } else {
        float ax = (face > 0) ? fx + bw * 0.34f : fx - bw * 0.34f - 7.0f * s;
        rect(gs, ax, torsoY + bh * 0.08f, 7.0f * s, bh * 0.30f, c_skin);
    }

    /* 踢腿 */
    if (f->state == ST_KICK || f->state == ST_FLY) {
        float reach = 26.0f * s;
        float kx = (face > 0) ? fx + bw * 0.20f : fx - bw * 0.20f - reach;
        rect(gs, kx, fy - bh * 0.34f, reach, 8.0f * s, c_leg);
        rect(gs, kx + (face > 0 ? reach - 10.0f * s : 0.0f), fy - bh * 0.38f,
             10.0f * s, 12.0f * s, c_trim);
    }

    /* 首领特征：双角 + 尾 */
    if (f->kind == 3) {
        rect(gs, fx - bw * 0.34f, headY - bh * 0.14f, 6.0f * s, 16.0f * s, c_trim);
        rect(gs, fx + bw * 0.22f, headY - bh * 0.14f, 6.0f * s, 16.0f * s, c_trim);
        rect(gs, (face > 0 ? fx - bw * 1.1f : fx + bw * 0.6f), torsoY + bh * 0.22f,
             bw * 0.5f, 7.0f * s, c_trim);
    }
}

static void draw_scene(GSGLOBAL *gs, Game *g, Fighter *p) {
    const Fighter *list[1 + MAX_ENEMIES];
    int n = 0, i, j;

    list[n++] = p;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (g->enemies[i].alive) list[n++] = &g->enemies[i];
    }
    for (i = 1; i < n; i++) {
        const Fighter *key = list[i];
        j = i - 1;
        while (j >= 0 && list[j]->d > key->d) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = key;
    }
    for (i = 0; i < n; i++) draw_fighter(gs, list[i], g->frame);
}

static void draw_bar(GSGLOBAL *gs, float x, float y, float w, float h, float pct,
                     u64 fill, u64 back) {
    rect(gs, x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f, RGBA(8, 8, 12, 0x70));
    rect(gs, x, y, w, h, back);
    if (pct < 0.0f) pct = 0.0f;
    if (pct > 1.0f) pct = 1.0f;
    rect(gs, x, y, w * pct, h, fill);
}

static void draw_hud(GSGLOBAL *gs, Game *g, Fighter *p) {
    char buf[32];
    u64 white = RGB(240, 236, 224);
    u64 dim = RGB(156, 150, 140);
    int i;

    rect(gs, 0.0f, 0.0f, SCR_W, 64.0f, RGBA(8, 8, 14, 0x48));

    draw_text(gs, 12.0f, 6.0f, "SCORE", 2.0f, dim);
    fmt_num(buf, g->score > 999999 ? 999999 : g->score, 6);
    draw_text(gs, 12.0f, 18.0f, buf, 2.0f, white);

    draw_text(gs, 104.0f, 6.0f, "HI", 2.0f, dim);
    fmt_num(buf, g->hiScore > 999999 ? 999999 : g->hiScore, 6);
    draw_text(gs, 104.0f, 18.0f, buf, 2.0f, white);

    draw_text(gs, 212.0f, 6.0f, "STAGE", 2.0f, dim);
    buf[0] = (char)('1' + g->stage);
    buf[1] = '/';
    buf[2] = '3';
    buf[3] = 0;
    draw_text(gs, 212.0f, 18.0f, buf, 2.0f, white);

    draw_text(gs, 300.0f, 6.0f, "TIME", 2.0f, dim);
    fmt_num(buf, g->timerSec, 2);
    draw_text(gs, 300.0f, 18.0f, buf, 2.0f, g->timerSec <= 10 ? RGB(240, 90, 74) : white);

    draw_text(gs, 420.0f, 6.0f, "KO", 2.0f, dim);
    fmt_num(buf, g->kills, 2);
    draw_text(gs, 420.0f, 18.0f, buf, 2.0f, white);

    /* 玩家血条 */
    draw_text(gs, 12.0f, 42.0f, "1P", 2.0f, white);
    {
        float pct = (float)p->hp / (float)p->maxhp;
        u64 c = (pct > 0.5f) ? RGB(90, 210, 110)
              : (pct > 0.25f ? RGB(230, 190, 70) : RGB(230, 80, 70));
        draw_bar(gs, 44.0f, 44.0f, 180.0f, 10.0f, pct, c, RGB(50, 22, 26));
    }

    /* 剩余命数 */
    for (i = 0; i < g->lives && i < 5; i++) {
        rect(gs, 236.0f + (float)i * 16.0f, 46.0f, 10.0f, 10.0f, RGB(236, 186, 148));
        rect(gs, 238.0f + (float)i * 16.0f, 44.0f, 6.0f, 4.0f, RGB(54, 150, 140));
    }

    /* 连击提示 */
    if (p->combo >= 2 && p->comboTimer > 0) {
        int len;
        fmt_num(buf, p->combo, 1);
        len = (int)strlen(buf);
        buf[len] = ' ';
        buf[len + 1] = 'H';
        buf[len + 2] = 'I';
        buf[len + 3] = 'T';
        buf[len + 4] = 0;
        draw_text(gs, 300.0f, 44.0f, buf, 2.0f, RGB(250, 210, 90));
    }

    /* 首领血条 */
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (g->enemies[i].alive && g->enemies[i].kind == 3) {
            Fighter *b = &g->enemies[i];
            rect(gs, 0.0f, 406.0f, SCR_W, 42.0f, RGBA(8, 8, 14, 0x48));
            draw_text(gs, 188.0f, 416.0f, "BOSS", 2.0f, RGB(250, 210, 90));
            draw_bar(gs, 236.0f, 420.0f, 300.0f, 12.0f, (float)b->hp / (float)b->maxhp,
                     RGB(200, 60, 70), RGB(40, 16, 20));
            break;
        }
    }
}

static void draw_title(GSGLOBAL *gs, Game *g) {
    char buf[24];
    draw_background(gs, 0, g->frame);
    rect(gs, 0.0f, 0.0f, SCR_W, SCR_H, RGBA(6, 6, 12, 0x58));

    draw_center(gs, "DINO BRAWL", 84.0f, 7.0f, RGB(250, 214, 120));
    draw_center(gs, "AMBER CANYON", 134.0f, 3.0f, RGB(230, 226, 210));
    rect(gs, 170.0f, 164.0f, 300.0f, 3.0f, RGB(214, 170, 70));

    if (((g->frame / 20) % 2) == 0) {
        draw_center(gs, "PRESS START", 190.0f, 3.0f, RGB(255, 255, 255));
    }

    draw_text(gs, 150.0f, 246.0f, "D-PAD   MOVE", 2.0f, RGB(230, 226, 210));
    draw_text(gs, 150.0f, 264.0f, "CROSS   PUNCH  COMBO X3", 2.0f, RGB(230, 226, 210));
    draw_text(gs, 150.0f, 282.0f, "SQUARE  KICK", 2.0f, RGB(230, 226, 210));
    draw_text(gs, 150.0f, 300.0f, "CIRCLE  JUMP  CROSS IN AIR = FLY KICK", 2.0f, RGB(230, 226, 210));
    draw_text(gs, 150.0f, 318.0f, "START   PAUSE  SELECT = TITLE", 2.0f, RGB(230, 226, 210));

    fmt_num(buf, g->hiScore > 999999 ? 999999 : g->hiScore, 6);
    {
        char line[24];
        strcpy(line, "HI ");
        strcat(line, buf);
        draw_center(gs, line, 356.0f, 3.0f, RGB(250, 210, 90));
    }
    draw_center(gs, "UNOFFICIAL PS2 HOMEBREW PROTOTYPE", 420.0f, 1.4f, RGB(150, 146, 140));
}

static void draw_overlay(GSGLOBAL *gs, int alpha) {
    rect(gs, 0.0f, 0.0f, SCR_W, SCR_H, RGBA(0, 0, 0, alpha));
}

static void draw_pause(GSGLOBAL *gs, Game *g) {
    draw_overlay(gs, 0x58);
    draw_center(gs, "PAUSE", 160.0f, 8.0f, RGB(250, 214, 120));
    draw_center(gs, "START  RESUME", 240.0f, 3.0f, RGB(240, 236, 224));
    draw_center(gs, "SELECT  TITLE", 270.0f, 3.0f, RGB(200, 196, 186));
    (void)g;
}

static void draw_stageclear(GSGLOBAL *gs, Game *g) {
    char buf[32];
    draw_overlay(gs, 0x50);
    draw_center(gs, "STAGE CLEAR", 130.0f, 6.0f, RGB(250, 214, 120));
    if (g->stage == 0) draw_center(gs, "NEXT: BONE BRIDGE", 200.0f, 3.0f, RGB(240, 236, 224));
    else draw_center(gs, "NEXT: REX NEST", 200.0f, 3.0f, RGB(240, 236, 224));
    fmt_num(buf, g->score > 999999 ? 999999 : g->score, 6);
    draw_center(gs, buf, 240.0f, 3.0f, RGB(240, 236, 224));
    draw_center(gs, "BONUS: 1000 + TIME X 10", 276.0f, 2.0f, RGB(200, 196, 186));
    if (((g->frame / 20) % 2) == 0) draw_center(gs, "PRESS CROSS", 320.0f, 2.0f, RGB(255, 255, 255));
}

static void draw_gameover(GSGLOBAL *gs, Game *g) {
    char buf[32];
    draw_overlay(gs, 0x68);
    draw_center(gs, "GAME OVER", 130.0f, 7.0f, RGB(236, 76, 70));
    {
        char line[32];
        fmt_num(buf, g->score > 999999 ? 999999 : g->score, 6);
        strcpy(line, "SCORE ");
        strcat(line, buf);
        draw_center(gs, line, 220.0f, 3.0f, RGB(240, 236, 224));
    }
    if (((g->frame / 20) % 2) == 0) draw_center(gs, "PRESS CROSS", 290.0f, 3.0f, RGB(255, 255, 255));
    draw_center(gs, "RETURN TO TITLE", 326.0f, 2.0f, RGB(190, 186, 176));
}

static void draw_clear(GSGLOBAL *gs, Game *g) {
    char buf[32];
    char line[32];
    draw_overlay(gs, 0x60);
    draw_center(gs, "MISSION COMPLETE", 110.0f, 4.0f, RGB(250, 214, 120));
    draw_center(gs, "DINO BRAWL", 156.0f, 3.0f, RGB(230, 226, 210));
    fmt_num(buf, g->score > 999999 ? 999999 : g->score, 6);
    strcpy(line, "SCORE ");
    strcat(line, buf);
    draw_center(gs, line, 210.0f, 3.0f, RGB(240, 236, 224));
    fmt_num(buf, g->hiScore > 999999 ? 999999 : g->hiScore, 6);
    strcpy(line, "HI ");
    strcat(line, buf);
    draw_center(gs, line, 250.0f, 3.0f, RGB(250, 210, 90));
    if (((g->frame / 20) % 2) == 0) draw_center(gs, "PRESS CROSS", 310.0f, 3.0f, RGB(255, 255, 255));
}

static void render(GSGLOBAL *gs, Game *g, Fighter *p) {
    gsKit_clear(gs, GS_SETREG_RGBA(8, 8, 14, 0x00));
    if (g->screen == SC_TITLE) {
        draw_title(gs, g);
    } else {
        draw_background(gs, g->stage, g->frame);
        draw_scene(gs, g, p);
        draw_hud(gs, g, p);
        if (g->screen == SC_PAUSE) draw_pause(gs, g);
        else if (g->screen == SC_STAGECLEAR) draw_stageclear(gs, g);
        else if (g->screen == SC_GAMEOVER) draw_gameover(gs, g);
        else if (g->screen == SC_CLEAR) draw_clear(gs, g);
    }
    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
}

/* ================= 输入 ================= */

static char padBuf[256] __attribute__((aligned(64)));

static u32 read_pad(void) {
    struct padButtonStatus buttons;
    u32 paddata = 0;
    if (padGetState(0, 0) == PAD_STATE_STABLE) {
        if (padRead(0, 0, &buttons) != 0) {
            paddata = 0xffff ^ (u32)buttons.btns;
        }
    }
    return paddata;
}

/* ================= 主循环 ================= */

int main(void) {
    GSGLOBAL *gsGlobal;
    Game game;
    Fighter player;
    u32 prev = 0;

    memset(&game, 0, sizeof(game));
    memset(&player, 0, sizeof(player));
    init_player(&player);
    game.screen = SC_TITLE;

    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gsGlobal = gsKit_init_global();
    if (gsGlobal == NULL) return 1;

    gsGlobal->Mode = GS_MODE_NTSC;
    gsGlobal->Interlace = GS_INTERLACED;
    gsGlobal->Field = GS_FRAME;
    gsGlobal->Width = 640;
    gsGlobal->Height = 448;
    gsGlobal->PSM = GS_PSM_CT24;
    gsGlobal->PSMZ = GS_PSMZ_16;
    gsGlobal->DoubleBuffering = GS_SETTING_ON;
    gsGlobal->ZBuffering = GS_SETTING_OFF;
    gsGlobal->PrimAlphaEnable = GS_SETTING_ON;

    gsKit_init_screen(gsGlobal);
    gsKit_mode_switch(gsGlobal, GS_ONESHOT);

    padInit(0);
    padPortOpen(0, 0, padBuf);
    padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);

    for (;;) {
        u32 cur = read_pad();
        u32 pressed = cur & ~prev;
        prev = cur;
        game.frame++;

        switch (game.screen) {
        case SC_TITLE:
            if (pressed & (PAD_START | PAD_CROSS)) {
                start_game(&game, &player);
            }
            break;

        case SC_PLAY:
            if (pressed & PAD_START) {
                game.screen = SC_PAUSE;
                break;
            }
            update_play(&game, &player, pressed, cur);
            break;

        case SC_PAUSE:
            if (pressed & PAD_START) game.screen = SC_PLAY;
            else if (pressed & PAD_SELECT) {
                game.screen = SC_TITLE;
                init_player(&player);
            }
            break;

        case SC_STAGECLEAR:
            game.msgTimer++;
            if (game.msgTimer > 40 &&
                ((pressed & (PAD_CROSS | PAD_START)) || game.msgTimer > 200)) {
                game.stage++;
                start_stage(&game, &player);
            }
            break;

        case SC_GAMEOVER:
            game.msgTimer++;
            if (game.msgTimer > 30 && (pressed & (PAD_CROSS | PAD_START))) {
                game.screen = SC_TITLE;
                init_player(&player);
            }
            break;

        case SC_CLEAR:
            game.msgTimer++;
            if (game.msgTimer > 30 && (pressed & (PAD_CROSS | PAD_START))) {
                game.screen = SC_TITLE;
                init_player(&player);
            }
            break;

        default:
            game.screen = SC_TITLE;
            break;
        }

        render(gsGlobal, &game, &player);
    }

    return 0;
}
