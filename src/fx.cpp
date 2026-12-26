// fx.cpp - stage 1's lighting engine (see fx.h)
#include "fx.h"
#include <atomic>
#include <pthread.h>
#include <string.h>
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("O3")
#endif

uint8_t fxTag[FB_W * FB_H];
int16_t fxHeight[FB_W * FB_H];
uint8_t fxGloss[FB_W * FB_H];
uint8_t fxNoise[512 * 512];
bool fxOn = true;
int fxLevel = 3;
int fxBloomFrom = 850;

static uint32_t albedo[FB_W * FB_H];         // the room as painted, before the lamps
static int8_t nrm[FB_W * FB_H * 2];          // which way each pixel faces (x, y)
static uint8_t agMask[FB_W * FB_H];

// A plain square root the compiler can do 8 at a time
#if defined(__clang__)
#define FSQRT(v) __builtin_elementwise_sqrt((float)(v))
#else
#define FSQRT(v) sqrtf(v)
#endif
static inline float f01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static inline int i255(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

// ============================================================ the threads
// A job is n bands. The caller works through them too, and only waits for bands
// another thread has already started: if the threads never run, it does it all.
#ifndef FX_THREADS
#define FX_THREADS 5
#endif
static void (*jobFn)(void *, int);
static void *jobCtx;
static std::atomic<uint64_t> jobState{ 0 };   // generation << 40 | bands << 20 | next band
static std::atomic<int> jobDone{ 0 };
static pthread_mutex_t jobMx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t jobCv = PTHREAD_COND_INITIALIZER;
static int threadsUp = 0;

static bool takeBand() {
  uint64_t s = jobState.load(std::memory_order_acquire);
  for (;;) {
    int next = (int)(s & 0xfffff), n = (int)((s >> 20) & 0xfffff);
    if (next >= n) return false;
    void (*fn)(void *, int) = jobFn;
    void *ctx = jobCtx;
    if (jobState.compare_exchange_weak(s, s + 1, std::memory_order_acq_rel, std::memory_order_acquire)) {
      fn(ctx, next);
      jobDone.fetch_add(1, std::memory_order_release);
      return true;
    }
  }
}
static void *fxThread(void *) {
  uint64_t seen = 0;
  for (;;) {
    pthread_mutex_lock(&jobMx);
    while ((jobState.load(std::memory_order_acquire) >> 40) == seen) pthread_cond_wait(&jobCv, &jobMx);
    seen = jobState.load(std::memory_order_acquire) >> 40;
    pthread_mutex_unlock(&jobMx);
    while (takeBand()) {}
  }
  return nullptr;
}
void fxBands(int n, void (*fn)(void *, int), void *ctx) {
  if (n <= 0) return;
  jobFn = fn;
  jobCtx = ctx;
  jobDone.store(0, std::memory_order_relaxed);
  uint64_t gen = (jobState.load(std::memory_order_relaxed) >> 40) + 1;
  if (threadsUp && n > 1) {
    pthread_mutex_lock(&jobMx);
    jobState.store(gen << 40 | (uint64_t)n << 20, std::memory_order_release);
    pthread_cond_broadcast(&jobCv);
    pthread_mutex_unlock(&jobMx);
  } else jobState.store(gen << 40 | (uint64_t)n << 20, std::memory_order_release);
  while (takeBand()) {}
  while (jobDone.load(std::memory_order_acquire) < n) {
#if defined(__x86_64__)
    __builtin_ia32_pause();
#endif
  }
}
template <typename F> static void bands(int n, F f) {
  fxBands(n, [](void *c, int b) { (*(F *)c)(b); }, &f);
}
// rows y0..y1-1, in strips of 24
template <typename F> static void rows(int y0, int y1, F f) {
  const int S = 24;
  if (y1 <= y0) return;
  bands((y1 - y0 + S - 1) / S, [&](int b) {
    int a = y0 + b * S, e = a + S < y1 ? a + S : y1;
    for (int y = a; y < e; y++) f(y);
  });
}

void fxInit() {
  static bool done = false;
  if (done) return;
  done = true;
  // clouds: four sizes of smoothed random dots, all repeating every 512
  static float acc[512 * 512];
  uint32_t s = 12345;
  float amp = 0.5f;
  for (int cell = 64; cell >= 4; cell /= 2, amp *= 0.55f) {
    int n = 512 / cell;
    static float g[128 * 128];
    for (int i = 0; i < n * n; i++) { s = s * 1664525u + 1013904223u; g[i] = ((s >> 8) & 0xffff) / 65535.0f; }
    for (int y = 0; y < 512; y++)
      for (int x = 0; x < 512; x++) {
        int cx = x / cell, cy = y / cell, nx = (cx + 1) % n, ny = (cy + 1) % n;
        float fx = (x % cell) / (float)cell, fy = (y % cell) / (float)cell;
        fx = fx * fx * (3 - 2 * fx);
        fy = fy * fy * (3 - 2 * fy);
        float a = g[cy * n + cx] * (1 - fx) + g[cy * n + nx] * fx, b = g[ny * n + cx] * (1 - fx) + g[ny * n + nx] * fx;
        acc[y * 512 + x] += (a * (1 - fy) + b * fy - 0.5f) * amp;
      }
  }
  for (int i = 0; i < 512 * 512; i++) {
    s = s * 1664525u + 1013904223u;
    fxNoise[i] = (uint8_t)i255((int)(128 + acc[i] * 330 + ((s >> 20) & 7) - 3.5f));
  }
  pthread_attr_t at;
  pthread_attr_init(&at);
  pthread_attr_setstacksize(&at, 256 * 1024);
  for (int k = 0; k < FX_THREADS; k++) {
    pthread_t th;
    if (pthread_create(&th, &at, fxThread, nullptr) == 0) { pthread_detach(th); threadsUp++; }
  }
  pthread_attr_destroy(&at);
}

// ============================================================ the lamps' light: a small map, 8 pixels a cell
#define LW 241
#define LH 136
enum { M_R, M_G, M_B, M_DX, M_DY, M_FR, M_FG, M_FB, M_N };   // the light, where it comes from, the haze lit by it
static float lmap[M_N][LH][LW];

// Is the way from (x, y) to (lx, ly) blocked by r? (r is skipped if the point is in it)
static inline bool blocked(float x, float y, float lx, float ly, const FxRect &r) {
  if (x >= r.x0 && x <= r.x1 && y >= r.y0 - 2 && y <= r.y1) return false;
  float t0 = 0, t1 = 1, d = lx - x;
  if (fabsf(d) < 1e-4f) { if (x < r.x0 || x > r.x1) return false; }
  else {
    float a = (r.x0 - x) / d, b = (r.x1 - x) / d;
    if (a > b) { float q = a; a = b; b = q; }
    if (a > t0) t0 = a;
    if (b < t1) t1 = b;
    if (t0 > t1) return false;
  }
  d = ly - y;
  if (fabsf(d) < 1e-4f) return y >= r.y0 && y <= r.y1;
  float a = (r.y0 - y) / d, b = (r.y1 - y) / d;
  if (a > b) { float q = a; a = b; b = q; }
  if (a > t0) t0 = a;
  if (b < t1) t1 = b;
  return t0 <= t1;
}

// One row of a small map, spread to full width (cell: pixels a cell, a power of 2)
static inline void spreadRow(const float *a, const float *b, float fy, int cell, float *out) {
  const float k = 1.0f / cell;
  for (int c = 0; c * cell < FB_W; c++) {
    float v0 = a[c] + (b[c] - a[c]) * fy, v1 = a[c + 1] + (b[c + 1] - a[c + 1]) * fy, dv = (v1 - v0) * k;
    float *o = out + c * cell;
    for (int i = 0; i < cell; i++) o[i] = v0 + dv * i;
  }
}

void fxLightAt(float x, float y, float *e, float *d) {
  int cx = clampv((int)(x * UNIT_K / 8), 0, LW - 1), cy = clampv((int)(y * UNIT_K / 8), 0, LH - 1);
  for (int k = 0; k < 3; k++) e[k] = lmap[k][cy][cx];
  d[0] = lmap[M_DX][cy][cx];
  d[1] = lmap[M_DY][cy][cx];
}

// ============================================================ lighting a room (once, coming in)
#define QW 481
#define QH 271
static float occl[QH][QW], occl2[QH][QW], shade[QH][QW];   // quarter size: what stands out from the wall, blurred
static uint8_t soft[FB_W * FB_H], soft2[FB_W * FB_H];      // full size: the things' own outlines, blurred a little

static void blurQuarter(int r) {                           // a box each way, twice
  for (int pass = 0; pass < 2; pass++) {
    rows(0, QH, [&](int y) {
      float s = 0, k = 1.0f / (2 * r + 1);
      for (int x = -r; x <= r; x++) s += occl[y][clampv(x, 0, QW - 1)];
      for (int x = 0; x < QW; x++) {
        occl2[y][x] = s * k;
        s += occl[y][clampv(x + r + 1, 0, QW - 1)] - occl[y][clampv(x - r, 0, QW - 1)];
      }
    });
    rows(0, QH, [&](int y) {
      float k = 1.0f / (2 * r + 1);
      for (int x = 0; x < QW; x++) occl[y][x] = 0;
      for (int j = -r; j <= r; j++) {
        const float *s = occl2[clampv(y + j, 0, QH - 1)];
        for (int x = 0; x < QW; x++) occl[y][x] += s[x] * k;
      }
    });
  }
}

// Too bright: eased off towards white instead of cut off, keeping its colour
static inline void ease(float &r, float &g, float &b) {
  float m = r > g ? (r > b ? r : b) : (g > b ? g : b);
  if (m <= 165) return;
  float o = m - 165, k = (165 + 72 * o / (o + 95)) / m;
  r *= k; g *= k; b *= k;
}
static inline bool standsOut(uint8_t t) { return t == TAG_THING || t == TAG_PLAT || t == TAG_SIDE || t == TAG_LAMP || t == TAG_FLOOR; }
static inline int lum(uint32_t p) { return ((p & 255) * 2 + ((p >> 8) & 255) * 5 + ((p >> 16) & 255)) >> 3; }

void fxBakeRoom(uint32_t *pic, const FxLamp *lamps, int nLamps, const FxRect *rects, int nRects, float ar, float ag, float ab) {
  memcpy(albedo, pic, sizeof(albedo));
  // 1. the lamps, with the platforms' shadows: each lamp is 5 points along its length, so the shadows' edges are soft
  rows(0, LH, [&](int cy) {
    for (int cx = 0; cx < LW; cx++) {
      float x = cx * 8 / UNIT_K, y = cy * 8 / UNIT_K, v[M_N] = {}, w = 0;
      for (int i = 0; i < nLamps; i++) {
        const FxLamp &l = lamps[i];
        float dx = l.x - x, dy = l.y - y, d2 = dx * dx + dy * dy;
        if (d2 >= l.r * l.r) continue;
        float d = sqrtf(d2), a = 1 - d2 / (l.r * l.r);
        a *= a;
        float cone = 1;
        if (l.down) { float c = -dy / (d + 14); cone = f01((c + 0.12f) * 1.5f); cone *= cone; }
        if (cone <= 0) continue;
        int open = 0;
        for (int s = -2; s <= 2; s++) {
          bool hit = false;
          for (int q = 0; q < nRects && !hit; q++) hit = blocked(x, y, l.x + s * 9.0f, l.y, rects[q]);
          open += !hit;
        }
        if (!open) continue;
        float vis = open / 5.0f, k = a * cone * vis, near = 1 + 1.5f * f01(1 - d / 90);
        k *= near;
        float m = k * (l.cr + l.cg + l.cb);
        v[M_R] += l.cr * k; v[M_G] += l.cg * k; v[M_B] += l.cb * k;
        float iz = 1 / (l.z + d * 0.25f);
        v[M_DX] += dx * iz * m; v[M_DY] += dy * iz * m;
        w += m;
        float h = l.down ? vis * a * f01((-dy / (d + 20) - 0.45f) * 2.2f) * 17.0f : k * 5.0f;   // the haze: a beam under it
        v[M_FR] += l.cr * h; v[M_FG] += l.cg * h; v[M_FB] += l.cb * h;
      }
      if (w > 0) { v[M_DX] /= w; v[M_DY] /= w; }
      for (int k = 0; k < M_N; k++) lmap[k][cy][cx] = v[k];
    }
  });
  // 2. what stands out from the wall (quarter size, blurred): the shade behind it, thrown away from the light
  rows(0, QH, [&](int y) {
    for (int x = 0; x < QW; x++) {
      const uint8_t *t = fxTag + (size_t)clampv(y * 4, 0, FB_H - 2) * FB_W + clampv(x * 4, 0, FB_W - 3);
      occl[y][x] = (standsOut(t[0]) + standsOut(t[2]) + standsOut(t[FB_W]) + standsOut(t[FB_W + 2])) * 0.25f;
    }
  });
  blurQuarter(2);
  rows(0, QH, [&](int y) {
    for (int x = 0; x < QW; x++) {
      int cx = x >> 1, cy = y >> 1;
      float ox = clampv(lmap[M_DX][cy][cx], -1.3f, 1.3f) * 4.0f, oy = clampv(lmap[M_DY][cy][cx], -1.3f, 1.3f) * 4.0f;
      int sx = clampv(x + (int)lroundf(ox), 0, QW - 1), sy = clampv(y + (int)lroundf(oy) , 0, QH - 1);
      occl2[y][x] = fmaxf(occl[y][x] * 0.6f, occl[sy][sx]);
    }
  });
  memcpy(shade, occl2, sizeof(shade));
  // 3. the things' own outlines, blurred: their edges turn away, as if rounded
  const int R = 4;
  rows(0, FB_H, [&](int y) {
    const uint8_t *t = fxTag + (size_t)y * FB_W;
    uint8_t *o = soft2 + (size_t)y * FB_W;
    int s = 0;
    for (int x = 0; x <= R; x++) s += standsOut(t[x]);
    for (int x = 0; x < FB_W; x++) {
      o[x] = (uint8_t)(s * 28);
      s += (x + R + 1 < FB_W ? standsOut(t[x + R + 1]) : 1) - (x - R >= 0 ? standsOut(t[x - R]) : 0);
    }
  });
  rows(0, FB_H, [&](int y) {
    uint16_t s[FB_W] = {};
    for (int j = -R; j <= R; j++) {
      const uint8_t *t = soft2 + (size_t)clampv(y + j, 0, FB_H - 1) * FB_W;
      for (int x = 0; x < FB_W; x++) s[x] += t[x];
    }
    uint8_t *o = soft + (size_t)y * FB_W;
    for (int x = 0; x < FB_W; x++) o[x] = (uint8_t)(s[x] / 9);
  });
  // 4. every pixel: which way it faces, and the light on it
  rows(0, FB_H, [&](int y) {
    const int yu = y > 0 ? y - 1 : 0, yd = y < FB_H - 1 ? y + 1 : y;
    const size_t r0 = (size_t)y * FB_W, ru = (size_t)yu * FB_W, rd = (size_t)yd * FB_W;
    int8_t *n = nrm + r0 * 2;
    for (int x = 0; x < FB_W; x++) {
      int xl = x > 0 ? x - 1 : 0, xr = x < FB_W - 1 ? x + 1 : x;
      float nx, ny;
      uint8_t t = fxTag[r0 + x];
      if (t == TAG_WALL) {
        nx = (fxHeight[r0 + xl] - fxHeight[r0 + xr]) * (1 / 32.0f);
        ny = (fxHeight[ru + x] - fxHeight[rd + x]) * (1 / 32.0f);
      } else if (standsOut(t)) {
        nx = (soft[r0 + xl] - soft[r0 + xr]) * 0.020f;
        ny = (soft[ru + x] - soft[rd + x]) * 0.020f;
      } else nx = ny = 0;
      if (t != TAG_PIT) {                                    // its painted lines and seams, pressed in a little
        nx += (lum(albedo[r0 + xl]) - lum(albedo[r0 + xr])) * 0.0035f;
        ny += (lum(albedo[ru + x]) - lum(albedo[rd + x])) * 0.0035f;
      }
      float k = 1 / FSQRT(1 + nx * nx + ny * ny) * 127;
      n[x * 2] = (int8_t)(nx * k);
      n[x * 2 + 1] = (int8_t)(ny * k);
    }
    float m[M_N][FB_W], sh[FB_W];
    int c = y >> 3, q = y >> 2;
    for (int k = 0; k < M_N; k++) spreadRow(lmap[k][c], lmap[k][c + 1 < LH ? c + 1 : c], (y & 7) / 8.0f, 8, m[k]);
    spreadRow(shade[q], shade[q + 1 < QH ? q + 1 : q], (y & 3) / 4.0f, 4, sh);
    const uint32_t *a = albedo + r0;
    uint32_t *o = pic + r0;
    for (int x = 0; x < FB_W; x++) {
      uint8_t t = fxTag[r0 + x];
      if (t == TAG_LAMP) continue;                           // (it shines by itself)
      float nx = n[x * 2] * (1 / 127.0f), ny = n[x * 2 + 1] * (1 / 127.0f);
      float f = 1 + (nx * m[M_DX][x] + ny * m[M_DY][x]) * 1.35f;
      f = f < 0.12f ? 0.12f : (f > 2.6f ? 2.6f : f);
      float ao = t == TAG_WALL ? 1 - 0.72f * sh[x] : (t == TAG_SHAFT ? 1 - 0.35f * sh[x] : 1);
      float up = 1 - ny * 0.30f;                             // (the ambient light comes from above)
      float sp = f > 1.12f ? (f - 1.12f) * fxGloss[r0 + x] * 0.42f * ao : 0;
      float di = ((fxNoise[((y * 7 + 31) & 511) << 9 | ((x * 5 + y * 3) & 511)] & 7) - 3.5f) * 0.14f;   // (a grain: no bands in the shading)
      uint32_t p = a[x];
      float er = m[M_R][x], eg = m[M_G][x], eb = m[M_B][x];
      float r = (p & 255) * (ar * up + er * f) * ao + m[M_FR][x] + sp * er + di;
      float g = ((p >> 8) & 255) * (ag * up + eg * f) * ao + m[M_FG][x] + sp * eg + di;
      float b = ((p >> 16) & 255) * (ab * up + eb * f) * ao + m[M_FB][x] + sp * eb + di;
      ease(r, g, b);
      o[x] = rgba(i255((int)(r + 0.5f)), i255((int)(g + 0.5f)), i255((int)(b + 0.5f)));
    }
  });
}

// ============================================================ each frame: the lights that move, on the room's surfaces
void fxLightRoom(const FxLight *ls, int n) {
  if (n <= 0) return;
  float lo = 1e9f, hi = -1e9f;
  for (int i = 0; i < n; i++) { lo = fminf(lo, ls[i].y - ls[i].r); hi = fmaxf(hi, ls[i].y + ls[i].r); }
  int y0 = clampv((int)(lo * UNIT_K), 60, FB_H), y1 = clampv((int)(hi * UNIT_K) + 1, 60, FB_H);
  rows(y0, y1, [&](int y) {
    float ar[FB_W], ag[FB_W], ab[FB_W];
    int mn = FB_W, mx = -1;
    const int8_t *nn = nrm + (size_t)y * FB_W * 2;
    const uint8_t *gl = fxGloss + (size_t)y * FB_W;
    for (int i = 0; i < n; i++) {
      const FxLight &l = ls[i];
      float R = l.r * UNIT_K, dy = l.y * UNIT_K - y - 0.5f, h = R * R - dy * dy;
      if (h <= 0) continue;
      float w = sqrtf(h), lx = l.x * UNIT_K, z = l.z * UNIT_K, ir = 1 / (R * R);
      int x0 = clampv((int)(lx - w), 0, FB_W - 1), x1 = clampv((int)(lx + w), 0, FB_W - 1);
      if (mx < 0) { for (int x = x0; x <= x1; x++) ar[x] = ag[x] = ab[x] = 0; mn = x0; mx = x1; }
      else {
        for (int x = x0; x < mn; x++) ar[x] = ag[x] = ab[x] = 0;
        for (int x = mx + 1; x <= x1; x++) ar[x] = ag[x] = ab[x] = 0;
        // (a gap between two lights: cleared too)
        if (x1 < mn) for (int x = x1 + 1; x < mn; x++) ar[x] = ag[x] = ab[x] = 0;
        if (x0 > mx + 1) for (int x = mx + 1; x < x0; x++) ar[x] = ag[x] = ab[x] = 0;
        if (x0 < mn) mn = x0;
        if (x1 > mx) mx = x1;
      }
      for (int x = x0; x <= x1; x++) {
        float dx = lx - x - 0.5f, d2 = dx * dx + dy * dy, a = 1 - d2 * ir;
        a = a < 0 ? 0 : a * a;
        float il = 1 / FSQRT(d2 + z * z), nx = nn[x * 2] * (1 / 127.0f), ny = nn[x * 2 + 1] * (1 / 127.0f);
        float nz = 1 - 0.5f * (nx * nx + ny * ny);
        float nd = (nx * dx + ny * dy + nz * z) * il;
        nd = nd < 0 ? 0 : nd;
        float s = nd * nd;
        s = s * s;
        s = s * s;                                            // (the shine)
        float k = a * (nd + s * gl[x] * (1 / 200.0f));
        ar[x] += l.cr * k;
        ag[x] += l.cg * k;
        ab[x] += l.cb * k;
      }
    }
    const uint32_t *al = albedo + (size_t)y * FB_W;
    const uint8_t *tg = fxTag + (size_t)y * FB_W;
    uint32_t *__restrict o = g_frame + (size_t)y * FB_W;
    for (int x = mn; x <= mx; x++) {
      uint32_t p = al[x], f = o[x];
      float fr = f & 255, fg = (f >> 8) & 255, fb = (f >> 16) & 255;   // (what is bright already gains less)
      int r = (int)(fr + ((p & 255) + 14) * ar[x] * fmaxf(0.0f, 1 - fr * 0.0042f)), g = (int)(fg + (((p >> 8) & 255) + 14) * ag[x] * fmaxf(0.0f, 1 - fg * 0.0042f)),
          b = (int)(fb + (((p >> 16) & 255) + 14) * ab[x] * fmaxf(0.0f, 1 - fb * 0.0042f));
      uint32_t q = rgba(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
      o[x] = tg[x] == TAG_LAMP ? f : q;
    }
  });
}

// Light from behind a turning fan: beams between its blades, sweeping round the room
void fxFanRays(float cx, float cy, float r, float reach, float spin, int blades, float k) {
  float px = cx * UNIT_K, py = cy * UNIT_K, r0 = r * UNIT_K, R = reach * UNIT_K;
  int y0 = clampv((int)(py - R), 60, FB_H), y1 = clampv((int)(py + R), 60, FB_H);
  y0 &= ~1;
  bands((y1 - y0 + 15) / 16, [&](int bnd) {
    for (int y = y0 + bnd * 16; y < y0 + bnd * 16 + 16 && y < y1 - 1; y += 2) {
      float dy = y + 1 - py, h = R * R - dy * dy;
      if (h <= 0) continue;
      float w = sqrtf(h);
      int x0 = clampv((int)(px - w), 0, FB_W - 2) & ~1, x1 = clampv((int)(px + w), 0, FB_W - 2);
      for (int x = x0; x < x1; x += 2) {
        float dx = x + 1 - px, d2 = dx * dx + dy * dy;
        if (d2 < r0 * r0) continue;
        float d = sqrtf(d2), a = 1 - (d - r0) / (R - r0);
        if (a <= 0) continue;
        // the angle, near enough (0..1 round)
        float ax = fabsf(dx), ay = fabsf(dy), q = ax > ay ? ay / ax : ax / (ay + 0.001f);
        float an = q * (1 + 0.273f * (1 - q)) * 0.125f;
        if (ay > ax) an = 0.25f - an;
        if (dx < 0) an = 0.5f - an;
        if (dy < 0) an = 1 - an;
        float u = (an - spin) * blades;
        u -= floorf(u);
        float b = fabsf(u - 0.5f) * 2;                        // 1 between two blades, 0 behind one
        b = f01((b - 0.42f) * 2.6f);
        b *= b * (3 - 2 * b);
        b = b * a * a * k;
        if (b < 0.004f) continue;
        for (int j = 0; j < 2; j++) {
          size_t i = (size_t)(y + j) * FB_W + x;
          for (int m = 0; m < 2; m++) {
            uint32_t p = albedo[i + m], f = g_frame[i + m];
            if (fxTag[i + m] == TAG_LAMP) continue;
            int rr = (f & 255) + (int)(((p & 255) * 0.75f + 13) * b), gg = ((f >> 8) & 255) + (int)((((p >> 8) & 255) * 0.95f + 19) * b),
                bb = ((f >> 16) & 255) + (int)((((p >> 16) & 255) * 1.1f + 24) * b);
            g_frame[i + m] = rgba(rr > 255 ? 255 : rr, gg > 255 ? 255 : gg, bb > 255 ? 255 : bb);
          }
        }
      }
    }
  });
}

// ============================================================ him
static int abx0, aby0, abx1, aby1;                           // the box round him (pixels)
#define AW 640                                                // (a big soldier fits)
#define AH 640
static uint8_t agSoft[AW * AH], agWide[AW * AH];
static uint32_t agCopy[AW * AH];
uint8_t *fxMask() { return agMask; }
void fxAgentBox(float x, float feet, float half, float up, float down) {
  half = fminf(half, 208);
  up = fminf(up, 360);
  down = fminf(down, 60);
  abx0 = clampv((int)((x - half) * UNIT_K), 0, FB_W - 1);
  abx1 = clampv((int)((x + half) * UNIT_K), 0, FB_W - 1);
  aby0 = clampv((int)((feet - up) * UNIT_K), 0, FB_H - 1);
  aby1 = clampv((int)((feet + down) * UNIT_K), 0, FB_H - 1);
  for (int y = aby0; y <= aby1; y++) memset(agMask + (size_t)y * FB_W + abx0, 0, abx1 - abx0 + 1);
}
static void blurMask(uint8_t *out, int r) {                  // his outline, blurred (a box each way)
  static uint8_t tmp[AW * AH];
  int w = abx1 - abx0 + 1, h = aby1 - aby0 + 1, d = 2 * r + 1;
  for (int y = 0; y < h; y++) {
    const uint8_t *s = agMask + (size_t)(y + aby0) * FB_W + abx0;
    int a = 0;
    for (int x = 0; x <= r && x < w; x++) a += s[x];
    for (int x = 0; x < w; x++) {
      tmp[y * AW + x] = (uint8_t)(a / d);
      a += (x + r + 1 < w ? s[x + r + 1] : 0) - (x - r >= 0 ? s[x - r] : 0);
    }
  }
  static int col[AW];
  memset(col, 0, sizeof(col));
  for (int y = 0; y <= r && y < h; y++) for (int x = 0; x < w; x++) col[x] += tmp[y * AW + x];
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) out[y * AW + x] = (uint8_t)(col[x] / d);
    if (y + r + 1 < h) for (int x = 0; x < w; x++) col[x] += tmp[(y + r + 1) * AW + x];
    if (y - r >= 0) for (int x = 0; x < w; x++) col[x] -= tmp[(y - r) * AW + x];
  }
}
void fxAgentShadow(float dx, float dy, float a) {            // on what is behind him, dx, dy (pixels) away
  blurMask(agWide, 7);
  int w = abx1 - abx0 + 1, h = aby1 - aby0 + 1, ox = (int)dx, oy = (int)dy;
  for (int y = 0; y < h; y++) {
    int fy = y + aby0 + oy;
    if (fy < 60 || fy >= FB_H) continue;
    for (int x = 0; x < w; x++) {
      int m = agWide[y * AW + x], fx = x + abx0 + ox;
      if (!m || fx < 0 || fx >= FB_W) continue;
      size_t i = (size_t)fy * FB_W + fx;
      int k = 256 - (int)(m * a);
      uint32_t p = g_frame[i];
      g_frame[i] = rgba(((p & 255) * k) >> 8, (((p >> 8) & 255) * k) >> 8, (((p >> 16) & 255) * k) >> 8);
    }
  }
}
// He is drawn: shade him. His blurred outline says which way each part of him faces; the light on that side is
// brighter, the far side falls away, and a thin bright rim where the light catches his edge
void fxAgentShade(const float *e, const float *d, const FxLight *ls, int n, bool mirror, bool lampOnHim) {
  blurMask(agSoft, 6);
  int w = abx1 - abx0 + 1, h = aby1 - aby0 + 1;
  if (mirror)
    for (int y = 0; y < h; y++) memcpy(agCopy + y * AW, g_frame + (size_t)(y + aby0) * FB_W + abx0, w * 4);
  float dl = sqrtf(d[0] * d[0] + d[1] * d[1]) + 0.001f, ux = d[0] / dl, uy = d[1] / dl, dk = fminf(1.0f, dl);
  for (int y = 1; y < h - 1; y++) {
    uint32_t *o = g_frame + (size_t)(y + aby0) * FB_W + abx0;
    const uint8_t *m = agMask + (size_t)(y + aby0) * FB_W + abx0, *s = agSoft + y * AW;
    for (int x = 1; x < w - 1; x++) {
      if (!m[x]) {
        if (mirror && x > 26 && agMask[(size_t)(y + aby0) * FB_W + abx0 + x - 22]) {   // his reflection in the steel behind
          uint32_t q = agCopy[y * AW + x - 22], q2 = agCopy[y * AW + x - 25], p = o[x];
          int k = 34;
          auto mix = [&](int sft) { int a = (((q >> sft) & 255) + ((q2 >> sft) & 255)) / 2 + 20, b = (p >> sft) & 255; return b + (((a - b) * k) >> 8); };
          o[x] = rgba(mix(0), mix(8), mix(16));
        }
        continue;
      }
      float gx = (s[x - 1] - s[x + 1]) * 0.060f, gy = (s[x - AW] - s[x + AW]) * 0.060f;   // out from his middle
      float side = (gx * ux + gy * uy) * dk;
      float f = 0.80f + side * 0.75f - gy * 0.10f;
      f = f < 0.34f ? 0.34f : (f > 1.7f ? 1.7f : f);
      float lr = (0.86f + e[0] * 0.50f) * f, lg = (0.88f + e[1] * 0.50f) * f, lb = (0.94f + e[2] * 0.50f) * f;
      float edge = f01((150 - s[x]) * (1 / 60.0f)), rm = side > 0.15f ? edge * (side - 0.15f) * 120 : 0;
      float ar = rm * (0.25f + e[0]), ag = rm * (0.25f + e[1]), ab = rm * (0.3f + e[2]);
      for (int i = 0; i < n; i++) {                           // the lights near him
        float lx = ls[i].x * UNIT_K - (x + abx0), ly = ls[i].y * UNIT_K - (y + aby0), R = ls[i].r * UNIT_K, d2 = lx * lx + ly * ly;
        if (d2 > R * R) continue;
        float a = 1 - d2 / (R * R), il = 1 / sqrtf(d2 + 900), sd = (gx * lx + gy * ly) * il;
        a *= a;
        float k = a * (0.28f + (sd > 0 ? sd : 0) * 0.9f), rk = sd > 0.2f ? a * edge * (sd - 0.2f) * 130 : 0;
        lr += ls[i].cr * k; lg += ls[i].cg * k; lb += ls[i].cb * k;
        ar += ls[i].cr * rk; ag += ls[i].cg * rk; ab += ls[i].cb * rk;
      }
      uint32_t p = o[x];
      if (lampOnHim && (int)((p >> 8) & 255) > 225) continue; // (his goggles' lamp shines by itself)
      float r = (p & 255) * lr + ar, g = ((p >> 8) & 255) * lg + ag, b = ((p >> 16) & 255) * lb + ab;
      ease(r, g, b);
      o[x] = rgba(i255((int)r), i255((int)g), i255((int)b));
    }
  }
}

