#ifdef _WIN32
#  include <windows.h>
#  include <mmsystem.h>
#  pragma comment(lib, "winmm.lib")
#endif
#include <GL/glut.h>
#include <GL/glu.h>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#ifndef M_PI
#  define M_PI 3.14159265358979323846
#endif
static inline float randf(float a, float b) { return a + (b - a) * ((float)rand() / RAND_MAX); }
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float deg2rad(float d) { return d * (float)M_PI / 180.0f; }
static inline float rad2deg(float r) { return r * 180.0f / (float)M_PI; }
static inline float dist2D(float ax, float az, float bx, float bz) {
    float dx = ax - bx, dz = az - bz;
    return sqrtf(dx * dx + dz * dz);
}
static inline float dist3D(float ax, float ay, float az, float bx, float by, float bz) {
    float dx = ax - bx, dy = ay - by, dz = az - bz;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}
static void ddaLine3D(float x1, float z1, float x2, float z2,
                      float gy, float r, float g, float b, float lw = 1.5f) {
    glDisable(GL_LIGHTING);
    glColor3f(r, g, b);
    glLineWidth(lw);
    float dx = x2 - x1, dz = z2 - z1;
    float steps = (fabsf(dx) > fabsf(dz)) ? fabsf(dx) : fabsf(dz);
    if (steps < 0.001f) { glLineWidth(1); glEnable(GL_LIGHTING); return; }
    float xInc = dx / steps, zInc = dz / steps, x = x1, z = z1;
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= (int)steps; i++)
    {
        glVertex3f(x, gy, z);
        x += xInc;
        z += zInc;
    }
    glEnd();
    glLineWidth(1);
    glEnable(GL_LIGHTING);
}
static void bresenhamLine3D(float wx1, float wz1, float wx2, float wz2,
                             float gy, float r, float g, float b, float lw = 1.5f) {
    glDisable(GL_LIGHTING);
    glColor3f(r, g, b);
    glLineWidth(lw);
    int S = 10;
    int x1 = (int)(wx1 * S), z1 = (int)(wz1 * S);
    int x2 = (int)(wx2 * S), z2 = (int)(wz2 * S);
    int dx = abs(x2 - x1), dz = abs(z2 - z1);
    int sx = (x1 < x2) ? 1 : -1, sz = (z1 < z2) ? 1 : -1, err = dx - dz;
    glBegin(GL_POINTS);
    glPointSize(2);
    while (true)
    {
        glVertex3f((float)x1 / S, gy, (float)z1 / S);
        if (x1 == x2 && z1 == z2) break;
        int e2 = 2 * err;
        if (e2 > -dz) { err -= dz; x1 += sx; }
        if (e2 <  dx) { err += dx; z1 += sz; }
    }
    glEnd();
    glPointSize(1);
    glLineWidth(1);
    glEnable(GL_LIGHTING);
}
static void bresenhamCircle3D(float cx, float cz, float radius,
                               float gy, float r, float g, float b, float lw = 1.5f) {
    glDisable(GL_LIGHTING);
    glColor3f(r, g, b);
    glPointSize(lw + 0.5f);
    int S = 10, R = (int)(radius * S), x = 0, z = R, d = 3 - 2 * R;
    glBegin(GL_POINTS);
#define PLOT8(px, pz) \
    glVertex3f(cx + (float)(px) / S, gy, cz + (float)(pz) / S); \
    glVertex3f(cx - (float)(px) / S, gy, cz + (float)(pz) / S); \
    glVertex3f(cx + (float)(px) / S, gy, cz - (float)(pz) / S); \
    glVertex3f(cx - (float)(px) / S, gy, cz - (float)(pz) / S); \
    glVertex3f(cx + (float)(pz) / S, gy, cz + (float)(px) / S); \
    glVertex3f(cx - (float)(pz) / S, gy, cz + (float)(px) / S); \
    glVertex3f(cx + (float)(pz) / S, gy, cz - (float)(px) / S); \
    glVertex3f(cx - (float)(pz) / S, gy, cz - (float)(px) / S);
    while (z >= x)
    {
        PLOT8(x, z);
        if (d < 0) { d += 4 * x + 6; }
        else       { d += 4 * (x - z) + 10; z--; }
        x++;
    }
#undef PLOT8
    glEnd();
    glPointSize(1);
    glEnable(GL_LIGHTING);
}
static int W = 1280, H = 720;
static float T = 0;
#define ARENA_SIZE 80.0f
struct Building {
    float x, z, w, d, h;
    float doorOffZ, doorW, doorH, wallThick;
    float r, g, b;
    int   floors;
    bool  hasDoor;
};
static const Building BUILDINGS[] =
{
    {  0,  0, 52, 18, 28, -9, 5.0f, 5.5f, 0.8f,  0.93f, 0.93f, 0.92f, 8, true },
    { -35, -40, 20, 14,  9, -7, 3.2f, 4.0f, 0.6f,  0.88f, 0.84f, 0.78f, 3, true },
    {  35, -40, 20, 14,  9, -7, 3.2f, 4.0f, 0.6f,  0.82f, 0.85f, 0.80f, 3, true },
    { -35,  40, 20, 14,  9,  7, 3.2f, 4.0f, 0.6f,  0.80f, 0.82f, 0.88f, 3, true },
    {  35,  40, 20, 14,  9,  7, 3.2f, 4.0f, 0.6f,  0.86f, 0.80f, 0.80f, 3, true },
};
static const int NUM_BUILDINGS = 5;
struct Box { float x, z, w, d, h; };
static const Box coverBoxes[] =
{
    { -10, -20, 3, 3, 1.8f }, {  10, -20, 3, 3, 1.8f }, {   0, -28, 4, 2, 1.8f },
    { -50,  10, 4, 3, 2.0f }, {  50,  10, 4, 3, 2.0f }, {   0,  28, 4, 2, 1.8f },
    { -10,  20, 3, 3, 1.8f }, {  10,  20, 3, 3, 1.8f },
};
static const int NUM_BOXES = 8;
enum WeaponType { PISTOL = 0, SHOTGUN, ROCKET };
struct WeaponDef {
    const char* name;
    int   maxAmmo, clipSize;
    float fireRate, damage, bulletSpeed, spread;
    int   pelletsPerShot;
    float color[3];
};
static const WeaponDef WEAPONS[3] =
{
    { "PISTOL",  60, 12, 12, 55, 1.8f, 0.015f, 1, { 1.0f, 0.9f, 0.2f } },
    { "SHOTGUN", 32,  8, 30, 28, 1.4f, 0.12f,  7, { 1.0f, 0.5f, 0.1f } },
    { "ROCKET",  10,  3, 60, 200, 1.0f, 0.00f, 1, { 1.0f, 0.2f, 0.2f } },
};


