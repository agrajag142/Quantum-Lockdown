// stage1_look.h - stage 1's rooms and lift areas with GRAPHICS: ENHANCED (part of game.cpp; fx.cpp does the lighting)
//
// Only the picture: nothing here changes how the game plays. With CLASSIC none of it runs.

static bool fxRoomOn() {           // this room is lit by fx.cpp
  if (!fxOn || mode != MODE_ROOM) return false;
  if (stage == 2 && (curRoom < S2_ROOMS || curRoom == BAY_ROOM)) return true;   // (lab_look.h)
  return (stage == 1 && curRoom < ROOM_COUNT) || curRoom == CONTROL_ROOM || curRoom == SUB_ROOM || curRoom == ARRIVAL_ROOM;
}
static bool fxShaftOn() { return fxOn && mode == MODE_SHAFT; }
static bool labLookOn() { return stage == 2 && (curRoom < S2_ROOMS || curRoom == BAY_ROOM); }
static uint32_t lookH(uint32_t a, uint32_t b) {    // the same number for the same things
  uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 40503u;
  h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
  return h;
}

// ---- the lamps
struct RoomLamp { int16_t x, y, w; uint8_t state; bool under; };   // state: 0 on, 1 dead, 2 flickering
#define MAX_LAMPS 24
static RoomLamp rLamp[MAX_LAMPS];
static int rLampCount = 0;
static float lampR = 1, lampG = 0.9f, lampB = 0.7f;               // this room's lamps' colour
static float lampFlicker(int i) {                                   // a failing tube: mostly on, stuttering
  float t = clockT + i * 1.7f, k = fmodf(t, 5.3f);
  if (k > 1.5f && k < 2.4f) return fmodf(t * 17.0f, 1.0f) < 0.5f ? 0.15f : 0.9f;
  if (k > 3.7f && k < 3.95f) return 0.1f;
  return 0.92f + 0.08f * sinf(t * 60);
}
// The same tube seen from the lift: past it at speed, its stutter and the lift's together would look like a strobe, so it holds steady
static float shaftFlicker(int i) { float k = lampFlicker(i); return k + (0.88f - k) * carBlur; }
static float carHum() { return 1 - carBlur * (0.06f + 0.03f * sinf(clockT * 5)); }   // the car's own light, moving: a slow, slight dip
static void addLamp(int x, int y, int w, uint32_t h, bool under) {
  if (rLampCount >= MAX_LAMPS) return;
  int s = (h >> 9) % 100;
  rLamp[rLampCount++] = { (int16_t)x, (int16_t)y, (int16_t)w, (uint8_t)(s < 11 ? 1 : (s < 23 ? 2 : 0)), under };
}
static void placeRoomLamps() {
  rLampCount = 0;
  uint32_t seed = lookH(rooms[curRoom].seed, curRoom);
  if (seed & 4) { lampR = 0.80f; lampG = 0.95f; lampB = 1.0f; }     // cold tubes, or warm bulbs
  else { lampR = 1.0f; lampG = 0.86f; lampB = 0.62f; }
  for (int k = 0; k < 4; k++) {
    int x = 176 + k * 309;
    for (int i = 0; i < liftCount; i++)
      if (x > lifts[i].x0 - 44 && x < lifts[i].x1 + 44) x = x < (lifts[i].x0 + lifts[i].x1) / 2 ? lifts[i].x0 - 48 : lifts[i].x1 + 48;
    addLamp(x, CEIL_Y + 24, 26, lookH(seed, k), false);
  }
  for (int i = 0; i < platCount; i++) {
    const Plat &p = plats[i];
    int w = p.x1 - p.x0;
    if (p.y >= ROOM_FLOOR_Y || w < 130) continue;
    int n = w > 420 ? 2 : 1;
    for (int j = 0; j < n; j++) addLamp(p.x0 + w * (2 * j + 1) / (2 * n), p.y + PLAT_T + 3, 20, lookH(seed, 20 + i * 3 + j), true);
  }
}
static void paintLampFixture(const RoomLamp &l) {
  int x = l.x, y = l.y, w = l.w;
  gfxTagVal = TAG_THING;
  if (!l.under) {                                                   // a caged tube under the ceiling pipe, on two stems
    fillRect(x - w + 6, CEIL_Y + 14, x - w + 8, y - 6, rgb565(60, 64, 72));
    fillRect(x + w - 8, CEIL_Y + 14, x + w - 6, y - 6, rgb565(60, 64, 72));
  }
  int xs[4] = { x - w + 5, x + w - 5, x + w, x - w }, ys[4] = { y - 7, y - 7, y - 1, y - 1 };
  fillPolygon(xs, ys, 4, rgb565(92, 98, 108));
  fillRect(x - w, y - 1, x + w, y, rgb565(140, 146, 156));
  gfxTagVal = TAG_LAMP;
  uint16_t c = l.state == 1 ? rgb565(58, 60, 62) : rgb565(170 + (int)(85 * lampR), 170 + (int)(82 * lampG), 150 + (int)(100 * lampB));
  fillRect(x - w + 4, y + 1, x + w - 4, y + 4, c);
  gfxTagVal = TAG_THING;
  for (int k = -2; k <= 2; k++) fillRect(x + k * (w - 5) / 2, y + 1, x + k * (w - 5) / 2, y + 5, rgb565(52, 56, 62));   // its cage
}