// ============================================================ the lift shafts: lit afresh as they scroll by
static float smap[2][5][LH][LW];     // [the steel walls, everything else][r g b, the shine on the steel (and how blue)]
void fxLightShaft(const FxLight *wall, int nWall, const FxLight *bay, int nBay, int y1, int scroll) {
  int rowsN = y1 / 8 + 2;
  bands((rowsN + 7) / 8, [&](int b) {
    for (int cy = b * 8; cy < b * 8 + 8 && cy < rowsN && cy < LH; cy++) {
      const float y = cy * 8 / UNIT_K;
      for (int s = 0; s < 2; s++) {
        const FxLight *ls = s ? bay : wall;
        int n = s ? nBay : nWall;
        for (int k = 0; k < 5; k++) memset(smap[s][k][cy], 0, sizeof(smap[s][k][cy]));
        for (int i = 0; i < n; i++) {                          // (only the lights that reach this row, over the cells they reach)
          const FxLight &l = ls[i];
          const float dy = l.y - y, R = l.r, R2 = R * R;
          if (!s && fabsf(dy) < R * 1.35f) {                   // brushed steel: a highlight drawn out tall
            float c = 1 - dy * dy / (R2 * 1.82f), cc = c * c, g1 = (l.cr + l.cg) * 0.5f;
            int a = clampv((int)((l.x - 95) * UNIT_K / 8) + 1, 0, LW), e = clampv((int)((l.x + 95) * UNIT_K / 8) + 1, 0, LW);
            for (int cx = a; cx < e; cx++) {
              float dx = l.x - cx * 8 / UNIT_K, q = 1 - dx * dx / (95 * 95.0f), k = q > 0 ? q * q * q * cc : 0;
              smap[s][3][cy][cx] += k * g1;
              smap[s][4][cy][cx] += k * l.cb;
            }
          }
          if (fabsf(dy) >= R) continue;
          int a = clampv((int)((l.x - R) * UNIT_K / 8) + 1, 0, LW), e = clampv((int)((l.x + R) * UNIT_K / 8) + 1, 0, LW);
          for (int cx = a; cx < e; cx++) {
            float dx = l.x - cx * 8 / UNIT_K, k = 1 - (dx * dx + dy * dy) / R2;
            k = k > 0 ? k * k : 0;
            smap[s][0][cy][cx] += l.cr * k;
            smap[s][1][cy][cx] += l.cg * k;
            smap[s][2][cy][cx] += l.cb * k;
          }
        }
      }
    }
  });
  rows(60, y1, [&](int y) {
    float m[2][5][FB_W];
    int c = y >> 3;
    for (int s = 0; s < 2; s++) for (int k = 0; k < (s ? 3 : 5); k++) spreadRow(smap[s][k][c], smap[s][k][c + 1], (y & 7) / 8.0f, 8, m[s][k]);
    uint32_t *__restrict o = g_frame + (size_t)y * FB_W;
    const uint8_t *__restrict t = fxTag + (size_t)y * FB_W;
    const uint8_t *nz = fxNoise + (((y + scroll) & 511) << 9), *gn = fxNoise + ((((y + scroll) * 37) & 511) << 9);
    float dirt[FB_W], line[FB_W];                              // (grimy; each brushed line shines its own way)
    for (int x = 0; x < FB_W; x++) { dirt[x] = 0.30f + nz[(x >> 1) & 511] * (0.24f / 255); line[x] = 10 + gn[(x >> 5) & 511] * 0.20f; }
    for (int x = 0; x < FB_W; x++) {
      uint32_t p = o[x];
      const bool steel = t[x] == TAG_METAL;
      float r = (float)(int)(p & 255), g = (float)(int)((p >> 8) & 255), b = (float)(int)((p >> 16) & 255);
      float kr = steel ? dirt[x] + m[0][0][x] : 0.44f + m[1][0][x], kg = steel ? dirt[x] + 0.02f + m[0][1][x] : 0.46f + m[1][1][x],
            kb = steel ? dirt[x] + 0.07f + m[0][2][x] : 0.52f + m[1][2][x];
      float sp = steel ? line[x] * m[0][3][x] : 0, sb = steel ? line[x] * m[0][4][x] : 0;
      r = r * kr + sp;
      g = g * kg + sp * 0.94f;
      b = b * kb + sb * 0.96f;
      float mx = r > g ? r : g;
      mx = mx > b ? mx : b;
      float ov = mx > 165 ? mx - 165 : 0, k = (mx > 165 ? 165 + 72 * ov / (ov + 95) : mx + 0.001f) / (mx + 0.001f);
      o[x] = 0xff000000u | (uint32_t)(int)(b * k) << 16 | (uint32_t)(int)(g * k) << 8 | (uint32_t)(int)(r * k);
    }
  });
}
void fxShaftLightAt(float x, float y, float *e, float *d) {
  int cx = clampv((int)(x * UNIT_K / 8), 1, LW - 2), cy = clampv((int)(y * UNIT_K / 8), 1, LH - 2);
  for (int k = 0; k < 3; k++) e[k] = smap[1][k][cy][cx];
  d[0] = clampv((smap[1][0][cy][cx + 1] - smap[1][0][cy][cx - 1]) * 14, -1.0f, 1.0f);
  d[1] = -0.8f;
}