static bool soundEnabled = true, bgmEnabled = true;
static void stopBGM() {
#ifdef _WIN32
    mciSendStringA("stop bgm", NULL, 0, NULL);
    mciSendStringA("close bgm", NULL, 0, NULL);
#endif
}
static void startBGM() {
#ifdef _WIN32
    if (!soundEnabled || !bgmEnabled) return;
    stopBGM();
    if (mciSendStringA("open \"sounds\\bgm.wav\" type waveaudio alias bgm", NULL, 0, NULL) == 0)
        mciSendStringA("play bgm repeat", NULL, 0, NULL);
#endif
}
static void playSFX(const char* file, int freq = 0, int ms = 80) {
#ifdef _WIN32
    if (!soundEnabled) return;
    if (!PlaySoundA(file, NULL, SND_FILENAME | SND_ASYNC | SND_NOSTOP) && freq > 0)
        Beep(freq, ms);
#else
    (void)file; (void)freq; (void)ms;
#endif
}
static void playWeaponSound(int weapon) {
    if      (weapon == PISTOL)  playSFX("sounds\\pistol.wav", 900, 45);
    else if (weapon == SHOTGUN) playSFX("sounds\\shotgun.wav", 450, 70);
    else                        playSFX("sounds\\rocket.wav", 300, 100);
}
static void playReloadSound()    { playSFX("sounds\\reload.wav",    650, 90);  }
static void playExplosionSound() { playSFX("sounds\\explosion.wav", 220, 140); }
static void playGameOverSound()  { stopBGM(); playSFX("sounds\\gameover.wav", 180, 260); }
static void playPickupSound()    { playSFX("sounds\\pickup.wav",   1200, 60); }
static void playWaveClearSound() { playSFX("sounds\\waveclear.wav",1000, 140); }
static void playPlayerHitSound() { playSFX("sounds\\hurt.wav",      520, 55); }
struct Player {
    float x = 0, y = 0, z = 0;
    float angle = 0, walkCycle = 0, dodgeTimer = 0, damageFlash = 0;
    float fireCooldown = 0, muzzleFlash = 0, reloadTimer = 0, invincTimer = 0;
    int   health = 100, maxHealth = 100, lives = 3, score = 0, weapon = 0;
    int   ammo[3] = { 48, 24, 6 };
    int   clip[3] = { 12,  8, 3 };
    bool  reloading = false, alive = true;
} player;
static float camYaw = 0, camPitch = 12, camDist = 5.5f, camRightOfs = 0.9f, camEyeH = 1.55f;
static float camEyeX = 0, camEyeY = 5, camEyeZ = 5;
static float camTgtX = 0, camTgtY = 1.5f, camTgtZ = 0;
static float aimDirX = 0, aimDirY = 0, aimDirZ = -1;
static int   mouseLastX = W / 2, mouseLastY = H / 2;
struct Bullet {
    float x, y, z, vx, vy, vz, life, r, g, b;
    bool  active, isRocket;
};
#define MAX_BULLETS 300
static Bullet bullets[MAX_BULLETS];
struct Particle {
    float x, y, z, vx, vy, vz, life, maxLife, r, g, b, a, size;
    bool  active;
};
#define MAX_PARTICLES 800
static Particle particles[MAX_PARTICLES];
static void spawnParticle(float x, float y, float z,
    float vx, float vy, float vz,
    float life, float r, float g, float b, float sz) {
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (!particles[i].active)
        {
            particles[i] = { x, y, z, vx, vy, vz, life, life, r, g, b, 1, sz, true };
            return;
        }
    }
}
static void spawnExplosion(float x, float y, float z, float sc) {
    for (int i = 0; i < 50; i++)
    {
        float spd = randf(2, 7) * sc;
        float th = randf(0, 2 * (float)M_PI), ph = randf(0, (float)M_PI);
        spawnParticle(x, y, z,
            spd * sinf(ph) * cosf(th), spd * cosf(ph) * 0.6f + 3, spd * sinf(ph) * sinf(th),
            randf(0.4f, 1.2f), randf(0.8f, 1), randf(0.2f, 0.7f), 0, randf(0.1f, 0.5f));
    }
}
static void spawnBlood(float x, float y, float z, bool hs = false) {
    int n = hs ? 20 : 8;
    float spd = hs ? 4.0f : 2.5f;
    for (int i = 0; i < n; i++)
    {
        float sp = randf(0.5f, spd), a = randf(0, 2 * (float)M_PI);
        spawnParticle(x, y, z, sp * cosf(a), randf(0.5f, spd), sp * sinf(a),
            randf(0.4f, hs ? 1.2f : 0.8f), hs ? 0.95f : 0.8f, 0.03f, 0.03f, randf(0.06f, 0.18f));
    }
}
static void spawnHitSparks(float x, float y, float z) {
    for (int i = 0; i < 10; i++)
    {
        float sp = randf(1, 4), a = randf(0, 2 * (float)M_PI);
        spawnParticle(x, y, z, sp * cosf(a), randf(1, 3), sp * sinf(a),
            randf(0.2f, 0.5f), 1, randf(0.5f, 1), 0, 0.06f);
    }
}
enum EnemyState { E_PATROL, E_CHASE, E_ATTACK, E_DEAD };
struct Enemy {
    float x, z, angle, health, maxHealth;
    float attackCooldown, walkCycle, deathTimer;
    float patrolAngle, patrolTimer, alertTimer, flashTimer;
    float headX, headY, headZ, headRadius;
    EnemyState state;
    bool  active;
    int   type;
};
#define MAX_ENEMIES 50
static Enemy enemies[MAX_ENEMIES];
static int   waveNum = 1, enemiesAlive = 0;
static bool  waveClear = false, gameOver = false, gameStarted = false;
struct EnemyDef { float health, speed, damage, r, g, b, scale, headH; };
static const EnemyDef EDEFS[3] =
{
    { 100, 0.060f,  8, 0.20f, 0.75f, 0.20f, 1.0f, 2.08f },
    { 150, 0.035f, 15, 0.75f, 0.20f, 0.20f, 1.4f, 2.08f },
    {  50, 0.095f,  6, 0.85f, 0.75f, 0.10f, 0.8f, 2.08f },
};
enum PickupType { PU_HEALTH = 0, PU_AMMO, PU_WEAPON };
struct Pickup {
    float x, z, bobT, spinAngle;
    PickupType type;
    int   weaponType;
    bool  active;
};
#define MAX_PICKUPS 12
static Pickup pickups[MAX_PICKUPS];
static float headshotTimer = 0, headshotFlash = 0;
struct FloatText { float x, y, z, life; char txt[32]; float r, g, b; };
#define MAX_FTX 20
static FloatText ftexts[MAX_FTX];
static void addFText(float x, float y, float z,
    const char* t, float r, float g, float b) {
    for (int i = 0; i < MAX_FTX; i++)
    {
        if (ftexts[i].life <= 0)
        {
            ftexts[i] = { x, y + 0.5f, z, 100, {}, r, g, b };
            strncpy(ftexts[i].txt, t, 31);
            return;
        }
    }
}
static void text2D(int x, int y, const char* s, void* f = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2i(x, y);
    for (; *s; s++) glutBitmapCharacter(f, *s);
}
static void text3D(float x, float y, float z, const char* s) {
    glRasterPos3f(x, y, z);
    for (; *s; s++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *s);
}

static void begin2D();
static void end2D();
static int textWidth(void* f, const char* s) {
    int w = 0;
    for (; *s; s++) w += glutBitmapWidth(f, *s);
    return w;
}
static void text3DCentered(float x, float y, float z, const char* s, void* f = GLUT_BITMAP_HELVETICA_12) {
    GLdouble mv[16], pr[16], sx, sy, sz;
    GLint vp[4];
    glGetDoublev(GL_MODELVIEW_MATRIX, mv);
    glGetDoublev(GL_PROJECTION_MATRIX, pr);
    glGetIntegerv(GL_VIEWPORT, vp);
    if (gluProject(x, y, z, mv, pr, vp, &sx, &sy, &sz) == GL_TRUE) {
        begin2D();
        glColor3f(1, 1, 1);
        text2D((int)(sx - textWidth(f, s) / 2), (int)sy, s, f);
        end2D();
    }
}
static void drawBox(float x, float y, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(w, h, d);
    glutSolidCube(1);
    glPopMatrix();
}
static void matSet(float r, float g, float b, float sp = 0.3f, float sh = 20) {
    GLfloat dif[]  = { r, g, b, 1 };
    GLfloat spec[] = { sp, sp, sp, 1 };
    GLfloat shin[] = { sh };
    GLfloat zero[] = { 0, 0, 0, 1 };
    glMaterialfv(GL_FRONT, GL_DIFFUSE,   dif);
    glMaterialfv(GL_FRONT, GL_SPECULAR,  spec);
    glMaterialfv(GL_FRONT, GL_SHININESS, shin);
    glMaterialfv(GL_FRONT, GL_EMISSION,  zero);
    glColor3f(r, g, b);
}
struct RGB { float r, g, b; };
static RGB rgb(float r, float g, float b) {
    RGB c = { r, g, b };
    return c;
}
static RGB scaleRGB(const RGB& c, float k) {
    return rgb(clampf(c.r * k, 0, 1), clampf(c.g * k, 0, 1), clampf(c.b * k, 0, 1));
}
static RGB addRGB(const RGB& c, float v) {
    return rgb(clampf(c.r + v, 0, 1), clampf(c.g + v, 0, 1), clampf(c.b + v, 0, 1));
}
static void setMat(const RGB& c, float sp = 0.3f, float sh = 20) {
    matSet(c.r, c.g, c.b, sp, sh);
}
static void begin2D() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, W, 0, H);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
}
static void end2D() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}
static void drawRect2D(int x1, int y1, int x2, int y2) {
    glBegin(GL_QUADS);
    glVertex2i(x1, y1); glVertex2i(x2, y1);
    glVertex2i(x2, y2); glVertex2i(x1, y2);
    glEnd();
}
static void drawOutline2D(int x1, int y1, int x2, int y2) {
    glBegin(GL_LINE_LOOP);
    glVertex2i(x1, y1); glVertex2i(x2, y1);
    glVertex2i(x2, y2); glVertex2i(x1, y2);
    glEnd();
}
static void drawPanel2D(int x1, int y1, int x2, int y2,
                        float r, float g, float b, float a) {
    glColor4f(r, g, b, a);
    drawRect2D(x1, y1, x2, y2);
}
static void drawFullScreenTint(float r, float g, float b, float a) {
    drawPanel2D(0, 0, W, H, r, g, b, a);
}
static bool boxContains(const Box& b, float px, float pz, float m = 0.35f) {
    return px > b.x - b.w / 2 - m && px < b.x + b.w / 2 + m
        && pz > b.z - b.d / 2 - m && pz < b.z + b.d / 2 + m;
}
static bool inAnyBox(float px, float pz, float m = 0.35f) {
    for (int i = 0; i < NUM_BOXES; i++)
        if (boxContains(coverBoxes[i], px, pz, m)) return true;
    return false;
}
static bool inBuildingWall(const Building& b, float px, float pz, float m = 0.35f) {
    float hw = b.w / 2 + m, hd = b.d / 2 + m;
    if (fabsf(px - b.x) > hw || fabsf(pz - b.z) > hd) return false;
    float lx = px - b.x, lz = pz - b.z;
    if (fabsf(lx) < b.w / 2 - b.wallThick - 0.05f
     && fabsf(lz) < b.d / 2 - b.wallThick - 0.05f) return false;
    if (b.hasDoor)
    {
        float dFaceZ = (b.doorOffZ < 0) ? -b.d / 2 : b.d / 2;
        if (fabsf(lz - dFaceZ) < b.wallThick + m + 0.3f
         && fabsf(lx) < b.doorW / 2 + 0.15f) return false;
    }
    return true;
}
static bool inAnyBuilding(float px, float pz, float m = 0.35f) {
    for (int i = 0; i < NUM_BUILDINGS; i++)
        if (inBuildingWall(BUILDINGS[i], px, pz, m)) return true;
    return false;
}
static bool blockedAt(float x, float z, float m = 0.35f) {
    return inAnyBox(x, z, m) || inAnyBuilding(x, z, m);
}
static void moveEntity(float& x, float& z, float nx, float nz, float m = 0.35f) {
    if (!blockedAt(nx, z, m)) x = nx;
    if (!blockedAt(x, nz, m)) z = nz;
}
static void drawFacadeWall(float hw, float fz, float wt,
                           float wallW, float wallH,
                           float doorW, float doorH, bool hasDoor) {
    if (!hasDoor)
    {
        drawBox(0, wallH / 2, fz, wallW, wallH, wt);
        return;
    }
    float dHW = doorW / 2;
    float sideW = hw - dHW;
    if (sideW > 0.01f) drawBox(-hw + sideW / 2, wallH / 2, fz, sideW, wallH, wt);
    drawBox(hw - sideW / 2, wallH / 2, fz, sideW, wallH, wt);
    drawBox(0, doorH + (wallH - doorH) / 2, fz, doorW, wallH - doorH, wt);
}
static void drawFacadeWindows(const Building& b, float hw, float fz, float wt, float flH, bool skipDoor) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    int nw = (int)(b.w / 3.5f);
    float ww = 1.3f;
    for (int fl = 0; fl < b.floors; fl++)
    {
        float wy = fl * flH + flH * 0.35f;
        float wh = flH * 0.45f;
        for (int wn = 0; wn < nw; wn++)
        {
            float wx = -hw + (wn + 0.5f) * (b.w / nw);
            if (skipDoor && fl == 0 && fabsf(wx) < b.doorW / 2 + 0.2f) continue;
            glColor4f(0.5f, 0.7f, 0.92f, 0.72f);
            glBegin(GL_QUADS);
            glVertex3f(wx - ww / 2, wy,      fz - wt / 2 - 0.01f);
            glVertex3f(wx + ww / 2, wy,      fz - wt / 2 - 0.01f);
            glVertex3f(wx + ww / 2, wy + wh, fz - wt / 2 - 0.01f);
            glVertex3f(wx - ww / 2, wy + wh, fz - wt / 2 - 0.01f);
            glEnd();
            glColor4f(0.82f, 0.80f, 0.75f, 1);
            glBegin(GL_LINE_LOOP);
            glVertex3f(wx - ww / 2 - 0.05f, wy - 0.05f,      fz - wt / 2 - 0.02f);
            glVertex3f(wx + ww / 2 + 0.05f, wy - 0.05f,      fz - wt / 2 - 0.02f);
            glVertex3f(wx + ww / 2 + 0.05f, wy + wh + 0.05f, fz - wt / 2 - 0.02f);
            glVertex3f(wx - ww / 2 - 0.05f, wy + wh + 0.05f, fz - wt / 2 - 0.02f);
            glEnd();
        }
    }
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
static void drawBangladeshFlag(float x, float z, float pH);