// ---- the back wall: three kinds, by the column of rooms. Its colour and its height, pixel by pixel
struct WallJob { int wr, wg, wb, style; const int *ribs; uint32_t seed; };
static void wallRows(void *c, int band) {
  const WallJob &j = *(const WallJob *)c;
  const int y0 = (int)(HUD_H * UNIT_K), y1 = (int)(ROOM_FLOOR_Y * UNIT_K);
  static float wave[27];
  if (band < 0) { for (int i = 0; i < 27; i++) wave[i] = sinf(i * TWO_PI / 27); return; }
  int ox = j.seed & 511, oy = (j.seed >> 9) & 511;
  for (int y = y0 + band * 24; y < y0 + band * 24 + 24 && y < y1; y++) {
    uint32_t *o = roomBg + (size_t)y * FB_W;
    int16_t *hh = fxHeight + (size_t)y * FB_W;
    uint8_t *gl = fxGloss + (size_t)y * FB_W;
    int rib = -1, under = 99;
    float rv = 0;
    for (int k = 0; k < 4; k++) {
      int a = (int)(j.ribs[k] * UNIT_K), d = y - a;
      if (d >= 0 && d < 15) { rib = k; rv = (d - 7) / 7.5f; }
      if (d >= 15 && d - 15 < under) under = d - 15;
    }
    float ribH = rib >= 0 ? 60 + 100 * sqrtf(fmaxf(0.0f, 1 - rv * rv)) : 0;
    for (int x = 0; x < FB_W; x++) {
      int n = fxN(x / 2 + ox, y / 2 + oy), n2 = fxN(x + oy, y + ox);
      float k = 0.74f + n * (0.52f / 255), h = 0;
      int g = 60;
      if (rib >= 0) {
        k *= 0.74f;
        h = ribH + n2 * 0.10f;
        g = 120;
        int u = (x + 27) % 54 - 27, v = y - (int)(j.ribs[rib] * UNIT_K) - 7, d2 = u * u + v * v;   // rivets, domed
        if (d2 < 22) { h += 26 * sqrtf(22.0f - d2); k *= 1.35f; g = 200; }
      } else {
        int u = x % 216, e = u - 8 < 208 - u ? u - 8 : 208 - u;       // a panel, its edges bevelled, the seam between
        if (e < 0) { k *= 0.36f; g = 20; }
        else h = (e < 5 ? e : 5) * 15.0f;
        if (j.style == 0) {                                           // steel plate: beaten, scratched
          h += n * 0.55f + n2 * 0.22f;
          g = 60 + n / 3;
          if (((x * 3 + y * 7 + (n2 >> 3)) & 511) == 0) k *= 1.25f;
        } else if (j.style == 1) {                                    // corrugated sheet
          if (e > 9) h += 62 * wave[u % 27] + n * 0.30f;
          h += n2 * 0.14f;
          g = 95;
        } else if (e >= 0) {                                          // glazed tiles, some gone
          int tx = (u - 8) / 50, ty = y / 48, lx = (u - 8) % 50, ly = y % 48;
          uint32_t q = lookH(j.seed + tx + (x / 216) * 9, ty);
          int m = lx < 49 - lx ? lx : 49 - lx, m2 = ly < 47 - ly ? ly : 47 - ly;
          if (m2 < m) m = m2;
          if (q % 100 < 5) { k *= 0.52f + n2 * 0.0008f; h = n2 * 0.5f - 60; g = 10; }    // bare mortar
          else if (m < 2) { k *= 0.55f; h -= 30; g = 10; }
          else {
            h += (m < 5 ? m - 5 : 0) * 13 + (((q >> 8) & 15) - 7.5f) * 0.42f * (lx - 25) + (((q >> 12) & 15) - 7.5f) * 0.42f * (ly - 24);
            k *= 1.02f + ((q >> 16) & 15) * 0.014f;
            g = 215;
          }
        }
        if (under < 12) k *= 0.62f + under * 0.032f;                  // the rib's shade
      }
      int foot = y1 - y;                                             // damp and moss creeping up from the floor
      float moss = foot < 130 ? (1 - foot / 130.0f) * (n - 84) * (1 / 90.0f) : 0;
      moss = moss < 0 ? 0 : (moss > 0.75f ? 0.75f : moss);
      float r = j.wr * k * 1.12f, gg = j.wg * k * 1.12f, b = j.wb * k * 1.12f;
      r += (34 - r) * moss; gg += (52 + n2 * 0.1f - gg) * moss; b += (24 - b) * moss;
      if (moss > 0.1f) { g = (int)(g * (1 - moss)); h += n2 * moss * 0.5f; }
      o[x] = rgba((int)r > 255 ? 255 : (int)r, (int)gg > 255 ? 255 : (int)gg, (int)b > 255 ? 255 : (int)b);
      hh[x] = (int16_t)h;
      gl[x] = (uint8_t)g;
    }
  }
}
static void paintWallHD(int wr, int wg, int wb, const int *ribs) {
  WallJob j = { wr, wg, wb, rooms[curRoom].col % 3, ribs, lookH(rooms[curRoom].seed, 77 + curRoom) };
  wallRows(&j, -1);
  fxBands((int)((ROOM_FLOOR_Y - HUD_H) * UNIT_K) / 24 + 1, wallRows, &j);
}

