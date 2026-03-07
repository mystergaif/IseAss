#include <dlfcn.h>
#include <SDL2/SDL.h>
#include <GL/gl.h>
#include <cmath>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ═══════════════════════════════════════════════════════════════════════════
//  AssaultCube 1.3.0.2 x86_64 — Linux Fixed Addresses
// ═══════════════════════════════════════════════════════════════════════════
#define ADDR_LOCAL_PLAYER   0x5A3518LL
#define ADDR_PLAYER_VEC     0x5A3520LL
#define ADDR_MVP_MATRIX     0x5B4FCCLL

// ═══════════════════════════════════════════════════════════════════════════
//  Offsets for playerent (64-bit)
// ═══════════════════════════════════════════════════════════════════════════
#define OFF_POS_X    0x08
#define OFF_POS_Y    0x0C
#define OFF_POS_Z    0x10
#define OFF_YAW      0x38     // float
#define OFF_PITCH    0x3C     // float
#define OFF_NAME     0x219    // char[260]
#define OFF_HEALTH   0x100    // int
#define OFF_TEAM     0x320    // int (0=CLA, 1=RVSF)
#define OFF_STATE    0x6D     // uchar (0=ALIVE)

// Bounds for boxes
#define EYE_HEIGHT   4.5f
#define BOX_TOP      (EYE_HEIGHT + 0.7f)

// ═══════════════════════════════════════════════════════════════════════════
//  Types and Globals
// ═══════════════════════════════════════════════════════════════════════════
struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };

static bool g_espEnabled = true;

// ═══════════════════════════════════════════════════════════════════════════
//  World To Screen
// ═══════════════════════════════════════════════════════════════════════════
static bool WorldToScreen(const Vec3& world, Vec2& screen, const float* m, int w, int h) {
    // Column-major MVP indexing
    float cX = world.x * m[0] + world.y * m[4] + world.z * m[8]  + m[12];
    float cY = world.x * m[1] + world.y * m[5] + world.z * m[9]  + m[13];
    // cZ = world.x * m[2] + world.y * m[6] + world.z * m[10] + m[14];
    float cW = world.x * m[3] + world.y * m[7] + world.z * m[11] + m[15];

    if (cW < 0.1f) return false;

    float ndcX = cX / cW;
    float ndcY = cY / cW;

    screen.x = (w * 0.5f) * (1.f + ndcX);
    screen.y = (h * 0.5f) * (1.f - ndcY);
    return true;
}

// ═══════════════════════════════════════════════════════════════════════════
//  Drawing logic
// ═══════════════════════════════════════════════════════════════════════════
static void drawBox(float x, float y, float w, float h, float r, float g, float b, float lw = 2.0f) {
    glLineWidth(lw);
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x,     y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x,     y + h);
    glEnd();

    // Outline
    glLineWidth(1.0f);
    glColor3f(0.0f, 0.0f, 0.0f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x - 1, y - 1);
        glVertex2f(x + w + 1, y - 1);
        glVertex2f(x + w + 1, y + h + 1);
        glVertex2f(x - 1, y + h + 1);
    glEnd();
}