// ============================================================ reflections: the picture above y0, upside down in the strip below it
void fxMirrorStrip(int y0, int y1, int x0, int x1, float squash, float a, uint8_t tag, float t, bool puddles) {
  if (y0 < 0 || y0 >= FB_H) return;
  if (y1 > FB_H) y1 = FB_H;
  x0 = clampv(x0, 0, FB_W);
  x1 = clampv(x1, 0, FB_W);
  rows(y0, y1, [&](int y) {
    int up = (int)((y - y0) * squash) + 2;
    float fade = 1 - (y - y0) / (float)(y1 - y0);
    int sy = y0 - up;
    if (sy < 62) return;
    float rip = !puddles ? 0 : sinf(y * 0.9f + t * 2.3f) * 1.6f + sinf(y * 0.37f - t * 1.7f) * 2.2f;
    const uint32_t *s = g_frame + (size_t)sy * FB_W, *s2 = g_frame + (size_t)(sy - 2 > 60 ? sy - 2 : sy) * FB_W;
    uint32_t *o = g_frame + (size_t)y * FB_W;
    const uint8_t *tg = fxTag + (size_t)y * FB_W;
    for (int x = x0; x < x1; x++) {
      if (tg[x] != tag) continue;
      int wet = fxNoise[(((y * 3) & 511) << 9) | ((x >> 1) & 511)];                       // puddles here and there
      float w = puddles ? 0.35f + f01((wet - 118) * (1 / 40.0f)) * 0.65f : 0.62f;
      int k = (int)(a * w * (0.35f + 0.65f * fade) * 256);
      int sx = clampv(x + (int)rip, 0, FB_W - 1), sx2 = clampv(sx + 2, 0, FB_W - 1);
      uint32_t p = o[x], q = s[sx], q2 = s2[sx2];
      auto mix = [&](int sf) { int c = (((q >> sf) & 255) + ((q2 >> sf) & 255)) >> 1, d = (p >> sf) & 255; int v = d + ((c * k) >> 8) - ((d * k) >> 9); return v > 255 ? 255 : v; };
      o[x] = rgba(mix(0), mix(8), mix(16));
    }
  });
}