// A pipe, round: shaded row by row. (x0, x1 or y0, y1: along it)
static uint16_t tube(int r, int g, int b, float v) {               // v: -1 (top / left) .. 1
  float k = 0.38f + 0.75f * sqrtf(fmaxf(0.0f, 1 - (v + 0.35f) * (v + 0.35f) * 0.55f)) - (v > 0.4f ? (v - 0.4f) * 0.7f : 0);
  int hi = v > -0.62f && v < -0.36f ? 46 : 0;
  return rgb565((int)(r * k) + hi, (int)(g * k) + hi, (int)(b * k) + hi);
}
static void pipeH(float x0, float x1, float y, float h, int r, int g, int b) {
  int n = (int)(h * UNIT_K);
  for (int i = 0; i < n; i++) fillRectF(x0, y + i / UNIT_K, x1, y + (i + 1) / UNIT_K, tube(r, g, b, (i + 0.5f) / n * 2 - 1));
}
static void pipeV(float x, float w, float y0, float y1, int r, int g, int b) {
  int n = (int)(w * UNIT_K);
  for (int i = 0; i < n; i++) fillRectF(x + i / UNIT_K, y0, x + (i + 1) / UNIT_K, y1, tube(r, g, b, (i + 0.5f) / n * 2 - 1));
}
static void valveWheel(float x, float y, float r) {
  for (int k = 0; k < 20; k++) {
    float a = k * TWO_PI / 20, b = a + TWO_PI / 20;
    int c = 150 + (int)(70 * -sinf(a));
    drawLineF(x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * r, y + sinf(b) * r, rgb565(c, c / 5, c / 6), 3.0f);
  }
  for (int k = 0; k < 3; k++) {
    float a = k * PI / 3 + 0.3f;
    drawLineF(x - cosf(a) * r, y - sinf(a) * r, x + cosf(a) * r, y + sinf(a) * r, rgb565(150, 34, 28), 2.0f);
  }
  fillCircle((int)x, (int)y, (int)(r * 0.28f), rgb565(190, 190, 196));
}
// A cable hanging between two points
static void droop(float x0, float y0, float x1, float y1, float sag, float w, uint16_t c) {
  float px = x0, py = y0;
  for (int k = 1; k <= 22; k++) {
    float t = k / 22.0f, x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t + sag * 4 * t * (1 - t);
    drawLineF(px, py, x, y, c, w);
    px = x; py = y;
  }
}
// Ivy come down through the ceiling: a stem, its leaves turned every way
static void paintVine(float x, float y, int len, uint32_t h) {
  float dir = 1.5708f, px = x, py = y;
  for (int k = 0; k < len; k++) {
    h = lookH(h, k);
    dir += (((h >> 3) & 255) / 255.0f - 0.5f) * 0.7f + (1.5708f - dir) * 0.25f;
    float nx = px + cosf(dir) * 7, ny = py + sinf(dir) * 7;
    drawLineF(px, py, nx, ny, rgb565(52, 58, 28), 1.8f * (1 - k / (float)(len + 6)) + 0.5f);
    for (int s = -1; s <= 1; s += 2) {
      if (((h >> (12 + s)) & 3) == 0) continue;
      float a = dir + s * (0.9f + ((h >> 16) & 7) * 0.09f), l = 5.5f + ((h >> 20) & 7) * 0.65f * (1 - k * 0.5f / len);
      float c = cosf(a), n = sinf(a), wd = l * 0.42f;
      float tx = nx + c * l, ty = ny + n * l, mx = nx + c * l * 0.45f, my = ny + n * l * 0.45f;
      int g = 74 + ((h >> 24) & 63);
      float ax[4] = { nx, mx - n * wd, tx, mx }, ay[4] = { ny, my + c * wd, ty, my };
      float bx[4] = { nx, mx + n * wd, tx, mx }, by[4] = { ny, my - c * wd, ty, my };
      fillPolygonF(ax, ay, 4, rgb565(g * 5 / 9, g, g / 4));                 // its two halves, folded along the middle
      fillPolygonF(bx, by, 4, rgb565(g * 3 / 9, g * 7 / 10, g / 5));
    }
    px = nx; py = ny;
  }
}
static void paintRubble(int x, int y, uint32_t h) {                  // broken concrete on the floor
  for (int k = 0; k < 9; k++) {
    h = lookH(h, k);
    float r = 2.5f + ((h >> 4) & 7) * (k < 3 ? 1.0f : 0.45f), cx = x + (int)((h >> 8) % 60) - 30, xs[6], ys[6];
    for (int i = 0; i < 6; i++) {
      float a = i * TWO_PI / 6, rr = r * (0.7f + ((h >> (12 + i)) & 3) * 0.14f);
      xs[i] = cx + cosf(a) * rr; ys[i] = fminf(y - r * 0.6f + sinf(a) * rr, (float)y);
    }
    int c = 92 + (h >> 27);
    fillPolygonF(xs, ys, 6, rgb565(c, c - 4, c - 12));
  }
}

static int roomPipeX = -1;
static bool lookClear(int x0, int x1) {                              // no lift, nothing on the wall
  for (int i = 0; i < liftCount; i++) if (x1 > lifts[i].x0 - 8 && x0 < lifts[i].x1 + 8) return false;
  for (int i = 0; i < ornCount; i++) {
    int hw = orn[i].kind == ORN_NOTICE || orn[i].kind == ORN_VOLTAGE ? 78 : (orn[i].kind == ORN_TUBE ? 24 : (orn[i].kind == ORN_FAN ? 34 : orn[i].r + 18));
    if (x1 > orn[i].x - hw && x0 < orn[i].x + hw) return false;
  }
  return true;
}
// Behind everything: pipes down the wall, cables slung under the ceiling
static void paintRoomExtras() {
  uint32_t h = lookH(rooms[curRoom].seed, 5);
  gfxTagVal = TAG_THING;
  roomPipeX = -1;
  for (int k = 0; k < 7 && roomPipeX < 0; k++) {
    int x = 80 + (int)(lookH(h, k) % 1090);
    if (lookClear(x - 6, x + 46) && abs(x + 20 - signX) > 70) roomPipeX = x;
  }
  if (roomPipeX > 0) {
    int x = roomPipeX;
    pipeV(x, 15, CEIL_Y + 10, ROOM_FLOOR_Y, 96, 104, 112);
    pipeV(x + 22, 9, CEIL_Y + 10, ROOM_FLOOR_Y, 128, 84, 52);          // (copper)
    for (int y = 130; y < ROOM_FLOOR_Y - 20; y += 104) {
      fillRect(x - 5, y, x + 35, y + 4, rgb565(66, 70, 78));             // clamps, bolts
      fillCircle(x - 2, y + 2, 1, rgb565(170, 176, 186));
      fillCircle(x + 34, y + 2, 1, rgb565(170, 176, 186));
      pipeV(x - 2, 19, y + 46, y + 54, 80, 86, 94);                    // a joint's collar
    }
    valveWheel(x + 7.5f, 300 + (int)(h % 5) * 62, 12);
  }
  for (int k = 0; k < 3; k++) {                                       // cables: from bracket to bracket
    int x0 = 40 + k * 400;
    for (int c = 0; c < 4; c++) {
      uint32_t q = lookH(h, 40 + k * 4 + c);
      static const uint16_t cc[4] = { rgb565(26, 26, 30), rgb565(44, 40, 38), rgb565(96, 34, 30), rgb565(34, 48, 78) };
      droop(x0 + c * 3, CEIL_Y + 17, x0 + 400 - c * 4, CEIL_Y + 17, 12 + (q % 26), 2.0f, cc[c]);
    }
    fillRect(x0 - 4, CEIL_Y + 13, x0 + 14, CEIL_Y + 20, rgb565(70, 74, 82));
  }
}
// In front: ivy, rubble
static void paintRoomGrowth() {
  uint32_t h = lookH(rooms[curRoom].seed, 9);
  gfxTagVal = TAG_THING;
  int n = (int)(h % 4);
  for (int k = 0; k < n; k++) {
    uint32_t q = lookH(h, k + 3);
    int x = 60 + (int)(q % 1160);
    if (!lookClear(x - 24, x + 24)) continue;
    for (int s = 0; s < 3; s++) paintVine(x + (s - 1) * 11.0f, CEIL_Y + 6, 10 + (int)((q >> (12 + s * 3)) % 20), lookH(q, s));
  }
  for (int i = 0; i < platCount; i++) {
    const Plat &p = plats[i];
    uint32_t q = lookH(h, 60 + i);
    if (p.y < ROOM_FLOOR_Y && (q & 3) == 0) paintVine(p.x0 + 4 + (int)((q >> 4) % 20), p.y + PLAT_T - 2, 4 + (int)((q >> 10) % 8), q);   // over a ledge's edge
    if ((q >> 16) % 3 == 0 && p.x1 - p.x0 > 160) paintRubble(p.x0 + 50 + (int)((q >> 6) % (uint32_t)(p.x1 - p.x0 - 100)), p.y, q);
  }
}

