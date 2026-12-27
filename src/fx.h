// fx.h - stage 1's lighting engine: materials, lamps, shadows, reflections, bloom
//
// The game paints a room flat, as it always did (that is each pixel's own
// colour). This lights it:
//   when a room is entered (fxBakeRoom)
//     - a height for every pixel (the wall's panels, ribs, rivets, tiles; the
//       equipment's rounded edges), so each has a direction it faces
//     - the lamps' light, with soft shadows thrown by the platforms
//     - the shade round and behind things, haze in the lamps' beams
//   every frame
//     - lights that move or flicker, falling on those same surfaces
//     - his own shading and his shadow on the wall
//     - the wet floor's reflections, bloom, the picture's darker corners
// The work is split in bands between a few threads (the PS5 has 8 cores).
#ifndef FX_H
#define FX_H
#include "gfx.h"

// What each pixel is (gfx.cpp writes gfxTagVal into gfxTag as shapes are drawn)
enum : uint8_t { TAG_WALL = 0, TAG_THING = 1, TAG_SHAFT = 2, TAG_PLAT = 3, TAG_PIT = 4, TAG_SIDE = 5, TAG_LAMP = 6, TAG_FLOOR = 7,
                 TAG_METAL = 8, TAG_BAY = 9 };
extern uint8_t fxTag[FB_W * FB_H];
extern int16_t fxHeight[FB_W * FB_H];       // the back wall's height (1/16 pixel)
extern uint8_t fxGloss[FB_W * FB_H];        // how shiny (0..255)
extern uint8_t fxNoise[512 * 512];          // clouds, repeating every 512
static inline int fxN(int x, int y) { return fxNoise[((y & 511) << 9) | (x & 511)]; }

extern bool fxOn;            // settings: GRAPHICS ENHANCED (off: CLASSIC, as before)
extern int fxLevel;          // 3 everything, 2 no bloom or fan beams, 1 just the lit rooms: steps down by itself if the picture can't keep up

struct FxLamp { float x, y, z, r, cr, cg, cb; bool down; };          // units; z: out from the wall; down: shines downwards only
struct FxRect { float x0, y0, x1, y1; };                             // what throws shadows
struct FxLight { float x, y, z, r, cr, cg, cb; };                    // one that moves or flickers (this frame)

void fxInit();
void fxBands(int n, void (*fn)(void *ctx, int band), void *ctx);     // run fn for each band, on every core
void fxBakeRoom(uint32_t *pic, const FxLamp *lamps, int nLamps, const FxRect *rects, int nRects, float ar, float ag, float ab, bool again = false);   // (again: the same picture, other lamps)
void fxLightRoom(const FxLight *l, int n);                           // over the room's picture in g_frame
void fxFanRays(float cx, float cy, float r, float reach, float spin, int blades, float k);   // light through a turning fan
void fxLightAt(float x, float y, float *e, float *d);                // the lamps' light there (e: rgb), and where from (d: x, y)

// Him: fxAgentShadow, then he is drawn, then fxAgentShade
uint8_t *fxMask();                                                   // his outline is drawn in here (gfxTag, gfxMaskOnly)
void fxAgentBox(float x, float feet, float half = 133, float up = 213, float down = 40);                                // (clears it round him)
void fxAgentShadow(float dx, float dy, float a);
void fxAgentShade(const float *e, const float *d, const FxLight *l, int n, bool mirror, bool lampOnHim = true);

// The lift shafts (they scroll: lit afresh each frame). wall: the steel walls' lights; bay: the catwalks' and the car's
void fxLightShaft(const FxLight *wall, int nWall, const FxLight *bay, int nBay, int y1, int scroll, float blur = 0);
void fxShaftLightAt(float x, float y, float *e, float *d);
void fxMirrorStrip(int y0, int y1, int x0, int x1, float squash, float a, uint8_t tag, float t, bool puddles = true);   // a polished edge or wet floor (pixels)
void fxPost(int y0, int y1, int x0 = 0, int x1 = FB_W);                                         // bloom, darker corners (pixel rows)
extern int fxBloomFrom;                                              // how bright before it glows (0..1020)
void fxLitPatch(int x0, int y0, int x1, int y1, float ar, float ag, float ab);   // light what was just drawn there (marked in fxMask, units)
// Fire and smoke: soft things, gathered in a small picture (4 pixels a cell), then laid over the big one with
// a churning grain. All in pixels. Draw from the back: smoke hides what is behind it, fire too
void fxPuffsClear();
void fxPuffGlow(float x, float y, float r, float cr, float cg, float cb, float a);         // light (colours 0..255)
void fxPuffSmoke(float x, float y, float r, float cr, float cg, float cb, float a);        // a billow
void fxPuffJet(float x, float y, float ux, float uy, float len, float w0, float w1, float t, float heat);   // a flame, from (x, y) along (ux, uy)
void fxPuffsDraw(int x0, int y0, int x1, int y1, float t, float grain = 1);
void fxMix(const uint32_t *a, const uint32_t *b, float k, int x0, int y0, int x1, int y1);   // g_frame = a..b
void fxMixRound(const uint32_t *a, const uint32_t *b, float cx, float cy, float rad, float edge, float bright, int x0, int y0, int x1, int y1);   // b within rad of (cx, cy), a outside (lit by bright)
void fxDarken(float k, float warm);
void fxStain(const uint8_t *m, int x0, int y0, int w, int h, float r, float g, float b);
void fxCopy(uint32_t *to, const uint32_t *from);                       // a whole picture
void fxPace(float dt);                                               // (keeps an eye on the frame rate)
#endif