// Something drawn afresh each frame in front of a lit room (a counter): the room's light on it
void fxLitPatch(int ux0, int uy0, int ux1, int uy1, float ar, float ag, float ab) {
  int x0 = clampv((int)(ux0 * UNIT_K), 0, FB_W), x1 = clampv((int)(ux1 * UNIT_K), 0, FB_W);
  rows(clampv((int)(uy0 * UNIT_K), 0, FB_H), clampv((int)(uy1 * UNIT_K), 0, FB_H), [&](int y) {
    float m[3][FB_W];
    int c = y >> 3;
    for (int k = 0; k < 3; k++) spreadRow(lmap[k][c], lmap[k][c + 1 < LH ? c + 1 : c], (y & 7) / 8.0f, 8, m[k]);
    uint32_t *o = g_frame + (size_t)y * FB_W;
    uint8_t *t = agMask + (size_t)y * FB_W;
    for (int x = x0; x < x1; x++) {
      if (!t[x]) continue;
      t[x] = 0;
      uint32_t p = o[x];
      float r = (p & 255) * (ar + m[0][x]), g = ((p >> 8) & 255) * (ag + m[1][x]), b = ((p >> 16) & 255) * (ab + m[2][x]);
      ease(r, g, b);
      o[x] = rgba((int)r, (int)g, (int)b);
    }
  });
}