// ---- lighting the room just painted
static void bakeLab(int kind, bool decks);
static void bakeRoomLook() {
  if (labLookOn()) { bakeLab(curRoom == BAY_ROOM ? -1 : s2Kind[curRoom], true); return; }
  FxLamp l[72];
  FxRect r[MAX_PLATS + 2];
  int n = 0, m = 0;
  bool plain = curRoom >= ROOM_COUNT;
  for (int i = 0; i < platCount && !plain; i++)
    if (plats[i].y < ROOM_FLOOR_Y) r[m++] = { (float)plats[i].x0, (float)plats[i].y, (float)plats[i].x1, (float)plats[i].y + PLAT_T };
  auto add = [&](float x, float y, float z, float rad, float cr, float cg, float cb, bool down) { if (n < 72) l[n++] = { x, y, z, rad, cr, cg, cb, down }; };
  if (plain) {
    if (curRoom == CONTROL_ROOM) {
      for (int x = 90; x < SCREEN_W; x += 180) add(x, CC_CEIL_Y + 4, 70, 430, 0.40f, 0.36f, 0.28f, true);
      add(CONSOLE_X, 560, 40, 190, 0.10f, 0.34f, 0.22f, false);
      add(BAY_X, 520, 40, 200, 0.06f, 0.24f, 0.34f, false);
      add(CC_STORE_X, 540, 40, 210, 0.08f, 0.22f, 0.50f, false);
      add(640, 100, 80, 700, 0.22f, 0.24f, 0.30f, false);
    } else
      for (int k = 0; k < 3; k++) add(255 + k * 400, 112, 80, 640, 0.42f, 0.46f, 0.54f, true);
  } else {
    for (int i = 0; i < rLampCount; i++) {
      const RoomLamp &a = rLamp[i];
      if (a.state) continue;                                         // (dead; or flickering: lit each frame)
      float k = a.under ? 0.62f : 0.72f;
      add(a.x, a.y + 5, a.under ? 48 : 64, a.under ? 330 : 470, lampR * k, lampG * k, lampB * k, true);
    }
    for (int k = 0; k < 4; k++) add(150 + k * 327, ROOM_FLOOR_Y - 70, 150, 430, lampR * 0.13f, lampG * 0.13f, lampB * 0.13f, false);   // (light thrown back up off the wet floor)
    for (int s = 0; s < 2; s++) {                                    // the EXIT lamps
      int lx, ly;
      exitLampAt(s == 1, s ? doorYR : doorYL, lx, ly);
      add(lx + 15, ly + 8, 26, 130, 0.05f, 0.62f, 0.24f, false);
    }
    for (int i = 0; i < ornCount; i++)
      if (orn[i].kind == ORN_TUBE) for (int k = -1; k <= 1; k++) add(orn[i].x, orn[i].y + k * orn[i].r * 0.7f, 30, 190, 0.02f, 0.26f, 0.40f, false);
    for (int i = 0; i < decorCount; i++) {
      const Decor &d = decor[i];
      if (d.kind == DEC_COMPUTER) add(d.x - 8, d.y - 85, 34, 130, 0.06f, 0.46f, 0.18f, false);
      if (d.kind == DEC_TERMINAL) add(d.x, d.y - 114, 34, 150, 0.06f, 0.46f, 0.20f, false);
      if (d.kind == DEC_CRYO) add(d.x, d.y - 76, 30, 120, 0.10f, 0.34f, 0.56f, false);
      if (d.kind == DEC_SERVER2 || d.kind == DEC_SERVER) add(d.x, d.y - 70, 34, 110, 0.08f, 0.18f, 0.40f, false);
    }
    for (int i = 0; i < pitCount; i++)                               // the pits: heat from below
      for (int k = 0; k < 3; k++) add(pits[i][0] + (pits[i][1] - pits[i][0]) * (k + 0.5f) / 3, PLAY_Y1 + 6, 40, 210, 0.34f, 0.09f, 0.02f, false);
  }
  // how shiny everything but the wall is
  fxBands(45, [](void *, int b) {
    static const uint8_t g[10] = { 0, 110, 60, 170, 0, 130, 0, 190, 0, 0 };
    for (int i = b * 24 * FB_W; i < (b + 1) * 24 * FB_W; i++) if (fxTag[i]) fxGloss[i] = g[fxTag[i]];
  }, nullptr);
  if (plain) fxBakeRoom(roomBg, l, n, r, 0, 0.80f, 0.82f, 0.88f);
  else fxBakeRoom(roomBg, l, n, r, m, 0.47f, 0.49f, 0.57f);
}