static void drawBuilding(const Building& b) {
    glPushMatrix();
    glTranslatef(b.x, 0, b.z);
    float hw = b.w / 2;
    float hd = b.d / 2;
    float flH = b.h / b.floors;
    float wt = b.wallThick;
    matSet(0.62f, 0.58f, 0.50f);
    drawBox(0, 0.05f, 0, b.w, 0.12f, b.d);
    matSet(b.r, b.g, b.b, 0.4f, 30);
    drawFacadeWall(hw, -hd, wt, b.w, b.h, b.doorW, b.doorH, b.hasDoor && b.doorOffZ < 0);
    drawFacadeWindows(b, hw, -hd, wt, flH, b.hasDoor && b.doorOffZ < 0);
    matSet(b.r * 0.92f, b.g * 0.92f, b.b * 0.92f);
    drawFacadeWall(hw, hd, wt, b.w, b.h, b.doorW, b.doorH, b.hasDoor && b.doorOffZ > 0);
    matSet(b.r * 0.88f, b.g * 0.88f, b.b * 0.88f);
    drawBox(-hw, b.h / 2, 0, wt, b.h, b.d - wt * 2);
    drawBox( hw, b.h / 2, 0, wt, b.h, b.d - wt * 2);
    matSet(b.r * 0.78f, b.g * 0.78f, b.b * 0.78f, 0.2f, 10);
    for (int fl = 1; fl <= b.floors; fl++)
        drawBox(0, fl * flH, 0, b.w + 0.2f, 0.25f, b.d + 0.2f);
    matSet(b.r * 0.82f, b.g * 0.82f, b.b * 0.82f, 0.4f, 30);
    drawBox(0, b.h + 0.3f, 0, b.w + 0.4f, 0.6f, b.d + 0.4f);
    if (b.hasDoor)
    {
        float dFZ = (b.doorOffZ < 0) ? -hd : hd;
        float dHW = b.doorW / 2;
        float fT = 0.12f;
        float sign = (b.doorOffZ < 0) ? -1.0f : 1.0f;
        matSet(0.35f, 0.28f, 0.20f, 0.3f, 15);
        drawBox(-dHW - fT / 2, b.doorH / 2, dFZ, fT, b.doorH, wt + 0.1f);
        drawBox( dHW + fT / 2, b.doorH / 2, dFZ, fT, b.doorH, wt + 0.1f);
        drawBox(0, b.doorH + fT / 2, dFZ, dHW * 2 + fT * 2, fT, wt + 0.1f);
        matSet(0.42f, 0.33f, 0.22f, 0.4f, 20);
        glPushMatrix();
        glTranslatef(dHW * sign * 0.6f, b.doorH / 2, dFZ);
        glRotatef(-60.0f * sign, 0, 1, 0);
        glScalef(dHW * 1.8f, b.doorH, 0.08f);
        glutSolidCube(1);
        glPopMatrix();
    }
    glPopMatrix();
}