static void renderESP() {
    static bool firstRun = true;
    if (firstRun) {
        fprintf(stderr, "[CHEAT] renderESP started\n");
        firstRun = false;
    }

    if (!g_espEnabled) return;

    uintptr_t* localPtrPtr = (uintptr_t*)ADDR_LOCAL_PLAYER;
    if (!localPtrPtr || !*localPtrPtr) return;
    uintptr_t localPlayer = *localPtrPtr;

    float* mvp = (float*)ADDR_MVP_MATRIX;
    if (!mvp) return;

    // Get viewport
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    int W = viewport[2];
    int H = viewport[3];
    if (W <= 0 || H <= 0) return;

    // Player list
    struct ACVector {
        uintptr_t* buf;
        int alen;
        int ulen;
    };
    ACVector* players = (ACVector*)ADDR_PLAYER_VEC;
    if (!players || !players->buf) return;

    static int lastCount = -1;
    if (players->ulen != lastCount) {
        fprintf(stderr, "[CHEAT] Player count changed: %d (buf: %p)\n", players->ulen, (void*)players->buf);
        lastCount = players->ulen;
    }

    if (players->ulen == 0) return;

    static int frame = 0;
    bool debug = (frame++ % 500 == 0);

    if (debug) {
        fprintf(stderr, "[CHEAT] MVP: %.2f %.2f %.2f %.2f | %.2f %.2f %.2f %.2f\n", 
            mvp[0], mvp[4], mvp[8], mvp[12], mvp[1], mvp[5], mvp[9], mvp[13]);
    }

    int myTeam = *(int*)(localPlayer + OFF_TEAM);
    int drawn = 0;

    for (int i = 0; i < players->ulen; i++) {
        uintptr_t p = players->buf[i];
        if (!p || p == localPlayer) continue;

        int health = *(int*)(p + OFF_HEALTH);
        unsigned char state = *(unsigned char*)(p + OFF_STATE);
        
        // AC: 0=ALIVE, 1=DEAD, 2=SPAWN, 5=SPECTATE
        // Draw alive players
        if (health <= 0 || health > 1000) continue;
        if (state != 0 && state != 2) continue; 

        // Origin is eye pos
        Vec3 eyePos = *(Vec3*)(p + OFF_POS_X);
        
        // Calculate feet and head relative to eye position
        Vec3 footPos = { eyePos.x, eyePos.y, eyePos.z - EYE_HEIGHT };
        Vec3 headPos = { eyePos.x, eyePos.y, eyePos.z + 0.7f };

        Vec2 screenFoot, screenHead;
        if (WorldToScreen(footPos, screenFoot, mvp, W, H) && WorldToScreen(headPos, screenHead, mvp, W, H)) {
            float h = screenFoot.y - screenHead.y;
            float w = h * 0.45f;
            float x = screenHead.x - w * 0.5f;
            float y = screenHead.y;

            if (debug && drawn == 0) {
                fprintf(stderr, "[CHEAT] Player 0 eye at %.1f, %.1f, %.1f | Life: %d, State: %d\n", 
                    eyePos.x, eyePos.y, eyePos.z, health, (int)state);
            }

            int team = *(int*)(p + OFF_TEAM);
            if (team == myTeam) {
                drawBox(x, y, w, h, 0.2f, 0.5f, 1.0f); // Blue
            } else {
                drawBox(x, y, w, h, 1.0f, 0.1f, 0.1f); // Red
            }
            drawn++;
        } else if (debug) {
            // W2S failed (behind)
        }
    }
    
    if (debug) {
        fprintf(stderr, "[CHEAT] Drawn boxes: %d / %d\n", drawn, players->ulen);
    }
}

// ═══════════════════════════════════════════════════════════════════════════
//  Hooking
// ═══════════════════════════════════════════════════════════════════════════
typedef void (*SDL_GL_SwapWindow_t)(SDL_Window*);
static SDL_GL_SwapWindow_t original_SDL_GL_SwapWindow = nullptr;

extern "C" void SDL_GL_SwapWindow(SDL_Window* window) {
    if (!original_SDL_GL_SwapWindow) {
        fprintf(stderr, "[CHEAT] SDL_GL_SwapWindow hooked!\n");
        original_SDL_GL_SwapWindow = (SDL_GL_SwapWindow_t)dlsym(RTLD_NEXT, "SDL_GL_SwapWindow");
    }

    // Save matrices and setup 2D ortho
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    glOrtho(0, viewport[2], viewport[3], 0, -1, 1);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    renderESP();

    // Restore
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();

    original_SDL_GL_SwapWindow(window);
}

typedef int (*SDL_PollEvent_t)(SDL_Event*);
static SDL_PollEvent_t original_SDL_PollEvent = nullptr;

extern "C" int SDL_PollEvent(SDL_Event* event) {
    if (!original_SDL_PollEvent) {
        original_SDL_PollEvent = (SDL_PollEvent_t)dlsym(RTLD_NEXT, "SDL_PollEvent");
    }

    int result = original_SDL_PollEvent(event);
    if (result && event->type == SDL_KEYDOWN) {
        if (event->key.keysym.sym == SDLK_INSERT) {
            g_espEnabled = !g_espEnabled;
        }
    }
    return result;
}