// ---- each frame: the lights that move
#define MAX_FXL 28
static FxLight fxl[MAX_FXL];
static int fxlN = 0;
static void fxl1(float x, float y, float z, float r, float cr, float cg, float cb) { if (fxlN < MAX_FXL) fxl[fxlN++] = { x, y, z, r, cr, cg, cb }; }
static void gatherLabLights();
static void gatherRoomLights() {
  if (labLookOn()) { gatherLabLights(); return; }
  fxlN = 0;
  bool plain = curRoom >= ROOM_COUNT;
  fxl1(agX + agFacing * 46, feetY() - 96 * myScale, 46, 170, 0.30f, 0.36f, 0.34f);      // the little lamp on his goggles
  if (hurtFlashT > 0 && agState == ST_SHOCK) fxl1(agX, agY - 60, 40, 330, 0.6f, 0.9f, 1.5f);
  if (!plain)
    for (int i = 0; i < rLampCount; i++) {
      if (rLamp[i].state != 2) continue;
      float k = lampFlicker(i) * 0.85f;
      fxl1(rLamp[i].x, rLamp[i].y + 26, 60, rLamp[i].under ? 170 : 165, lampR * k, lampG * k, lampB * k);
    }
  for (int i = 0; i < ornCount && !plain; i++) {
    const Ornament &o = orn[i];
    if (o.kind != ORN_REDLIGHT) continue;
    float period = timeLeft < 60 ? 0.8f : 1.6f, k = 0.5f - 0.5f * cosf(TWO_PI * (clockT + (o.seed % 100) * 0.016f) / period);
    fxl1(o.x, o.y, 34, 230, 1.7f * k, 0.16f * k, 0.10f * k);
  }
  for (int i = 0; i < decorCount; i++) {
    const Decor &d = decor[i];
    if (d.kind == DEC_TV) { float k = 0.5f + 0.5f * fabsf(sinf(clockT * 23) * sinf(clockT * 7.3f)); fxl1(d.x - 6, d.y - 90, 36, 150, 0.42f * k, 0.46f * k, 0.56f * k); }
    if (d.kind == DEC_ROBOT && fmodf(clockT + d.seed * 0.1f, 1.0f) < 0.5f) fxl1(d.x, d.y - 66, 24, 120, 0.9f, 0.5f, 0.08f);
    if (d.kind == DEC_GENERATOR && rooms[curRoom].genOn) { float k = 0.8f + 0.2f * sinf(clockT * 31); fxl1(d.x, d.y - 60, 40, 220, 0.5f * k, 0.42f * k, 0.12f * k); }
  }
  for (int i = 0; i < pitCount && !plain; i++) {
    float k = 0.55f + 0.25f * sinf(clockT * 2.1f + i) + 0.2f * sinf(clockT * 5.7f + i * 2);
    fxl1((pits[i][0] + pits[i][1]) / 2.0f, PLAY_Y1 - 10, 50, 190, 0.8f * k, 0.22f * k, 0.04f * k);
  }
  if (curHazard == HZ_DRONE || curHazard == HZ_CAMDRONE) {
    float r = 0.1f, g = 0.9f, b = 0.3f;
    if (drLight == 1) { r = 1.0f; g = 0.75f; b = 0.1f; }
    if (drLight == 2) { r = 1.4f; g = 0.12f; b = 0.08f; }
    fxl1(drX, drY, 40, 170, r, g, b);
    if (drFlashT > 0) fxl1(drX, drY + 14, 30, 280, 1.8f, 1.3f, 0.5f);
  }
  if (curHazard == HZ_ELECTRIC && elecState != 0)                     // arcs along the floor: blue flashes up the walls
    for (int k = 0; k < (elecState == 2 ? 4 : 1); k++)
      if (fxRnd(0, 3)) fxl1((float)fxRnd(40, SCREEN_W - 40), ROOM_FLOOR_Y - 8, 26, 250, 0.35f, 0.75f, 1.6f);
}

// ---- the big fan: light behind it, blades twisted and shaded, a heavy guard
static float fanSpin(const Ornament &o) { return clockT * (o.kind == ORN_BIGFAN ? 1.5f : 9.0f) * ((o.seed & 1) ? 1 : -1) + o.seed; }
static void drawFanHD(const Ornament &o) {
  const bool big = o.kind == ORN_BIGFAN;
  const float x = o.x + 0.5f, y = o.y + 0.5f, r = o.r, spin = fanSpin(o);
  fillCircle(o.x, o.y, o.r, rgb565(20, 28, 36));
  glowDisc(x, y, r * 1.02f, 150, 205, 235, big ? 0.95f : 0.5f);         // the daylight at the far end of its duct
  if (big) for (int k = 1; k < 4; k++) drawCircle(o.x, o.y, (int)(r * (0.52f + k * 0.12f)), rgb565(60 + k * 8, 84 + k * 8, 98 + k * 8));   // the duct's joints
  const int blades = big ? 6 : 5, N = big ? 8 : 4;
  for (int k = 0; k < blades; k++) {
    float a = spin + k * TWO_PI / blades;
    for (int s = 0; s < N; s++) {                                      // across the blade: it is twisted, so each strip catches the light its own way
      float u0 = s / (float)N, u1 = (s + 1) / (float)N, hub = r * 0.2f, tip = r - 2.5f;
      float h0 = a - 0.16f + 0.32f * u0, h1 = a - 0.16f + 0.32f * u1, t0 = a - 0.34f + 0.56f * u0, t1 = a - 0.34f + 0.56f * u1, md = r * 0.62f;
      float m0 = (h0 + t0) / 2 - 0.03f, m1 = (h1 + t1) / 2 - 0.03f;
      float lit = 0.5f + 0.5f * sinf(a * 1.0f + u0 * 1.9f - 0.6f);
      int c = 16 + (int)(58 * lit * (0.35f + 0.65f * u0));
      float xs[6] = { x + cosf(h0) * hub, x + cosf(m0) * md, x + cosf(t0) * tip, x + cosf(t1) * tip, x + cosf(m1) * md, x + cosf(h1) * hub };
      float ys[6] = { y + sinf(h0) * hub, y + sinf(m0) * md, y + sinf(t0) * tip, y + sinf(t1) * tip, y + sinf(m1) * md, y + sinf(h1) * hub };
      fillPolygonF(xs, ys, 6, rgb565(c, c + 4, c + 10));
    }
    float e = a - 0.34f + 0.56f;                                       // its bright leading edge
    drawLineF(x + cosf(a + 0.16f) * r * 0.2f, y + sinf(a + 0.16f) * r * 0.2f, x + cosf(e) * (r - 2.5f), y + sinf(e) * (r - 2.5f), rgb565(150, 186, 204), big ? 1.6f : 1.0f);
  }
  for (int k = 0; k < 6; k++) { int c = 34 + k * 20; fillCircle((int)(o.x - k * r * 0.012f), (int)(o.y - k * r * 0.014f), (int)(r * (0.25f - k * 0.036f)), rgb565(c, c + 4, c + 12)); }
  if (big) {                                                           // the guard
    for (int g = 1; g <= 4; g++) {
      float gr = r * g / 4.3f + 4;
      for (int k = 0; k < 40; k++) {
        float a = k * TWO_PI / 40, b = a + TWO_PI / 40;
        int c = 62 + (int)(46 * -sinf(a));
        drawLineF(x + cosf(a) * gr, y + sinf(a) * gr, x + cosf(b) * gr, y + sinf(b) * gr, rgb565(c, c + 5, c + 14), 1.8f);
      }
    }
    for (int k = 0; k < 8; k++) {
      float a = k * TWO_PI / 8 + 0.2f, c = cosf(a), s = sinf(a);
      drawLineF(x + c * r * 0.2f, y + s * r * 0.2f, x + c * r, y + s * r, rgb565(48, 53, 62), 4.0f);
      drawLineF(x + c * r * 0.2f - s, y + s * r * 0.2f - 1, x + c * r - s, y + s * r - 1, rgb565(104, 112, 126), 1.2f);
    }
  } else
    for (int k = -3; k <= 3; k++) { float w = sqrtf(1 - k * k / 16.0f) * r; drawLineF(x - w, y + k * r / 4, x + w, y + k * r / 4, rgb565(76, 82, 94), 1.4f); }
}