static void drawDIUMainBuildingDetails() {
    const Building& b = BUILDINGS[0];
    float bh = b.h, bw = b.w, bd = b.d, rx = 0, rRad = 8, rH = 10, rz = -bd / 2 - rRad * 0.6f;
    matSet(0.06f, 0.08f, 0.14f); drawBox(0, bh + 2.8f, -bd / 2 + 0.22f, 36, 4.5f, 0.40f);
    matSet(0.92f, 0.92f, 0.90f); drawBox(0, bh + 2.8f, -bd / 2 + 0.12f, 36.8f, 5.2f, 0.12f);
    matSet(0.97f, 0.82f, 0.08f); drawBox(-16.5f, bh + 3, -bd / 2 + 0.08f, 2.8f, 2.2f, 0.07f);
    matSet(0.10f, 0.30f, 0.72f); drawBox(0, bh + 0.5f, 0, bw + 1.5f, 1, bd + 1);
    glDisable(GL_LIGHTING); glColor3f(1, 1, 1);
    text3DCentered(0, bh + 2.8f, -bd / 2 - 0.30f, "Daffodil International University");
    glEnable(GL_LIGHTING);
    matSet(0.93f, 0.93f, 0.92f);
    for (int c = 0; c < 10; c++) {
        float ca = (float)c / 10 * 2 * (float)M_PI;
        glPushMatrix(); glTranslatef(rx + (rRad - 0.3f) * sinf(ca), 0, rz + (rRad - 0.3f) * cosf(ca)); glRotatef(-90, 1, 0, 0);
        GLUquadric* qc = gluNewQuadric(); gluCylinder(qc, 0.30f, 0.25f, rH, 10, 2); gluDeleteQuadric(qc);
        glPopMatrix();
    }
    matSet(0.48f, 0.28f, 0.10f, 0.6f, 45);
    glPushMatrix(); glTranslatef(rx, rH + 0.2f, rz); glScalef(rRad + 1.2f, rRad * 0.28f, rRad + 1.2f);
    for (int lat = 0; lat < 8; lat++) {
        float a0 = (float)lat / 8 * (float)M_PI * 0.5f, a1 = (float)(lat + 1) / 8 * (float)M_PI * 0.5f;
        glBegin(GL_QUAD_STRIP);
        for (int lon = 0; lon <= 24; lon++) {
            float lo = (float)lon / 24 * 2 * (float)M_PI;
            glNormal3f(sinf(lo) * cosf(a0), sinf(a0), cosf(lo) * cosf(a0)); glVertex3f(sinf(lo) * cosf(a0), sinf(a0), cosf(lo) * cosf(a0));
            glNormal3f(sinf(lo) * cosf(a1), sinf(a1), cosf(lo) * cosf(a1)); glVertex3f(sinf(lo) * cosf(a1), sinf(a1), cosf(lo) * cosf(a1));
        }
        glEnd();
    }
    glPopMatrix();
    matSet(0.85f, 0.83f, 0.80f);
    for (int st = 0; st < 5; st++) drawBox(rx, st * 0.28f, rz - rRad - 0.5f + st * 0.5f, 10, 0.30f, 0.90f);
    drawBangladeshFlag(rx - 6, rz - rRad - 1, 12); drawBangladeshFlag(rx + 6, rz - rRad - 1, 12);
}
static void drawBangladeshFlag(float x, float z, float pH) {
    GLfloat zero4[] = { 0, 0, 0, 1 };
    glMaterialfv(GL_FRONT, GL_EMISSION, zero4);
    matSet(0.68f, 0.68f, 0.70f, 0.4f, 30);
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(-90, 1, 0, 0);
    GLUquadric* q = gluNewQuadric();
    gluCylinder(q, 0.10f, 0.07f, pH, 8, 2);
    gluDeleteQuadric(q);
    glPopMatrix();
    matSet(0.82f, 0.78f, 0.55f, 0.6f, 40);
    glPushMatrix();
    glTranslatef(x, pH, z);
    glutSolidSphere(0.14f, 8, 8);
    glPopMatrix();
    glDisable(GL_LIGHTING);
    float ft = T * 0.045f, fw = 2.8f, fh = 1.7f, fy = pH - fh - 0.1f;
    for (int s = 0; s < 8; s++)
    {
        float t0 = (float)s / 8, t1 = (float)(s + 1) / 8;
        float wx0 = x + t0 * fw, wx1 = x + t1 * fw;
        float wz0 = z + 0.18f * sinf(ft + t0 * 2.5f);
        float wz1 = z + 0.18f * sinf(ft + t1 * 2.5f);
        glColor3f(0, 0.55f, 0.22f);
        glBegin(GL_QUADS);
        glVertex3f(wx0, fy,      wz0);
        glVertex3f(wx1, fy,      wz1);
        glVertex3f(wx1, fy + fh, wz1);
        glVertex3f(wx0, fy + fh, wz0);
        glEnd();
    }
    float cirX = x + fw * 0.45f, cirY = fy + fh * 0.5f;
    float cirZ = z + 0.18f * sinf(ft + 0.45f * 2.5f) - 0.01f, cirR = fh * 0.32f;
    glColor3f(0.88f, 0.08f, 0.08f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(cirX, cirY, cirZ);
    for (int ci = 0; ci <= 20; ci++)
    {
        float ca = (float)ci / 20 * 2 * (float)M_PI;
        glVertex3f(cirX + cirR * cosf(ca), cirY + cirR * sinf(ca), cirZ);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glMaterialfv(GL_FRONT, GL_EMISSION, zero4);
}
static void drawTree(float x, float z, float h) {
    matSet(0.45f, 0.28f, 0.10f);
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(-90, 1, 0, 0);
    GLUquadric* q = gluNewQuadric();
    gluCylinder(q, 0.18f, 0.12f, h * 0.35f, 8, 2);
    gluDeleteQuadric(q);
    glPopMatrix();
    for (int l = 0; l < 3; l++)
    {
        float ly = h * 0.3f + l * h * 0.22f, lr = h * 0.38f - l * 0.08f, dk = (float)l / 3 * 0.2f;
        matSet(0.14f - dk, 0.46f - dk * 0.5f, 0.10f, 0.05f, 5);
        glPushMatrix();
        glTranslatef(x, ly, z);
        glScalef(lr, lr * 0.7f, lr);
        glutSolidSphere(1, 10, 7);
        glPopMatrix();
    }
}
static void drawArena() {
    float A = ARENA_SIZE;
    matSet(0.48f, 0.42f, 0.28f, 0.05f, 3);
    glBegin(GL_QUADS); glNormal3f(0, 1, 0);
    glVertex3f(-A - 15, 0, -A - 15); glVertex3f(A + 15, 0, -A - 15);
    glVertex3f( A + 15, 0,  A + 15); glVertex3f(-A - 15, 0,  A + 15);
    glEnd();
    matSet(0.22f, 0.58f, 0.18f, 0.05f, 3);
    glBegin(GL_QUADS); glNormal3f(0, 1, 0);
    glVertex3f(-A, 0, -A); glVertex3f(A, 0, -A);
    glVertex3f( A, 0,  A); glVertex3f(-A, 0,  A);
    glEnd();
    glDisable(GL_LIGHTING);
    for (int s = -19; s <= 19; s++)
    {
        float sh = (s % 2 == 0) ? 0.26f : 0.21f;
        glColor3f(sh, 0.60f, sh * 0.8f);
        float z1 = s * 4.2f, z2 = z1 + 4.2f;
        glBegin(GL_QUADS);
        glVertex3f(-A + 1, 0.01f, z1); glVertex3f(A - 1, 0.01f, z1);
        glVertex3f( A - 1, 0.01f, z2); glVertex3f(-A + 1, 0.01f, z2);
        glEnd();
    }
    ddaLine3D(-A, 0, A, 0, 0.02f, 0.25f, 0.25f, 0.25f, 6);
    ddaLine3D(0, -A, 0, A, 0.02f, 0.25f, 0.25f, 0.25f, 6);
    bresenhamCircle3D(0, 0, 10.5f, 0.03f, 0.92f, 0.92f, 0.92f, 2.5f);
    for (int i = 0; i < NUM_BUILDINGS; i++) drawBuilding(BUILDINGS[i]);
    drawDIUMainBuildingDetails();
    matSet(0.36f, 0.34f, 0.32f);
    for (int i = 0; i < NUM_BOXES; i++)
        drawBox(coverBoxes[i].x, coverBoxes[i].h / 2, coverBoxes[i].z,
                coverBoxes[i].w, coverBoxes[i].h, coverBoxes[i].d);
    drawTree(-60, -60, 5.5f); drawTree(60, -60, 4.8f); drawTree(-60,  60, 5.2f);
    drawTree( 60,  60, 4.5f); drawTree(-60,   0, 5.0f); drawTree( 60,   0, 5.0f);
    drawBangladeshFlag(-70, -70, 9.0f); drawBangladeshFlag(70, -70, 9.0f); drawBangladeshFlag(-70, 70, 9.0f);
    drawBangladeshFlag( 70,  70, 9.0f); drawBangladeshFlag( 0, -50, 8.5f); drawBangladeshFlag( 0, 50, 8.5f);
    float wt = 1, wh = 2.2f;
    matSet(0.88f, 0.86f, 0.82f);
    drawBox(0, wh / 2, -A - wt / 2, A * 2 + wt * 2, wh, wt);
    drawBox(0, wh / 2,  A + wt / 2, A * 2 + wt * 2, wh, wt);
    drawBox(-A - wt / 2, wh / 2, 0, wt, wh, A * 2);
    drawBox( A + wt / 2, wh / 2, 0, wt, wh, A * 2);
    matSet(0.20f, 0.38f, 0.72f);
    drawBox(0, wh + 0.15f, -A - wt / 2, A * 2 + wt * 2, 0.30f, wt + 0.1f);
    drawBox(0, wh + 0.15f,  A + wt / 2, A * 2 + wt * 2, 0.30f, wt + 0.1f);
    drawBox(-A - wt / 2, wh + 0.15f, 0, wt + 0.1f, 0.30f, A * 2);
    drawBox( A + wt / 2, wh + 0.15f, 0, wt + 0.1f, 0.30f, A * 2);
}
static void drawShadow(float x, float z, float sc) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.28f);
    glPushMatrix();
    glTranslatef(x, 0.01f, z);
    glScalef(sc, 1, sc);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0, 0, 0);
    for (int i = 0; i <= 20; i++)
    {
        float a = (float)i / 20 * 2 * (float)M_PI;
        glVertex3f(0.7f * cosf(a), 0, 0.7f * sinf(a));
    }
    glEnd();
    glPopMatrix();
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
static void drawLegPair(float swing, const RGB& c) {
    setMat(c);
    glPushMatrix();
    glTranslatef(-0.18f, 0, 0);
    glRotatef(swing, 1, 0, 0);
    drawBox(0, 0.5f, 0, 0.28f, 1, 0.28f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.18f, 0, 0);
    glRotatef(-swing, 1, 0, 0);
    drawBox(0, 0.5f, 0, 0.28f, 1, 0.28f);
    glPopMatrix();
}
static void drawArmPair(float y, float tilt, const RGB& c) {
    setMat(c);
    for (int i = -1; i <= 1; i += 2)
    {
        glPushMatrix();
        glTranslatef(0.32f * i, y, 0);
        glRotatef(tilt, 1, 0, 0);
        drawBox(0, -0.3f, 0, 0.20f, 0.6f, 0.20f);
        glPopMatrix();
    }
}
static void drawHeadAt(float y, float radius, const RGB& c) {
    setMat(c);
    glPushMatrix();
    glTranslatef(0, y, 0);
    glutSolidSphere(radius, 12, 8);
    glPopMatrix();
}
static void drawHelmetAt(float y, float radius, float squashY, const RGB& c) {
    setMat(c);
    glPushMatrix();
    glTranslatef(0, y, 0);
    glScalef(1, squashY, 1);
    glutSolidSphere(radius, 12, 8);
    glPopMatrix();
}
static void drawEnemyEyes(const Enemy& e) {
    if (e.state == E_DEAD) return;
    glDisable(GL_LIGHTING);
    float ew = (e.state == E_ATTACK || e.state == E_CHASE) ? 1.0f : 0.4f;
    glColor3f(ew, 0.05f, 0.05f);
    glPushMatrix(); glTranslatef(-0.10f, 2.12f, -0.28f); glutSolidSphere(0.05f, 5, 5); glPopMatrix();
    glPushMatrix(); glTranslatef( 0.10f, 2.12f, -0.28f); glutSolidSphere(0.05f, 5, 5); glPopMatrix();
    glEnable(GL_LIGHTING);
}
static void drawEnemyHPBar(const Enemy& e, float sc) {
    if (e.state == E_DEAD) return;
    glDisable(GL_LIGHTING);
    float hf = e.health / e.maxHealth;
    float bA = rad2deg(atan2f(camEyeX - e.x, camEyeZ - e.z));
    glPushMatrix();
    glTranslatef(e.x, sc * 2.95f + 0.3f, e.z);
    glRotatef(bA, 0, 1, 0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.7f);
    glBegin(GL_QUADS);
    glVertex3f(-0.6f, -0.05f, 0); glVertex3f(0.6f, -0.05f, 0);
    glVertex3f( 0.6f,  0.15f, 0); glVertex3f(-0.6f,  0.15f, 0);
    glEnd();
    glColor4f(1 - hf, hf, 0.1f, 0.9f);
    glBegin(GL_QUADS);
    glVertex3f(-0.58f, -0.03f, 0);
    glVertex3f(-0.58f + 1.16f * hf, -0.03f, 0);
    glVertex3f(-0.58f + 1.16f * hf,  0.13f, 0);
    glVertex3f(-0.58f,  0.13f, 0);
    glEnd();
    glDisable(GL_BLEND);
    glPopMatrix();
    glEnable(GL_LIGHTING);
}
static void drawPlayer() {
    if (!player.alive) return;
    const RGB leg    = rgb(0.10f, 0.18f, 0.52f);
    const RGB body   = rgb(0.14f, 0.44f, 0.42f);
    const RGB skin   = rgb(0.84f, 0.67f, 0.54f);
    const RGB helmet = rgb(0.16f, 0.20f, 0.22f);
    const RGB arm    = rgb(0.12f, 0.18f, 0.20f);
    drawShadow(player.x, player.z, 1);
    glPushMatrix();
    glTranslatef(player.x, 0, player.z);
    glRotatef(-rad2deg(player.angle), 0, 1, 0);
    float ls = sinf(player.walkCycle) * 25;
    drawLegPair(ls, leg);
    setMat(body);
    drawBox(0, 1.4f, 0, 0.55f, 0.85f, 0.40f);
    drawHeadAt(2.15f, 0.28f, skin);
    drawHelmetAt(2.25f, 0.32f, 0.7f, helmet);
    drawArmPair(1.55f, -40, arm);
    glPopMatrix();
}
static void drawEnemy(Enemy& e) {
    if (!e.active) return;
    const EnemyDef& ed = EDEFS[e.type];
    float sc = ed.scale;
    float ls = sinf(e.walkCycle) * 20;
    float fl = (e.flashTimer > 0) ? 1.0f : 0.0f;
    RGB body = rgb(ed.r, ed.g, ed.b);
    RGB leg  = rgb(0.20f, 0.15f, 0.10f);
    RGB head = scaleRGB(body, 0.65f);
    if (fl > 0)
    {
        body = rgb(clampf(body.r + 0.40f, 0, 1),
                   clampf(body.g * 0.55f, 0, 1),
                   clampf(body.b * 0.55f, 0, 1));
        leg  = addRGB(leg, 0.25f);
        head = addRGB(head, 0.20f);
    }
    drawShadow(e.x, e.z, sc);
    glPushMatrix();
    glTranslatef(e.x, 0, e.z);
    if (e.state == E_DEAD)
    {
        glRotatef(clampf(e.deathTimer * 4, 0, 90), 0, 0, 1);
        glTranslatef(0, sc * 0.5f, 0);
    }
    glRotatef(-rad2deg(e.angle), 0, 1, 0);
    glScalef(sc, sc, sc);
    drawLegPair(ls, leg);
    setMat(body);
    drawBox(0, 1.35f, 0, 0.58f, 0.80f, 0.42f);
    drawHeadAt(2.08f, 0.32f, head);
    drawEnemyEyes(e);
    glPopMatrix();
    drawEnemyHPBar(e, sc);
}
static void drawBullets() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active) continue;
        Bullet& b = bullets[i];
        if (b.isRocket)
        {
            glDisable(GL_BLEND);
            glEnable(GL_LIGHTING);
            matSet(0.8f, 0.3f, 0.1f);
            glPushMatrix();
            glTranslatef(b.x, b.y, b.z);
            glutSolidSphere(0.15f, 6, 6);
            glPopMatrix();
            glEnable(GL_BLEND);
            glDisable(GL_LIGHTING);
        } else {
            float len = 0.45f;
            float spd = sqrtf(b.vx * b.vx + b.vy * b.vy + b.vz * b.vz) + 0.001f;
            float tx = b.x + b.vx / spd * len;
            float ty = b.y + b.vy / spd * len;
            float tz = b.z + b.vz / spd * len;
            int BS = 20;
            int bx0 = (int)(b.x * BS), by0 = (int)(b.y * BS), bz0 = (int)(b.z * BS);
            int bx1 = (int)(tx * BS),  by1 = (int)(ty * BS),  bz1 = (int)(tz * BS);
            int ddx = abs(bx1 - bx0), ddy = abs(by1 - by0), ddz = abs(bz1 - bz0);
            int ssx = (bx0 < bx1) ? 1 : -1;
            int ssy = (by0 < by1) ? 1 : -1;
            int ssz = (bz0 < bz1) ? 1 : -1;
            int dom = (ddx >= ddy && ddx >= ddz) ? 0 : (ddy >= ddz ? 1 : 2);
            int p1  = (dom == 0) ? ddy : (dom == 1 ? ddx : ddx);
            int p2  = (dom == 0) ? ddz : (dom == 2 ? ddy : ddz);
            int dmx = (dom == 0) ? ddx : (dom == 1 ? ddy : ddz);
            int e1 = 2 * p1 - dmx, e2 = 2 * p2 - dmx;
            int cx = bx0, cy = by0, cz = bz0;
            glLineWidth(2.5f);
            glBegin(GL_LINE_STRIP);
            for (int step = 0; step <= dmx && step < 80; step++)
            {
                float fr = (float)step / dmx;
                glColor4f(b.r, b.g, b.b, 1.0f - fr);
                glVertex3f((float)cx / BS, (float)cy / BS, (float)cz / BS);
                if (dom == 0)
                {
                    cx += ssx;
                    if (e1 > 0) { cy += ssy; e1 -= 2 * ddx; }
                    if (e2 > 0) { cz += ssz; e2 -= 2 * ddx; }
                    e1 += 2 * p1; e2 += 2 * p2;
                } else if (dom == 1)
                {
                    cy += ssy;
                    if (e1 > 0) { cx += ssx; e1 -= 2 * ddy; }
                    if (e2 > 0) { cz += ssz; e2 -= 2 * ddy; }
                    e1 += 2 * p1; e2 += 2 * p2;
                } else {
                    cz += ssz;
                    if (e1 > 0) { cx += ssx; e1 -= 2 * ddz; }
                    if (e2 > 0) { cy += ssy; e2 -= 2 * ddz; }
                    e1 += 2 * p1; e2 += 2 * p2;
                }
            }
            glEnd();
            glLineWidth(1);
        }
    }
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
static void drawParticles() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (!particles[i].active) continue;
        Particle& p = particles[i];
        float af = p.life / p.maxLife;
        glColor4f(p.r, p.g, p.b, af * p.a);
        glPushMatrix();
        glTranslatef(p.x, p.y, p.z);
        glutSolidSphere(p.size * (0.5f + af * 0.5f), 5, 5);
        glPopMatrix();
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
static RGB pickupColor(PickupType type) {
    if (type == PU_HEALTH) return rgb(0.1f, 0.9f, 0.2f);
    if (type == PU_AMMO)   return rgb(1.0f, 0.85f, 0.1f);
    return rgb(0.2f, 0.5f, 1.0f);
}
static void drawPickups() {
    GLfloat zero4[] = { 0, 0, 0, 1 };
    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickups[i].active) continue;
        Pickup& pk = pickups[i];
        pk.spinAngle += 2;
        pk.bobT += 1;
        float wy = 0.6f + 0.2f * sinf(pk.bobT * 0.05f);
        RGB c = pickupColor(pk.type);
        glPushMatrix();
        glTranslatef(pk.x, wy, pk.z);
        glRotatef(pk.spinAngle, 0, 1, 0);
        setMat(c);
        glMaterialfv(GL_FRONT, GL_EMISSION, zero4);
        if (pk.type == PU_HEALTH)
        {
            drawBox(0, 0, 0, 0.20f, 0.60f, 0.20f);
            drawBox(0, 0, 0, 0.60f, 0.20f, 0.20f);
        } else if (pk.type == PU_AMMO)
        {
            drawBox(0, 0, 0, 0.50f, 0.35f, 0.35f);
        } else {
            glutSolidSphere(0.30f, 8, 8);
            drawBox(0, 0, 0, 0.08f, 0.70f, 0.08f);
            drawBox(0, 0, 0, 0.70f, 0.08f, 0.08f);
        }
        glMaterialfv(GL_FRONT, GL_EMISSION, zero4);
        glPopMatrix();
    }
}
static void drawSky() {
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    begin2D();
    glBegin(GL_QUADS);
    glColor3f(0.20f, 0.52f, 0.92f); glVertex2i(0, H); glVertex2i(W, H);
    glColor3f(0.42f, 0.72f, 0.98f); glVertex2i(W, H / 2); glVertex2i(0, H / 2);
    glColor3f(0.82f, 0.92f, 0.98f); glVertex2i(0, 0); glVertex2i(W, 0);
    glEnd();
    end2D();
    glDepthMask(GL_TRUE);
}
static void drawHUD() {
    begin2D();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    char buf[128];
    if (player.damageFlash > 0)
        drawPanel2D(0, 0, W, H, 0.9f, 0.05f, 0.05f, player.damageFlash * 0.45f);
    if (headshotTimer > 0)
    {
        float hf = headshotTimer / 90.0f;
        drawPanel2D(0, 0, W, H, 1, 0.2f, 0, headshotFlash * 0.3f);
        glColor4f(0, 0, 0, hf * 0.9f);
        text2D(W / 2 - 127, H / 2 + 43, "HEADSHOT!", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor4f(1, 0.25f + hf * 0.5f, 0, hf);
        text2D(W / 2 - 130, H / 2 + 46, "HEADSHOT!", GLUT_BITMAP_TIMES_ROMAN_24);
    }
    drawPanel2D(0, H - 54, W, H, 0, 0, 0, 0.72f);
    glColor3f(0.9f, 0.2f, 0.2f);
    text2D(12, H - 24, "SHADOW STRIKE v3.0", GLUT_BITMAP_HELVETICA_18);
    snprintf(buf, sizeof(buf), "SCORE: %d", player.score);
    glColor3f(1, 0.9f, 0.2f);
    text2D(W / 2 - 60, H - 24, buf, GLUT_BITMAP_HELVETICA_18);
    snprintf(buf, sizeof(buf), "WAVE %d  Enemies: %d", waveNum, enemiesAlive);
    glColor3f(0.6f, 0.9f, 1);
    text2D(W - 240, H - 24, buf);
    glColor3f(1, 0.3f, 0.3f);
    text2D(12, H - 46, "LIVES: ");
    for (int l = 0; l < player.lives; l++)
    {
        glColor3f(1, 0.2f, 0.2f);
        text2D(80 + l * 22, H - 46, "*");
    }
    drawPanel2D(0, 0, W, 60, 0, 0, 0, 0.72f);
    float hpF = (float)player.health / player.maxHealth;
    glColor3f(1 - hpF, hpF, 0.05f);
    drawRect2D(12, 36, 12 + (int)(200 * hpF), 50);
    glColor3f(0.8f, 0.8f, 0.8f);
    drawOutline2D(12, 36, 212, 50);
    glColor3f(1, 1, 1);
    text2D(16, 38, "HP", GLUT_BITMAP_HELVETICA_12);
    snprintf(buf, sizeof(buf), "%d/%d", player.health, player.maxHealth);
    glColor3f(0.9f, 0.9f, 0.9f);
    text2D(220, 38, buf, GLUT_BITMAP_HELVETICA_12);
    const WeaponDef& wd = WEAPONS[player.weapon];
    glColor3f(wd.color[0], wd.color[1], wd.color[2]);
    text2D(W - 280, 52, wd.name, GLUT_BITMAP_HELVETICA_18);
    if (player.reloading)
    {
        float rp = 1.0f - (player.reloadTimer / 60.0f);
        snprintf(buf, sizeof(buf), "RELOADING... %d%%", (int)(rp * 100));
        glColor3f(1, 0.8f, 0.2f);
        text2D(W - 280, 32, buf, GLUT_BITMAP_HELVETICA_12);
    } else {
        snprintf(buf, sizeof(buf), "%d / %d", player.clip[player.weapon], player.ammo[player.weapon]);
        glColor3f(0.9f, 0.9f, 0.9f);
        text2D(W - 280, 32, buf, GLUT_BITMAP_HELVETICA_18);
    }
    const char* wn[] = { "[1]PISTOL", "[2]SHOTGUN", "[3]ROCKET" };
    for (int i = 0; i < 3; i++)
    {
        bool sel = (i == player.weapon);
        glColor4f(sel ? 1.0f : 0.5f, sel ? 0.9f : 0.5f, sel ? 0.2f : 0.5f, sel ? 1.0f : 0.6f);
        text2D(W - 440 + i * 120, 12, wn[i], GLUT_BITMAP_HELVETICA_12);
    }
    glColor3f(0.5f, 0.6f, 0.7f);
    text2D(12, 12,
           "WASD:Move  Mouse:Aim  Click:Shoot  R:Reload  1/2/3:Weapon  SPACE:Dodge",
           GLUT_BITMAP_HELVETICA_12);
    int cx = W / 2, cy = H / 2;
    float sp = 5.0f + (player.weapon == SHOTGUN ? 10 : 0)
                    + (player.weapon == ROCKET  ?  4 : 0)
                    + clampf(player.fireCooldown * 0.3f, 0, 12);
    glColor4f(0, 1, 0.15f, 0.95f);
    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex2i(cx - (int)sp - 12, cy); glVertex2i(cx - (int)sp - 3, cy);
    glVertex2i(cx + (int)sp + 3,  cy); glVertex2i(cx + (int)sp + 12, cy);
    glVertex2i(cx, cy - (int)sp - 12); glVertex2i(cx, cy - (int)sp - 3);
    glVertex2i(cx, cy + (int)sp + 3);  glVertex2i(cx, cy + (int)sp + 12);
    glEnd();
    glLineWidth(1);
    glColor3f(1, 1, 1);
    glPointSize(4);
    glBegin(GL_POINTS); glVertex2i(cx, cy); glEnd();
    glPointSize(1);
    glDisable(GL_BLEND);
    end2D();
}
static void drawFloatTexts() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int i = 0; i < MAX_FTX; i++)
    {
        if (ftexts[i].life <= 0) continue;
        glColor4f(ftexts[i].r, ftexts[i].g, ftexts[i].b, ftexts[i].life / 100.0f);
        text3D(ftexts[i].x, ftexts[i].y, ftexts[i].z, ftexts[i].txt);
    }
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
static void drawDIULogo() {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glPushMatrix();
    glTranslatef(0, 31.5f, -9);
    float bA = rad2deg(atan2f(camEyeX, camEyeZ + 9));
    glRotatef(bA, 0, 1, 0);
    float bw = 9.5f, bh = 3.2f;
    glColor4f(0.05f, 0.06f, 0.12f, 0.96f);
    glBegin(GL_QUADS);
    glVertex3f(-bw, -bh, 0); glVertex3f(bw, -bh, 0);
    glVertex3f( bw,  bh, 0); glVertex3f(-bw,  bh, 0);
    glEnd();
    glColor4f(0.92f, 0.92f, 0.90f, 1);
    glLineWidth(3);
    glBegin(GL_LINE_LOOP);
    glVertex3f(-bw, -bh, 0); glVertex3f(bw, -bh, 0);
    glVertex3f( bw,  bh, 0); glVertex3f(-bw,  bh, 0);
    glEnd();
    glLineWidth(1);
    glColor4f(0.97f, 0.82f, 0.08f, 1);
    glBegin(GL_QUADS);
    glVertex3f(-bw,       -bh,   0.02f);
    glVertex3f(-bw + 1.5f, -bh,  0.02f);
    glVertex3f(-bw + 1.5f,  bh,  0.02f);
    glVertex3f(-bw,         bh,  0.02f);
    glEnd();
    glColor4f(0, 0.5f, 0.18f, 0.85f);
    glBegin(GL_QUADS);
    glVertex3f(-bw + 1.5f, bh - 0.55f, 0.02f);
    glVertex3f( bw,        bh - 0.55f, 0.02f);
    glVertex3f( bw,        bh,         0.02f);
    glVertex3f(-bw + 1.5f, bh,         0.02f);
    glEnd();
    glColor4f(1, 1, 1, 1);
    glRasterPos3f(-7.5f, 0.35f, 0.03f);
    const char* t = "Daffodil International University";
    for (const char* s = t; *s; s++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *s);
    glPopMatrix();
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}
static void drawOverlays() {
    begin2D();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float pulse = 0.75f + 0.25f * sinf(T * 0.08f);
    if (!gameStarted)
    {
        drawPanel2D(W / 2 - 320, H / 2 - 130, W / 2 + 320, H / 2 + 130, 0, 0, 0.1f, 0.85f);
        glColor4f(0.9f, 0.15f, 0.15f, pulse);
        text2D(W / 2 - 130, H / 2 + 90, "SHADOW STRIKE v3.0", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(0.7f, 0.8f, 0.7f);
        text2D(W / 2 - 200, H / 2 + 55, "WASD:Move  Mouse:Aim  Click:Shoot  R:Reload", GLUT_BITMAP_HELVETICA_12);
        text2D(W / 2 - 185, H / 2 + 35, "1/2/3:Weapons  SPACE:Dodge Roll", GLUT_BITMAP_HELVETICA_12);
        glColor4f(1, 0.5f, 0, pulse);
        text2D(W / 2 - 185, H / 2 + 10, "AIM FOR THE HEAD = INSTANT KILL + BONUS!", GLUT_BITMAP_HELVETICA_12);
        glColor4f(0.2f, 1, 0.4f, pulse);
        text2D(W / 2 - 130, H / 2 - 40, "Press ENTER to Start!", GLUT_BITMAP_HELVETICA_18);
    } else if (gameOver)
    {
        drawFullScreenTint(0, 0, 0, 0.80f);
        glColor4f(1, 0.15f, 0.15f, pulse);
        text2D(W / 2 - 110, H / 2 + 60, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);
        char buf[64];
        snprintf(buf, sizeof(buf), "FINAL SCORE: %d", player.score);
        glColor3f(1, 0.9f, 0.3f);
        text2D(W / 2 - 100, H / 2 + 20, buf, GLUT_BITMAP_HELVETICA_18);
        glColor3f(0.6f, 0.8f, 1);
        text2D(W / 2 - 110, H / 2 - 40, "Press ENTER to Play Again", GLUT_BITMAP_HELVETICA_18);
    } else if (waveClear)
    {
        drawPanel2D(W / 2 - 240, H / 2 - 60, W / 2 + 240, H / 2 + 70, 0, 0, 0, 0.55f);
        char buf[64];
        snprintf(buf, sizeof(buf), "WAVE %d CLEAR!", waveNum - 1);
        glColor4f(0.3f, 1, 0.4f, pulse);
        text2D(W / 2 - 100, H / 2 + 30, buf, GLUT_BITMAP_TIMES_ROMAN_24);
        glColor4f(0.5f, 0.9f, 1, pulse);
        text2D(W / 2 - 120, H / 2 - 20, "Press ENTER for Next Wave", GLUT_BITMAP_HELVETICA_18);
    }
    glDisable(GL_BLEND);
    end2D();
}
static void spawnEnemy(int type) {
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active)
        {
            float ang = randf(0, 2 * (float)M_PI), dst = randf(30, 60);
            float sc = EDEFS[type].scale;
            float ex = clampf(player.x + cosf(ang) * dst, -ARENA_SIZE + 2, ARENA_SIZE - 2);
            float ez = clampf(player.z + sinf(ang) * dst, -ARENA_SIZE + 2, ARENA_SIZE - 2);
            enemies[i] = {
                ex, ez, 0,
                EDEFS[type].health, EDEFS[type].health,
                90, randf(0, 6.28f), 0,
                randf(0, 2 * (float)M_PI), randf(30, 90), 0, 0,
                ex, sc * EDEFS[type].headH, ez, 0.5f * sc,
                E_PATROL, true, type
            };
            enemiesAlive++;
            return;
        }
    }
}
static void startWave() {
    waveClear = false;
    enemiesAlive = 0;
    int cnt = waveNum * 5 + 3;
    for (int i = 0; i < cnt; i++)
    {
        int t = (waveNum <= 2) ? 0
              : (i % 4 == 0 && waveNum <= 4) ? 1
              : (i % 3 == 0) ? 1
              : (i % 5 == 0) ? 2
              : 0;
        spawnEnemy(t);
    }
    for (int i = 0; i < MAX_PICKUPS; i++) pickups[i].active = false;
    int np = (4 + waveNum < MAX_PICKUPS) ? 4 + waveNum : MAX_PICKUPS;
    for (int i = 0; i < np; i++)
    {
        pickups[i].x = randf(-ARENA_SIZE + 8, ARENA_SIZE - 8);
        pickups[i].z = randf(-ARENA_SIZE + 8, ARENA_SIZE - 8);
        pickups[i].bobT = randf(0, 100);
        pickups[i].spinAngle = randf(0, 360);
        pickups[i].active = true;
        if      (i % 3 == 0) { pickups[i].type = PU_HEALTH; }
        else if (i % 3 == 1) { pickups[i].type = PU_AMMO; }
        else                 { pickups[i].type = PU_WEAPON; pickups[i].weaponType = rand() % 3; }
    }
}
static void resetGame() {
    startBGM();
    player = {};
    player.health = 100; player.maxHealth = 100; player.lives = 3;
    player.ammo[0] = 48; player.ammo[1] = 24; player.ammo[2] = 6;
    player.clip[0] = 12; player.clip[1] =  8; player.clip[2] = 3;
    player.alive = true; player.x = 0; player.z = -25;
    for (int i = 0; i < MAX_ENEMIES;   i++) enemies[i].active   = false;
    for (int i = 0; i < MAX_BULLETS;   i++) bullets[i].active   = false;
    for (int i = 0; i < MAX_PARTICLES; i++) particles[i].active = false;
    memset(ftexts, 0, sizeof(ftexts));
    waveNum = 1; enemiesAlive = 0;
    gameOver = false; waveClear = false;
    headshotTimer = 0; headshotFlash = 0;
    camYaw = 0; camPitch = 12;
    startWave();
}
static bool keyW = false, keyA = false, keyS = false, keyD = false, keyShoot = false;
static bool canReload() {
    return gameStarted && !gameOver && !waveClear && player.alive
        && !player.reloading
        && player.clip[player.weapon] < WEAPONS[player.weapon].clipSize
        && player.ammo[player.weapon] > 0;
}
static void startReload() {
    player.reloading = true;
    player.reloadTimer = 60;
    playReloadSound();
}
static void finishReload() {
    player.reloading = false;
    int need = WEAPONS[player.weapon].clipSize - player.clip[player.weapon];
    int give = (player.ammo[player.weapon] >= need) ? need : player.ammo[player.weapon];
    player.clip[player.weapon] += give;
    player.ammo[player.weapon] -= give;
}
static void removeBullet(Bullet& b, bool sparks, float boomScale = 1.5f) {
    if (sparks) spawnHitSparks(b.x, b.y, b.z);
    if (b.isRocket) {
        spawnExplosion(b.x, b.y, b.z, boomScale);
        playExplosionSound();
    }
    b.active = false;
}
static void damageEnemiesInRadius(float x, float z, float radius, float dmg) {
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active || enemies[i].state == E_DEAD) continue;
        float d = dist2D(x, z, enemies[i].x, enemies[i].z);
        if (d < radius) enemies[i].health -= dmg * (1 - d / radius);
    }
}
static void awardEnemyKill(Enemy& e, bool headshot) {
    if (e.state == E_DEAD) return;
    e.health = 0;
    e.state = E_DEAD;
    e.deathTimer = 0;
    enemiesAlive--;
    int pts = (headshot ? 200 : 100) * (e.type + 1) * waveNum;
    player.score += pts;
    char s[32];
    if (headshot)
    {
        snprintf(s, sizeof(s), "HEADSHOT! +%d", pts);
        addFText(e.x, 3.5f, e.z, s, 1, 0.3f, 0);
        headshotTimer = 90;
        headshotFlash = 1;
    } else {
        snprintf(s, sizeof(s), "+%d", pts);
        addFText(e.x, 2.5f, e.z, s, 1, 0.9f, 0.2f);
    }
}
static void damagePlayer(int dmg) {
    if (player.invincTimer > 0) return;
    player.health -= dmg;
    player.damageFlash = 1;
    playPlayerHitSound();
    player.invincTimer = 60;
    addFText(player.x, 2.5f, player.z, "-HP", 1, 0.2f, 0.2f);
    if (player.health > 0) return;
    player.health = 0;
    player.lives--;
    if (player.lives <= 0)
    {
        player.alive = false;
        gameOver = true;
        playGameOverSound();
        return;
    }
    player.health = 100;
    player.x = 0;
    player.z = -25;
    player.invincTimer = 150;
}
static void applyPickup(Pickup& pk) {
    playPickupSound();
    if (pk.type == PU_HEALTH)
    {
        player.health = (int)clampf((float)(player.health + 40), 0, (float)player.maxHealth);
        addFText(pk.x, 1.5f, pk.z, "+40 HP", 0.2f, 1, 0.3f);
    } else if (pk.type == PU_AMMO)
    {
        for (int w = 0; w < 3; w++) player.ammo[w] += WEAPONS[w].clipSize * 2;
        addFText(pk.x, 1.5f, pk.z, "AMMO +", 1, 0.9f, 0.2f);
    } else {
        player.weapon = pk.weaponType;
        player.ammo[player.weapon] += WEAPONS[player.weapon].clipSize * 3;
        char buf[32];
        snprintf(buf, sizeof(buf), "GOT %s!", WEAPONS[player.weapon].name);
        addFText(pk.x, 1.5f, pk.z, buf, 0.3f, 0.6f, 1);
    }
    pk.active = false;
    player.score += 50;
}
static void shoot() {
    if (!player.alive || player.reloading || player.fireCooldown > 0) return;
    if (player.clip[player.weapon] <= 0)
    {
        startReload();
        return;
    }
    const WeaponDef& wd = WEAPONS[player.weapon];
    float mx = player.x + aimDirX * 0.6f;
    float mz = player.z + aimDirZ * 0.6f;
    player.clip[player.weapon]--;
    player.fireCooldown = wd.fireRate;
    player.muzzleFlash = 1.0f;
    playWeaponSound(player.weapon);
    for (int p = 0; p < wd.pelletsPerShot; p++)
    {
        float sx = aimDirX + randf(-wd.spread, wd.spread);
        float sy = aimDirY + randf(-wd.spread * 0.3f, wd.spread * 0.3f);
        float sz = aimDirZ + randf(-wd.spread, wd.spread);
        float mg = sqrtf(sx * sx + sy * sy + sz * sz);
        sx /= mg; sy /= mg; sz /= mg;
        for (int i = 0; i < MAX_BULLETS; i++)
        {
            if (bullets[i].active) continue;
            bullets[i] = {
                mx, camEyeH, mz,
                sx * wd.bulletSpeed, sy * wd.bulletSpeed, sz * wd.bulletSpeed,
                (player.weapon == ROCKET) ? 120.0f : 50.0f,
                wd.color[0], wd.color[1], wd.color[2],
                true, (player.weapon == ROCKET)
            };
            break;
        }
    }
}
static void updateEnemyHead(Enemy& e) {
    if (!e.active) return;
    float sc = EDEFS[e.type].scale;
    e.headX = e.x;
    e.headY = sc * EDEFS[e.type].headH;
    e.headZ = e.z;
    e.headRadius = 0.5f * sc;
}
static void updateGame() {
    T += 1.0f;
    if (!player.alive || !gameStarted || gameOver || waveClear) return;
    float yR = deg2rad(camYaw), pR = deg2rad(camPitch);
    aimDirX =  sinf(yR) * cosf(pR);
    aimDirY = -sinf(pR);
    aimDirZ =  cosf(yR) * cosf(pR);
    float rX = cosf(yR), rZ = -sinf(yR);
    camEyeX = player.x - aimDirX * camDist + rX * camRightOfs;
    camEyeY = player.y + camEyeH + camDist * sinf(pR) * 0.5f + 0.8f;
    camEyeZ = player.z - aimDirZ * camDist + rZ * camRightOfs;
    camTgtX = player.x + aimDirX * 60;
    camTgtY = player.y + camEyeH + aimDirY * 60;
    camTgtZ = player.z + aimDirZ * 60;
    float fwX = sinf(yR), fwZ = cosf(yR);
    float mvX = 0, mvZ = 0, mspd = 0.16f + (player.dodgeTimer > 0 ? 0.26f : 0);
    if (keyW) { mvX += fwX; mvZ += fwZ; }
    if (keyS) { mvX -= fwX; mvZ -= fwZ; }
    if (keyA) { mvX += rX;  mvZ += rZ;  }
    if (keyD) { mvX -= rX;  mvZ -= rZ;  }
    float ml = sqrtf(mvX * mvX + mvZ * mvZ);
    if (ml > 0.001f) { mvX /= ml; mvZ /= ml; }
    float nx = clampf(player.x + mvX * mspd, -ARENA_SIZE + 0.8f, ARENA_SIZE - 0.8f);
    float nz = clampf(player.z + mvZ * mspd, -ARENA_SIZE + 0.8f, ARENA_SIZE - 0.8f);
    moveEntity(player.x, player.z, nx, nz);
    player.angle = yR;
    if (ml > 0.001f) player.walkCycle += 0.16f;
    if (player.dodgeTimer  > 0) player.dodgeTimer--;
    if (player.fireCooldown > 0) player.fireCooldown--;
    if (player.muzzleFlash  > 0) player.muzzleFlash  = clampf(player.muzzleFlash  - 0.15f, 0, 1);
    if (player.damageFlash  > 0) player.damageFlash  = clampf(player.damageFlash  - 0.025f, 0, 1);
    if (player.invincTimer  > 0) player.invincTimer--;
    if (headshotTimer       > 0) headshotTimer--;
    if (headshotFlash       > 0) headshotFlash = clampf(headshotFlash - 0.04f, 0, 1);
    if (player.reloading && --player.reloadTimer <= 0) finishReload();
    if (keyShoot) shoot();
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemies[i].active) updateEnemyHead(enemies[i]);
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active) continue;
        Bullet& b = bullets[i];
        b.x += b.vx; b.y += b.vy; b.z += b.vz;
        if (b.isRocket) b.vy -= 0.012f;
        b.life--;
        if (b.life <= 0 || b.y < 0
         || fabsf(b.x) > ARENA_SIZE + 3 || fabsf(b.z) > ARENA_SIZE + 3)
        {
            removeBullet(b, false, 1.5f);
            continue;
        }
        for (int bi = 0; bi < NUM_BOXES; bi++)
        {
            if (boxContains(coverBoxes[bi], b.x, b.z, 0) && b.y < coverBoxes[bi].h)
            {
                removeBullet(b, true, 1.5f);
                break;
            }
        }
        if (!b.active) continue;
        if (inAnyBuilding(b.x, b.z, 0.05f) && b.y < 20)
        {
            removeBullet(b, true, 1.5f);
            continue;
        }
        for (int e = 0; e < MAX_ENEMIES; e++)
        {
            if (!enemies[e].active || enemies[e].state == E_DEAD) continue;
            float sc = EDEFS[enemies[e].type].scale;
            float dH = dist3D(b.x, b.y, b.z,
                enemies[e].headX, enemies[e].headY, enemies[e].headZ);
            if (dH < enemies[e].headRadius)
            {
                spawnBlood(b.x, b.y, b.z, true);
                spawnHitSparks(b.x, b.y, b.z);
                enemies[e].flashTimer = 8;
                awardEnemyKill(enemies[e], true);
                b.active = false;
                break;
            }
            float dE = dist2D(b.x, b.z, enemies[e].x, enemies[e].z);
            if (dE < 0.75f * sc && b.y < 3 * sc && b.y > 0.05f)
            {
                float dmg = WEAPONS[player.weapon].damage;
                if (b.isRocket)
                {
                    damageEnemiesInRadius(b.x, b.z, 5, dmg);
                    spawnExplosion(b.x, b.y, b.z, 1.8f);
                } else {
                    enemies[e].health -= dmg;
                    spawnBlood(b.x, b.y, b.z, false);
                    spawnHitSparks(b.x, b.y, b.z);
                }
                enemies[e].flashTimer = 8;
                enemies[e].state = E_CHASE;
                if (enemies[e].health <= 0) awardEnemyKill(enemies[e], false);
                b.active = false;
                break;
            }
        }
    }
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if (!enemies[i].active) continue;
        Enemy& e = enemies[i];
        if (e.flashTimer > 0) e.flashTimer--;
        if (e.state == E_DEAD)
        {
            e.deathTimer += 0.016f;
            if (e.deathTimer > 3.5f) e.active = false;
            continue;
        }
        float dP = dist2D(e.x, e.z, player.x, player.z);
        const EnemyDef& ed = EDEFS[e.type];
        if (dP < 3.5f && e.state != E_ATTACK) { e.state = E_ATTACK; e.attackCooldown = 80; }
        else if (dP < 30 && e.state == E_PATROL) e.state = E_CHASE;
        if (dP > 3.5f && e.state == E_ATTACK)    e.state = E_CHASE;
        if (dP > 35   && e.alertTimer > 120)      e.state = E_PATROL;
        e.alertTimer = (e.state == E_PATROL) ? e.alertTimer + 1 : 0;
        e.walkCycle += ed.speed * 3;
        if (e.state == E_PATROL)
        {
            e.patrolTimer--;
            if (e.patrolTimer < 0)
            {
                e.patrolTimer  = randf(40, 100);
                e.patrolAngle  = randf(0, 2 * (float)M_PI);
            }
            float tx = clampf(e.x + cosf(e.patrolAngle) * ed.speed * 0.4f,
                -ARENA_SIZE + 1, ARENA_SIZE - 1);
            float tz = clampf(e.z + sinf(e.patrolAngle) * ed.speed * 0.4f,
                -ARENA_SIZE + 1, ARENA_SIZE - 1);
            moveEntity(e.x, e.z, tx, tz);
            e.angle = atan2f(cosf(e.patrolAngle), sinf(e.patrolAngle));
        } else if (e.state == E_CHASE)
        {
            float dx = player.x - e.x, dz = player.z - e.z;
            float dl = sqrtf(dx * dx + dz * dz) + 0.001f;
            dx /= dl; dz /= dl;
            float nx2 = clampf(e.x + dx * ed.speed, -ARENA_SIZE + 1, ARENA_SIZE - 1);
            float nz2 = clampf(e.z + dz * ed.speed, -ARENA_SIZE + 1, ARENA_SIZE - 1);
            moveEntity(e.x, e.z, nx2, nz2);
            e.angle = atan2f(dx, dz);
        } else if (e.state == E_ATTACK)
        {
            e.angle = atan2f(player.x - e.x, player.z - e.z);
            e.attackCooldown--;
            if (e.attackCooldown <= 0)
            {
                e.attackCooldown = 90 + (2 - e.type) * 25;
                damagePlayer((int)ed.damage);
            }
        }
        updateEnemyHead(e);
    }
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (!particles[i].active) continue;
        Particle& p = particles[i];
        p.x += p.vx * 0.016f;
        p.y += p.vy * 0.016f;
        p.z += p.vz * 0.016f;
        p.vy -= 12.0f * 0.016f;
        p.vx *= 0.97f;
        p.vz *= 0.97f;
        p.life -= 0.016f;
        if (p.life <= 0 || p.y < 0) p.active = false;
    }
    for (int i = 0; i < MAX_FTX; i++)
    {
        if (ftexts[i].life > 0) { ftexts[i].y += 0.022f; ftexts[i].life--; }
    }
    for (int i = 0; i < MAX_PICKUPS; i++)
    {
        if (!pickups[i].active) continue;
        if (dist2D(player.x, player.z, pickups[i].x, pickups[i].z) < 1.5f)
            applyPickup(pickups[i]);
    }
    if (enemiesAlive <= 0 && !waveClear)
    {
        waveClear = true;
        waveNum++;
        player.score += waveNum * 250;
        playWaveClearSound();
    }
}
static void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(60, (float)W / H, 0.1f, 600);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    gluLookAt(camEyeX, camEyeY, camEyeZ, camTgtX, camTgtY, camTgtZ, 0, 1, 0);
    GLfloat zero4[] = { 0, 0, 0, 1 };
    GLfloat lp[]  = { 60, 100, -80, 1 };
    GLfloat ld[]  = { 1, 0.97f, 0.9f, 1 };
    GLfloat la[]  = { 0.35f, 0.38f, 0.42f, 1 };
    GLfloat ls[]  = { 0.8f, 0.8f, 0.8f, 1 };
    glLightfv(GL_LIGHT0, GL_POSITION, lp);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  ld);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  la);
    glLightfv(GL_LIGHT0, GL_SPECULAR, ls);
    GLfloat l1p[] = { -40, 50, 60, 1 };
    GLfloat l1d[] = { 0.22f, 0.28f, 0.38f, 1 };
    glLightfv(GL_LIGHT1, GL_POSITION, l1p);
    glLightfv(GL_LIGHT1, GL_DIFFUSE,  l1d);
    glLightfv(GL_LIGHT1, GL_AMBIENT,  zero4);
    glEnable(GL_LIGHT1);
    drawSky();
    drawArena();
    drawPickups();
    drawPlayer();
    for (int i = 0; i < MAX_ENEMIES; i++)
        if (enemies[i].active) drawEnemy(enemies[i]);
    drawBullets();
    drawParticles();
    drawFloatTexts();
    // drawDIULogo();
    drawHUD();
    if (!gameStarted || gameOver || waveClear) drawOverlays();
    glutSwapBuffers();
}
static void reshape(int w, int h) {
    W = w; H = h ? h : 1;
    glViewport(0, 0, W, H);
}
static void timerCB(int) {
    updateGame();
    if (!gameStarted) T += 1;
    glutPostRedisplay();
    glutTimerFunc(16, timerCB, 0);
}
static void keyDown(unsigned char k, int, int) {
    switch (k)
    {
    case 27:  stopBGM(); exit(0); break;
    case 'w': case 'W': keyW = true;  break;
    case 'a': case 'A': keyA = true;  break;
    case 's': case 'S': keyS = true;  break;
    case 'd': case 'D': keyD = true;  break;
    case '1': player.weapon = PISTOL;  break;
    case '2': player.weapon = SHOTGUN; break;
    case '3': player.weapon = ROCKET;  break;
    case 'r': case 'R':
        if (canReload()) startReload();
        break;
    case ' ':
        if (player.alive && player.dodgeTimer <= 0)
        {
            player.dodgeTimer  = 25;
            player.invincTimer = 20;
        }
        break;
    case '\r': case '\n':
        if (!gameStarted)      { gameStarted = true; resetGame(); }
        else if (gameOver)     { resetGame(); }
        else if (waveClear)    { startWave(); waveClear = false; }
        break;
    }
}
static void keyUp(unsigned char k, int, int) {
    switch (k)
    {
    case 'w': case 'W': keyW = false; break;
    case 'a': case 'A': keyA = false; break;
    case 's': case 'S': keyS = false; break;
    case 'd': case 'D': keyD = false; break;
    }
}
static void mouseButton(int btn, int state, int, int) {
    if (btn == GLUT_LEFT_BUTTON)
    {
        keyShoot = (state == GLUT_DOWN);
        if (state == GLUT_DOWN && gameStarted && !gameOver && !waveClear) shoot();
    }
    if (btn == 3) player.weapon = (player.weapon + 1) % 3;
    if (btn == 4) player.weapon = (player.weapon + 2) % 3;
}
static void mouseMove(int x, int y) {
    if (!gameStarted) { mouseLastX = x; mouseLastY = y; return; }
    int dx = x - mouseLastX, dy = y - mouseLastY;
    camYaw   += dx * 0.20f;
    camPitch  = clampf(camPitch - dy * 0.18f, -35, 55);
    mouseLastX = x; mouseLastY = y;
    if (x < 120 || x > W - 120 || y < 120 || y > H - 120)
    {
        glutWarpPointer(W / 2, H / 2);
        mouseLastX = W / 2;
        mouseLastY = H / 2;
    }
}
static void initGL() {
    glClearColor(0.42f, 0.72f, 0.95f, 1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    GLfloat ga[] = { 0.28f, 0.30f, 0.36f, 1 };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ga);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
}
int main(int argc, char** argv) {
    srand((unsigned)time(NULL));
    memset(bullets,   0, sizeof(bullets));
    memset(particles, 0, sizeof(particles));
    memset(enemies,   0, sizeof(enemies));
    memset(pickups,   0, sizeof(pickups));
    memset(ftexts,    0, sizeof(ftexts));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(W, H);
    glutInitWindowPosition(60, 40);
    glutCreateWindow("Shadow Strike v3.0 -- DIU Campus | Headshot System");
    initGL();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutMouseFunc(mouseButton);
    glutPassiveMotionFunc(mouseMove);
    glutMotionFunc(mouseMove);
    glutTimerFunc(16, timerCB, 0);
    glutMainLoop();
    return 0;
}