// ============================================================ the last pass: bright things glow, the corners fall away
static float blm[3][QH][QW], blm2[3][QH][QW];
void fxPost(int y0, int y1) {
  if (fxLevel < 3) return;
  int q0 = y0 / 4, q1 = y1 / 4;
  const float bk = 0.21f / (1020 - fxBloomFrom);
  rows(q0, q1, [&](int y) {
    for (int x = 0; x < QW - 1; x++) {
      int r = 0, g = 0, b = 0;
      for (int j = 0; j < 4; j += 2) {
        const uint32_t *s = g_frame + (size_t)(y * 4 + j) * FB_W + x * 4;
        for (int i = 0; i < 4; i += 2) { r += s[i] & 255; g += (s[i] >> 8) & 255; b += (s[i] >> 16) & 255; }
      }
      int m = r > g ? (r > b ? r : b) : (g > b ? g : b);      // (0..1020)
      float k = m > fxBloomFrom ? (m - fxBloomFrom) * bk : 0;
      blm[0][y][x] = r * k; blm[1][y][x] = g * k; blm[2][y][x] = b * k;
    }
    for (int c = 0; c < 3; c++) blm[c][y][QW - 1] = blm[c][y][QW - 2];
  });
  const int R = 7;
  for (int pass = 0; pass < 2; pass++) {
    rows(q0, q1, [&](int y) {
      for (int c = 0; c < 3; c++) {
        const float *s = blm[c][y];
        float *o = blm2[c][y], a = 0;
        for (int x = 0; x <= R; x++) a += s[x];
        for (int x = 0; x < QW; x++) {
          o[x] = a * (1.0f / (2 * R + 1));
          a += (x + R + 1 < QW ? s[x + R + 1] : 0) - (x - R >= 0 ? s[x - R] : 0);
        }
      }
    });
    rows(q0, q1, [&](int y) {
      for (int c = 0; c < 3; c++) {
        float *o = blm[c][y];
        for (int x = 0; x < QW; x++) o[x] = 0;
        for (int j = -R; j <= R; j++) {
          int yy = y + j;
          if (yy < q0 || yy >= q1) continue;
          const float *s = blm2[c][yy];
          for (int x = 0; x < QW; x++) o[x] += s[x] * (1.0f / (2 * R + 1));
        }
      }
    });
  }
  static int vx[FB_W];
  if (!vx[0]) for (int x = 0; x < FB_W; x++) { float u = (x - FB_W / 2) / (FB_W / 2.0f); vx[x] = (int)(1 + 46 * u * u * u * u); }
  rows(y0, y1, [&](int y) {
    float m[3][FB_W];
    int q = clampv(y >> 2, q0, q1 - 1), qn = clampv(q + 1, q0, q1 - 1);
    for (int c = 0; c < 3; c++) spreadRow(blm[c][q], blm[c][qn], (y & 3) / 4.0f, 4, m[c]);
    float v = (y - (y0 + y1) / 2) / ((y1 - y0) / 2.0f);
    int vy = 256 - (int)(30 * v * v * v * v);
    uint32_t *__restrict o = g_frame + (size_t)y * FB_W;
    for (int x = 0; x < FB_W; x++) {
      uint32_t p = o[x];
      int k = vy - vx[x];
      int r = (((int)(p & 255) * k) >> 8) + (int)(m[0][x] * 1.25f), g = (((int)((p >> 8) & 255) * k) >> 8) + (int)(m[1][x] * 1.25f),
          b = (((int)((p >> 16) & 255) * k) >> 8) + (int)(m[2][x] * 1.25f);
      o[x] = rgba(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
    }
  });
}

// Under 50 frames a second for two seconds on end: do a little less from now on
void fxPace(float dt) {
  static float slow = 0;
  if (dt > 1 / 50.0f) slow += dt;
  else slow = slow > dt ? slow - dt : 0;
  if (slow > 2.0f && fxLevel > 1) { fxLevel--; slow = 0; }
}