// ---- in the air: dust turning in the light, embers from the pits, steam, drips
static void drawRoomAir() {
  bool plain = curRoom >= ROOM_COUNT;
  for (int k = 0; k < 90; k++) {
    uint32_t h = lookH(k, curRoom + 900);
    float sp = 5 + (h & 7), x = fmodf((h >> 3) % 1280 + clockT * (sp * 0.7f) * ((h & 1) ? 1 : -1) + sinf(clockT * 0.4f + k) * 16 + 25600, 1280.0f);
    float y = 60 + fmodf((h >> 14) % 620 + clockT * sp * 0.6f + sinf(clockT * 0.7f + k * 2) * 8, 618.0f), e[3], d[2];
    fxLightAt(x, y, e, d);
    float b = (0.4f + 0.6f * fabsf(sinf(clockT * 1.1f + k * 1.3f))) * 0.34f;
    for (int i = 0; i < 3; i++) e[i] = fminf(1.4f, e[i]);
    if (e[0] + e[1] + e[2] > 0.3f) glowDisc(x, y, 1.6f + (h >> 28) * 0.10f, (int)(230 * e[0]), (int)(230 * e[1]), (int)(230 * e[2]), b * 1.9f);
  }
  if (plain) return;
  for (int i = 0; i < pitCount; i++) {                                 // embers
    int w = pits[i][1] - pits[i][0];
    for (int k = 0; k < 9; k++) {
      uint32_t h = lookH(k, i * 31 + curRoom);
      float t = fmodf(clockT * (0.22f + (h & 7) * 0.03f) + (h >> 8 & 255) / 255.0f, 1.0f);
      float x = pits[i][0] + 6 + (h >> 16) % (uint32_t)(w - 12) + sinf(t * 9 + k) * 7, y = PLAY_Y1 - t * (90 + (h >> 5 & 63));
      glowDisc(x, y, 3.2f * (1 - t) + 0.9f, 255, 130, 40, 1 - t * t);
    }
  }
  uint32_t s = lookH(rooms[curRoom].seed, 21);
  if (roomPipeX > 0 && s % 2 == 0) {                                   // steam from a bad joint
    float y0 = 130 + 104 * (1 + (int)(s >> 4) % 3) + 50, x0 = roomPipeX + 15;
    for (int k = 0; k < 11; k++) {
      float t = fmodf(clockT * 0.55f + k / 11.0f, 1.0f);
      fogDisc(x0 + t * 58 + sinf(t * 5 + k) * 4, y0 - t * t * 46, 5 + t * 25, 200, 208, 216, 0.17f * (1 - t) * fminf(1.0f, t * 6));
    }
  }
  for (int k = 0; k < 2; k++) {                                        // water dripping to the floor
    uint32_t h = lookH(s, k);
    float x = 50 + h % 1180, period = 1.7f + (h >> 12 & 3) * 0.6f, t = fmodf(clockT + (h >> 16 & 7), period);
    bool dry = false;
    float land = ROOM_FLOOR_Y;
    for (int i = 0; i < liftCount; i++) if (x > lifts[i].x0 - 4 && x < lifts[i].x1 + 4) dry = true;
    for (int i = 0; i < pitCount; i++) if (x > pits[i][0] - 10 && x < pits[i][1] + 10) dry = true;
    for (int i = 0; i < platCount; i++) if (x >= plats[i].x0 && x <= plats[i].x1 && plats[i].y < land) land = plats[i].y;
    if (dry) continue;
    float y = CEIL_Y + 18 + 0.5f * 900 * t * t, tl = sqrtf((land - CEIL_Y - 18) / 450.0f);
    if (t < tl) drawLineF(x, y - 7, x, y, rgb565(170, 200, 220), 1.2f);
    else if (t < tl + 0.35f) {
      float u = (t - tl) / 0.35f;
      for (int j = -2; j <= 2; j++) if (j) fillCircle((int)(x + j * 9 * u), (int)(land - 2 - 26 * u * (1 - u) * (3 - abs(j))), 1, rgb565(190, 216, 232));
    }
  }
}
// The glow round what is lit, over the room (the bloom pass does the rest)
static void drawRoomGlows() {
  if (curRoom >= ROOM_COUNT) return;
  for (int i = 0; i < rLampCount; i++) {
    const RoomLamp &l = rLamp[i];
    if (l.state == 1) continue;
    float k = l.state == 2 ? lampFlicker(i) : 1.0f;
    if (l.state == 2) fillRect(l.x - l.w + 4, l.y + 1, l.x + l.w - 4, l.y + 4, rgb565((int)(60 + 195 * lampR * k), (int)(60 + 190 * lampG * k), (int)(56 + 190 * lampB * k)));
    glowDisc(l.x, l.y + 3, 34, (int)(255 * lampR), (int)(255 * lampG), (int)(255 * lampB), 0.34f * k);
  }
}
static void drawAgentLit() {                                          // him, lit, with his shadow behind him
  float e[3], d[2];
  bool room = mode == MODE_ROOM;
  if (room) { fxLightAt(agX, feetY() - 80, e, d); for (int i = 0; i < 3; i++) e[i] = fminf(e[i], 1.15f); }
  else fxShaftLightAt(agX, feetY() - 80, e, d);
  fxAgentBox(agX, agY);
  gfxTag = fxMask();
  gfxTagVal = 255;
  gfxMaskOnly = true;
  drawAgentU(shownPose, agX, agY, agFacing, myScale);
  gfxTag = nullptr;
  gfxMaskOnly = false;
  if (room || !inCar(agX)) fxAgentShadow(-clampv(d[0], -1.2f, 1.2f) * 17, 13, 0.50f);
  drawAgentU(shownPose, agX, agY, agFacing, myScale);
  fxAgentShade(e, d, fxl + (room ? 1 : 0), room ? (fxlN > 0 ? fxlN - 1 : 0) : 0, !room && !inCar(agX));   // (not by his own lamp)
}
static void drawLabAir(int kind);
static void finishRoomLook() {                                        // over the room and everyone in it, under the panels
  if (labLookOn()) {
    bool bay = curRoom == BAY_ROOM;
    drawLabAir(bay ? -1 : s2Kind[curRoom]);
    if (fxLevel >= 2) fxMirrorStrip((int)(ROOM_FLOOR_Y * UNIT_K) + 2, FB_H, 0, FB_W, bay ? 2.6f : 2.2f, bay ? 0.7f : 1.15f, TAG_FLOOR, clockT, bay);
    fxBloomFrom = bay ? 850 : 930;
    fxPost((int)(HUD_H * UNIT_K), FB_H);
    fxBloomFrom = 850;
    return;
  }
  drawRoomAir();
  drawRoomGlows();
  if (fxLevel >= 2) fxMirrorStrip((int)(ROOM_FLOOR_Y * UNIT_K) + 1, FB_H, 0, FB_W, 2.6f, 0.95f, TAG_FLOOR, clockT);
  fxPost((int)(HUD_H * UNIT_K), FB_H);
}

// ============================================================ the lift shafts
static int shaftLampState(int L, int side, int k) { uint32_t h = lookH(curShaft * 40 + L * 2 + side, k + 11) % 100; return h < 12 ? 1 : (h < 22 ? 2 : 0); }
// On the bare steel between the doors: pipes, louvres, stencilled numbers, cables
static void paintWallFeature(int side, int L, int fy, bool bay) {
  int x0 = side ? SHAFT_X1 + 8 : 0, x1 = side ? SCREEN_W - 1 : SHAFT_X0 - 9;
  uint32_t h = lookH(curShaft * 40 + L * 2 + side, 3);
  int yb = fy + 40;                                                   // under this level's catwalk (or where it would be)
  if (yb < PLAY_Y1 && yb + 84 > HUD_H) {
    for (int k = 0; k < 3; k++) {                                      // the services along the shaft, level by level
      static const uint8_t c[3][3] = { { 104, 112, 122 }, { 134, 88, 54 }, { 78, 104, 92 } };
      if ((h >> k) & 1) pipeH(x0, x1 + 1, yb + 8 + k * 19, k == 1 ? 8 : 13, c[k][0], c[k][1], c[k][2]);
    }
    for (int x = x0 + 60 + (int)(h % 50); x < x1; x += 170) {
      fillRect(x, yb + 3, x + 7, yb + 62, rgb565(66, 70, 80));
      fillRect(x, yb + 3, x + 1, yb + 62, rgb565(140, 146, 158));
    }
    if (h & 1) valveWheel(x0 + 240 + (int)((h >> 6) % 90), yb + 14, 14);
  }
  if (bay) return;
  int cy = fy - 190;
  if (cy > PLAY_Y1 || fy < HUD_H) return;
  int cx = (x0 + x1) / 2 + (int)((h >> 9) % 80) - 40;
  int kind = (int)((h >> 17) % 3);
  if (kind == 0) {                                                     // the level, stencilled big and worn
    char b[16];
    if (L == SUB_FLOOR) snprintf(b, sizeof(b), "SB");
    else snprintf(b, sizeof(b), "%c%d", shaftLetter(curShaft), L + 1);
    drawVectorTextA(b, cx, cy + 92, 17, 226, 178, 60, 0.42f, 15);
    for (int k = 0; k < 5; k++) {
      float xs[4] = { cx - 130.0f + k * 52, cx - 104.0f + k * 52, cx - 90.0f + k * 52, cx - 116.0f + k * 52 }, ys[4] = { cy + 178.0f, cy + 178.0f, cy + 164.0f, cy + 164.0f };
      blendPolygonF(xs, ys, 4, 226, 178, 60, 0.38f);
    }
  } else if (kind == 1) {                                              // a big louvred vent
    int vx0 = cx - 120, vx1 = cx + 120, vy0 = cy + 22, vy1 = cy + 160;
    blendRect(vx0 - 4, vy0 - 2, vx1 + 9, vy1 + 11, 0, 0, 0, 0.28f);
    solidBlock(vx0 - 8, vy0 - 8, vx1 + 8, vy1 + 8, 104, 110, 120, 0, false);
    fillRect(vx0, vy0, vx1, vy1, rgb565(12, 14, 18));
    for (int y = vy0 + 2; y < vy1 - 8; y += 14)
      for (int s = 0; s < 5; s++) fillRect(vx0 + 2, y + s * 2, vx1 - 2, y + s * 2 + 1, rgb565(168 - s * 28, 174 - s * 28, 184 - s * 28));
    for (int q = 0; q < 4; q++) fillCircle(q & 1 ? vx1 + 3 : vx0 - 4, q & 2 ? vy1 + 3 : vy0 - 4, 2, rgb565(190, 196, 206));
  } else {                                                             // conduits up the wall into a junction box
    for (int k = 0; k < 4; k++) pipeV(cx - 40 + k * 21, 8, cy - 20, cy + 70, 110, 114, 122);
    solidBlock(cx - 58, cy + 66, cx + 58, cy + 150, 118, 124, 134, 0, false);
    bevelPanel(cx - 50, cy + 74, cx + 50, cy + 142, 104, 110, 120);
    hazardBand(cx - 44, cx + 44, cy + 130, cy + 137);
    int tx[3] = { cx, cx + 16, cx - 16 }, ty[3] = { cy + 84, cy + 114, cy + 114 };
    fillPolygon(tx, ty, 3, rgb565(236, 190, 40));
    drawLineF(cx + 3, cy + 92, cx - 3, cy + 102, rgb565(20, 20, 22), 2.2f);
    drawLineF(cx - 3, cy + 102, cx + 3, cy + 102, rgb565(20, 20, 22), 2.2f);
    drawLineF(cx + 3, cy + 102, cx - 3, cy + 112, rgb565(20, 20, 22), 2.2f);
    for (int k = 0; k < 3; k++) droop(cx - 30 + k * 26, cy + 151, cx + 110 + k * 30, cy + 190, 30 + k * 9, 2.4f, k == 1 ? rgb565(120, 36, 30) : rgb565(28, 28, 32));
  }
  for (int k = 0; k < 5; k++) {                                        // rust run down from the seams
    int sx = x0 + 20 + (int)(lookH(h, k) % (uint32_t)(x1 - x0 - 40)), len = 30 + (int)((h >> k) % 60);
    for (int j = 0; j < len; j += 3) blendRect(sx, cy + 12 + j, sx + 2, cy + 14 + j, 126, 62, 26, 0.38f * (1 - j / (float)len));
  }
}
// The shaft scene is drawn: light it (it scrolls, so every frame), then what shines over it
static void lightShaftScene() {
  FxLight w[40], b[60];
  int nw = 0, nb = 0;
  auto screenY = [](int f) { return (int)lroundf(CAR_FLOOR_Y + (f * LEVEL_GAP - carWorldY)); };
  struct Glow { float x, y, k; bool strip; } gl[60];
  int ng = 0;
  for (int L = 0; L <= SUB_FLOOR; L++) {
    int fy = screenY(L);
    if (fy < -260 || fy > 1000) continue;
    for (int side = 0; side < 2; side++) {
      int x0 = side ? SHAFT_X1 : 0, x1 = side ? SCREEN_W - 1 : SHAFT_X0 - 1;
      bool bay = roomOff(curShaft, L, side == 1) >= 0;
      if (bay)
        for (int x = x0 + 50, k = 0; x < x1 - 20; x += 120, k++) {
          int st = shaftLampState(L, side, k);
          float i = st == 1 ? 0.0f : (st == 2 ? shaftFlicker(k + L * 3) : 1.0f);
          if (nb < 56 && i > 0) b[nb++] = { x + 9.0f, fy - CORR_H + 16.0f, 40, 180, 0.72f * i, 0.60f * i, 0.42f * i };
          if (ng < 60) gl[ng++] = { x + 9.0f, fy - CORR_H + 2.5f, i, true };
        }
      for (int k = 0; k < 2; k++) {                                    // floodlights on the steel
        float x = x0 + 140.0f + k * 300, y = fy + (bay ? 30.0f : -176.0f);
        int st = shaftLampState(L, side, 20 + k);
        float i = st == 1 ? 0.0f : (st == 2 ? shaftFlicker(k + L * 5 + 9) : 1.0f);
        if (nw < 36 && i > 0) w[nw++] = { x, y + 16, 40, bay ? 190.0f : 290.0f, 0.50f * i, 0.55f * i, 0.62f * i };
        if (ng < 60) gl[ng++] = { x, y, i, false };
      }
    }
  }
  float hum = carHum();    // the car's own light, spilling out
  if (nb < 60) b[nb++] = { (SHAFT_X0 + SHAFT_X1) / 2.0f, CAR_FLOOR_Y - 150.0f, 40, 210, 0.62f * hum, 0.62f * hum, 0.56f * hum };
  if (nw < 40) w[nw++] = { (SHAFT_X0 + SHAFT_X1) / 2.0f, CAR_FLOOR_Y - 90.0f, 40, 210, 0.34f * hum, 0.33f * hum, 0.28f * hum };
  int w0 = (int)lroundf(carWorldY) - CAR_FLOOR_Y;
  fxLightShaft(w, nw, b, nb, (int)(PANEL_Y * UNIT_K), (int)(w0 * UNIT_K) & 0xffff, carBlur);
  for (int i = 0; i < ng; i++) {
    float k = gl[i].k;
    if (gl[i].y < HUD_H - 40 || gl[i].y > PANEL_Y + 40) continue;
    int x = (int)gl[i].x, y = (int)gl[i].y;
    if (gl[i].strip) {
      fillRect(x - 9, y - 2, x + 9, y + 1, rgb565((int)(60 + 195 * k), (int)(56 + 176 * k), (int)(50 + 130 * k)));
      glowDisc(x, y + 2, 30, 255, 210, 140, 0.36f * k);
      float tx[4] = { x - 8.0f, x + 8.0f, x + 46.0f, x - 46.0f }, ty[4] = { y + 2.0f, y + 2.0f, y + 168.0f, y + 168.0f };
      if (k > 0.2f) blendPolygonF(tx, ty, 4, 255, 216, 156, 0.045f * k);
    } else {                                                           // a bulkhead light: its housing, glass, cage
      fillCircle(x, y, 13, rgb565(50, 54, 62));
      fillCircle(x, y - 1, 11, rgb565(110, 116, 126));
      fillCircle(x, y, 8, rgb565((int)(60 + 180 * k), (int)(64 + 186 * k), (int)(70 + 185 * k)));
      drawLineF(x - 11, y, x + 11, y, rgb565(60, 64, 72), 1.8f);
      drawLineF(x, y - 11, x, y + 11, rgb565(60, 64, 72), 1.8f);
      glowDisc(x, y, 46, 205, 228, 255, 0.40f * k);
    }
  }
  for (int L = 0; L <= SUB_FLOOR; L++)                                 // the EXIT lamps, shining again
    for (int side = 0; side < 2; side++) {
      int fy = screenY(L), top = fy - CAT_DOOR_H;
      if (roomOff(curShaft, L, side == 1) < 0 || top < HUD_H || top - 20 > PANEL_Y) continue;
      int lx = side ? SCREEN_W - 36 : 6;
      fillRect(lx + 3, top - 17, lx + 27, top - 9, rgb565(70, 235, 120));
      glowDisc(lx + 15, top - 13, 60, 40, 220, 100, 0.30f);
    }
  bool m = carMoving;
  fillRect(SHAFT_X0 + 55, CAR_FLOOR_Y + 5, SHAFT_X0 + 64, CAR_FLOOR_Y + 8, m ? rgb565(255, 170, 40) : rgb565(80, 230, 120));
  glowDisc(SHAFT_X0 + 60, CAR_FLOOR_Y + 6, 16, m ? 255 : 80, m ? 170 : 230, m ? 40 : 120, 0.5f);
}
static void finishLabShaft();
static void finishShaftLook() {
  if (stage == 2) { finishLabShaft(); return; }
  for (int L = 0; L <= SUB_FLOOR && fxLevel >= 2; L++) {                // the decks, polished by years of boots
    int fy = (int)lroundf(CAR_FLOOR_Y + (L * LEVEL_GAP - carWorldY));
    if (fy < HUD_H + 30 || fy > PANEL_Y - 16) continue;
    for (int side = 0; side < 2; side++)
      if (roomOff(curShaft, L, side == 1) >= 0)
        fxMirrorStrip((int)(fy * UNIT_K) + 3, (int)(fy * UNIT_K) + 21, side ? (int)(SHAFT_X1 * UNIT_K) : 0, side ? FB_W : (int)(SHAFT_X0 * UNIT_K), 5.0f, 0.75f, TAG_BAY, 0);
  }
  for (int k = 0; k < 50; k++) {                                       // dust, drifting up the shaft's draught
    uint32_t h = lookH(k, 77);
    float x = fmodf((h & 2047) + sinf(clockT * 0.5f + k) * 18 + 1280, 1280.0f), e[3], d[2];
    float y = HUD_H + fmodf((h >> 11) % 460 + clockT * (4 + (h >> 28)) - carWorldY + 46000, 455.0f);
    fxShaftLightAt(x, y, e, d);
    if (e[0] > 0.12f) glowDisc(x, y, 1.9f, (int)(230 * fminf(1.0f, e[0])), (int)(230 * fminf(1.0f, e[1])), (int)(230 * fminf(1.0f, e[2])), 0.5f);
  }
  fxPost((int)(HUD_H * UNIT_K), (int)(PANEL_Y * UNIT_K));
}
