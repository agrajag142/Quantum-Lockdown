// scene_look.h - the title, the launches and landings, the QUANTUMLOOP ride with GRAPHICS: ENHANCED
// (part of game.cpp, just before gameFrame)
//
// A launch or a landing is drawn at whatever size it is shown (beside the game, or filling the screen behind the
// title and the end of the game). Each has two pictures, lit once as it starts: as it is, and lit by the fire.
// Each frame mixes the two by how bright the fire is, then draws what moves and the fire and smoke (fx.cpp's puffs).

static uint32_t sceneA[FB_W * FB_H], sceneB[FB_W * FB_H];
static int sceneKey = -1;                                   // (which scene the two pictures are)
static bool sceneHD() { return fxOn; }
static float sX(float x) { return lsOX + x * lsK; }
static float sY(float y) { return lsOY + y * lsK; }
static void sceneBox(int &x0, int &y0, int &x1, int &y1) {  // the pixels the scene covers
  x0 = clampv((int)lsOX, 0, FB_W); x1 = clampv((int)(lsOX + LS_SIZE * lsK + 0.5f), 0, FB_W);
  y0 = clampv((int)lsOY, 0, FB_H); y1 = clampv((int)(lsOY + LS_SIZE * lsK + 0.5f), 0, FB_H);
}
static FxLamp sLamp(float x, float y, float z, float r, float cr, float cg, float cb, bool down = false) {   // (in the scene's 720 x 720)
  const float k = lsK / UNIT_K;
  return { sX(x) / UNIT_K, sY(y) / UNIT_K, z * k, r * k, cr, cg, cb, down };
}
static void sceneGloss(uint8_t g) {
  for (int i = 0; i < FB_W * FB_H; i++) { fxGloss[i] = g; if (fxTag[i] == TAG_WALL) fxHeight[i] = (int16_t)(fxNoise[(i / FB_W & 511) << 9 | (i % FB_W & 511)] * 0.34f); }
}
// The pictures use the lighting's own notes on the room he is in: put them back
static void sceneRestore() {
  if (onTitle || gameOver != END_NONE) return;
  if (escSceneOn()) {
    if (scene != SC_VOSS_ESCAPE) return;
    if (sceneT < VE_BAY - 0.15f) paintVossRoomFor(false);
    else paintBayFor();
  } else if (mode == MODE_ROOM && scene != SC_RIDE) paintRoom();
  gfxTarget = g_frame;
  gfxClipAll();
}

// ---- the bottom of the silo
static void paintSiloHD() {
  gfxTagVal = TAG_WALL;
  lsSiloBase(0);
  gfxTagVal = TAG_THING;
  for (int s = 0; s < 2; s++)                               // the work platforms round the wall, folded back; their rails
    for (int l = 0; l < 2; l++) {
      int x0 = s ? 566 : 0, x1 = s ? 719 : 154, y = 150 + l * 330;
      if (!s && l) continue;                                 // (the site's sign is there)
      lsRect(x0, y, x1, y + 12, rgb565(112, 116, 124));
      lsRect(x0, y, x1, y + 2, rgb565(176, 180, 188));
      for (int x = x0 + 6; x < x1; x += 14) lsRect(x, y + 5, x + 6, y + 9, rgb565(50, 54, 60));
      lsRect(x0, y - 44, x1, y - 41, rgb565(214, 170, 40));
      for (int x = x0 + 4; x < x1; x += 28) lsRect(x, y - 44, x + 2, y, rgb565(180, 142, 34));
    }
  for (int i = 0; i < 5; i++) {                              // cable runs, clipped to the wall
    int x = 196 + i * 7;
    lsRect(x, 0, x + 4, 609, i == 2 ? rgb565(120, 44, 36) : rgb565(34, 36, 42));
  }
  for (int y = 40; y < 600; y += 90) lsRect(190, y, 236, y + 6, rgb565(98, 102, 110));
  gfxTagVal = TAG_LAMP;
  for (int s = 0; s < 2; s++) lsRect(s ? 486 : 206, 40, s ? 516 : 236, 46, rgb565(255, 244, 214));
}
// ---- above ground
static void paintSiloTopHD() {
  gfxTagVal = TAG_LAMP;                                      // (the sky shines by itself)
  lsSiloTop();
  gfxTagVal = TAG_THING;
  for (int b = 0; b < 3; b++) {                              // blockhouses, their lit slits
    static const int bx[3] = { 14, 590, 654 }, bw[3] = { 96, 54, 60 }, bh[3] = { 44, 58, 34 };
    int y0 = LS_GROUND - bh[b];
    lsRect(bx[b], y0, bx[b] + bw[b], LS_GROUND, rgb565(74, 76, 80));
    lsRect(bx[b] - 3, y0 - 5, bx[b] + bw[b] + 3, y0, rgb565(104, 106, 112));
    gfxTagVal = TAG_LAMP;
    for (int x = bx[b] + 8; x < bx[b] + bw[b] - 10; x += 16) lsRect(x, y0 + 12, x + 8, y0 + 16, rgb565(255, 214, 130));
    gfxTagVal = TAG_THING;
  }
  lsLine(62, LS_GROUND - 49, 62, LS_GROUND - 88, rgb565(120, 124, 132), true);   // a radar dish
  int dx[4] = { 44, 84, 76, 56 }, dy[4] = { LS_GROUND - 104, LS_GROUND - 92, LS_GROUND - 82, LS_GROUND - 86 };
  lsPoly(dx, dy, 4, rgb565(150, 154, 162));
  for (int s = 0; s < 2; s++) {                              // the floodlights' heads, on
    int mx = s ? 640 : 80;
    gfxTagVal = TAG_LAMP;
    lsRect(mx - 13, LS_GROUND - 157, mx + 13, LS_GROUND - 151, rgb565(255, 244, 210));
    gfxTagVal = TAG_THING;
  }
}
// ---- the city: whole, or after
static void paintCityHD(bool ruined) {
  const int G = LS_GROUND;
  gfxTagVal = TAG_LAMP;
  for (int y = 0; y < G; y += 2) {
    float k = y / (float)G, h = k * k * k;
    if (!ruined) lsRect(0, y, 719, y + 1, rgb565((int)(7 + 14 * k + 62 * h), (int)(10 + 18 * k + 34 * h), (int)(30 + 40 * k + 30 * h)));
    else lsRect(0, y, 719, y + 1, rgb565((int)(30 + 60 * k + 120 * h), (int)(12 + 22 * k + 48 * h), (int)(12 + 8 * k + 10 * h)));
  }
  uint32_t h = lookH(landCity[ldSite], 99);
  if (!ruined) {
    for (int s = 0; s < 150; s++) { uint32_t q = lookH(s, 4); int b = 70 + (q >> 20) % 150; lsRect(q % 720, (q >> 10) % 340, q % 720, (q >> 10) % 340, rgb565(b, b, b + 20)); }
    lsCircle(590, 250, 24, rgb565(236, 236, 220));           // the moon
    lsCircle(582, 245, 5, rgb565(212, 212, 198));
    lsCircle(598, 257, 7, rgb565(216, 216, 202));
  }
  for (int layer = 0; layer < 2; layer++)                    // the city behind: two rows, hazier the further
    for (int x = -10, i = 0; x < 720; i++) {
      uint32_t q = lookH(h + layer * 500, i);
      int w = 22 + (q & 31), d = abs(x - LD_GZ), t = (layer ? 60 : 110) + (int)((q >> 6) % 110) + (d < 220 ? (220 - d) / 2 : 0);
      if (ruined) t = t * (layer ? 2 : 3) / 5;
      uint16_t c = ruined ? (layer ? rgb565(52, 26, 20) : rgb565(78, 36, 24)) : (layer ? rgb565(24, 28, 50) : rgb565(34, 38, 66));
      lsRect(x, G - t, x + w, G, c);
      if (!ruined) {
        for (int y = G - t + 6; y < G - 6; y += 7)
          for (int xx = x + 3; xx < x + w - 3; xx += 6) if (lookH(xx * 7 + layer, y + i) % 100 < 26) lsRect(xx, y, xx + 2, y + 2, layer ? rgb565(214, 170, 96) : rgb565(150, 126, 92));
      }
      x += w + 1 + (q >> 28) % 5;
    }
  // the near buildings
  for (int i = 0; i < ldBuildings; i++) {
    int x0 = ldBX[i], w = ldBW[i], ht = ldBH[i], x1 = x0 + w;
    uint32_t q = lookH(h, i + 40);
    static const uint8_t tone[5][3] = { { 86, 92, 112 }, { 104, 94, 88 }, { 76, 88, 100 }, { 112, 104, 96 }, { 84, 82, 98 } };
    const uint8_t *tc = tone[q % 5];
    gfxTagVal = TAG_THING;
    if (!ruined) {
      lsRect(x0, G - ht, x1, G, rgb565(tc[0], tc[1], tc[2]));
      lsRect(x0 - 2, G - ht - 3, x1 + 2, G - ht, rgb565(tc[0] + 34, tc[1] + 34, tc[2] + 34));
      if ((q >> 8) % 3 == 0) {                               // set back at the top
        lsRect(x0 + w / 4, G - ht - 26, x1 - w / 4, G - ht - 3, rgb565(tc[0] - 10, tc[1] - 10, tc[2] - 10));
        lsRect(x0 + w / 4 - 2, G - ht - 28, x1 - w / 4 + 2, G - ht - 26, rgb565(tc[0] + 24, tc[1] + 24, tc[2] + 24));
      } else if ((q >> 8) % 3 == 1) {                        // a water tank
        lsRect(x0 + w / 2 - 9, G - ht - 22, x0 + w / 2 + 7, G - ht - 8, rgb565(98, 72, 54));
        int tx[3] = { x0 + w / 2 - 11, x0 + w / 2 + 9, x0 + w / 2 - 1 }, ty[3] = { G - ht - 22, G - ht - 22, G - ht - 30 };
        lsPoly(tx, ty, 3, rgb565(78, 58, 46));
        lsRect(x0 + w / 2 - 7, G - ht - 8, x0 + w / 2 - 6, G - ht - 3, rgb565(60, 60, 64));
        lsRect(x0 + w / 2 + 3, G - ht - 8, x0 + w / 2 + 4, G - ht - 3, rgb565(60, 60, 64));
      }
      if (i % 3 == 0) lsRect(x0 + w / 2, G - ht - 50, x0 + w / 2 + 1, G - ht - 3, rgb565(120, 124, 136));
      for (int x = x0 + 4; x < x1; x += 11) lsRect(x - 2, G - ht + 4, x - 2, G - 1, rgb565(tc[0] - 24, tc[1] - 24, tc[2] - 20));   // its piers
      for (int y = G - ht + 9; y < G - 12; y += 12)
        for (int x = x0 + 5; x < x1 - 6; x += 11) {
          uint32_t u = lookH(x * 31 + i, y);
          bool lit = u % 100 < 40;
          gfxTagVal = lit ? TAG_LAMP : TAG_THING;
          lsRect(x, y, x + 5, y + 6, !lit ? rgb565(26, 32, 48) : (u >> 9) % 5 == 0 ? rgb565(186, 214, 255) : rgb565(255, 206 + (u >> 12) % 30, 118));
        }
      gfxTagVal = TAG_LAMP;                                  // shops along the street
      for (int x = x0 + 4; x < x1 - 8; x += 16) if (lookH(x, i) % 3) lsRect(x, G - 9, x + 10, G - 3, (lookH(x, i) >> 9) % 4 == 0 ? rgb565(255, 90, 130) : (lookH(x, i) >> 9) % 4 == 1 ? rgb565(90, 210, 255) : rgb565(255, 224, 160));
    } else {
      int top = G - ht * 2 / 5, xs[12], ys[12], n = 0;         // a broken shell: its floors showing, steel sticking out
      for (int k = 0; k < 8; k++) { xs[n] = x0 + w * k / 7; ys[n++] = top + (int)(lookH(q, k) % 34); }
      xs[n] = x1; ys[n++] = G; xs[n] = x0; ys[n++] = G;
      lsPoly(xs, ys, n, rgb565(62, 46, 42));
      for (int y = top + 36; y < G - 8; y += 14) {
        lsRect(x0 + 2, y, x1 - 2, y + 2, rgb565(96, 72, 62));
        for (int x = x0 + 5; x < x1 - 7; x += 11) if (lookH(x, y) % 4) lsRect(x, y + 4, x + 6, y + 11, lookH(x, y) % 9 == 1 ? rgb565(255, 130, 40) : rgb565(18, 12, 12));
      }
      for (int k = 0; k < 4; k++) { int bx = x0 + 4 + (int)(lookH(q, k + 20) % (uint32_t)(w - 6)); lsLine(bx, top + 26, bx + (int)(lookH(q, k + 30) % 15) - 7, top - 6 - (int)(lookH(q, k + 9) % 12), rgb565(88, 66, 58), false); }
    }
  }
  gfxTagVal = TAG_FLOOR;                                     // the street, the river
  lsRect(0, G, 719, 719, ruined ? rgb565(48, 34, 30) : rgb565(44, 48, 58));
  lsRect(0, G, 719, G + 3, ruined ? rgb565(80, 56, 46) : rgb565(92, 96, 108));
  for (int x = 6; x < 720; x += 40) lsRect(x, G + 16, x + 18, G + 18, ruined ? rgb565(60, 44, 38) : rgb565(170, 164, 120));
  gfxTagVal = TAG_THING;
  if (ruined)
    for (int k = 0; k < 60; k++) {                           // rubble
      uint32_t q = lookH(k, 71);
      int x = q % 720, r = 3 + (q >> 12) % 9, xs[5], ys[5];
      for (int i = 0; i < 5; i++) { float a = i * 1.2566f + k; xs[i] = x + (int)(cosf(a) * r * 1.4f); ys[i] = G + 2 + (int)(fminf(0.2f, sinf(a)) * r); }
      lsPoly(xs, ys, 5, rgb565(70 + (q >> 20) % 30, 54, 48));
    }
  else
    for (int x = 28; x < 720; x += 60) {                     // the street lamps
      lsRect(x, G - 26, x + 1, G + 2, rgb565(90, 94, 104));
      gfxTagVal = TAG_LAMP;
      lsRect(x - 5, G - 28, x + 6, G - 26, rgb565(255, 226, 160));
      gfxTagVal = TAG_THING;
    }
}

static void sceneBegin(uint32_t *pic) {
  labTagsOn();
  gfxTarget = pic;
  gfxClipAll();
}
static void sceneDone(uint8_t gloss) {
  gfxTag = nullptr;
  gfxTarget = g_frame;
  sceneGloss(gloss);
}
static void bakeScene() {                                    // the two pictures for the scene that's on
  const int which = lsKind == 1 ? 100 + landCity[ldSite] : (lsScene == 3 ? 40 : 20) + launchSite;
  const int key = which * 4 + (lsNoNames ? 2 : 0) + (lsK > 1 ? 1 : 0) + (int)lsOY * 100000;
  if (key == sceneKey) return;
  sceneKey = key;
  FxLamp l[24];
  int n = 0;
  if (lsKind == 1) {
    sceneBegin(sceneA);
    paintCityHD(false);
    sceneDone(120);
    for (int x = 28; x < 720; x += 60) l[n++] = sLamp((float)x, LS_GROUND - 22, 30, 78, 0.62f, 0.46f, 0.22f);
    l[n++] = sLamp(590, 120, 260, 900, 0.16f, 0.18f, 0.26f);
    fxBakeRoom(sceneA, l, n, nullptr, 0, 0.44f, 0.48f, 0.66f);
    sceneBegin(sceneB);
    paintCityHD(true);
    sceneDone(60);
    n = 0;
    l[n++] = sLamp(LD_GZ, 250, 150, 640, 1.5f, 0.66f, 0.22f);
    for (int k = 0; k < 5; k++) l[n++] = sLamp(70.0f + k * 145, LS_GROUND - 40, 40, 150, 0.75f, 0.28f, 0.06f);
    fxBakeRoom(sceneB, l, n, nullptr, 0, 0.46f, 0.34f, 0.32f);
  } else {
    const bool top = lsScene == 3;
    sceneBegin(sceneA);
    if (top) paintSiloTopHD(); else paintSiloHD();
    sceneDone(top ? 50 : 110);
    if (top) {
      for (int s = 0; s < 2; s++) l[n++] = sLamp(s ? 640.0f : 80.0f, LS_GROUND - 150, 60, 330, 0.62f, 0.62f, 0.56f, true);
      l[n++] = sLamp(360, LS_GROUND - 30, 60, 220, 0.26f, 0.20f, 0.12f);
      fxBakeRoom(sceneA, l, n, nullptr, 0, 0.62f, 0.66f, 0.84f);
      n = 0;
      l[n++] = sLamp(360, LS_GROUND - 50, 70, 620, 2.4f, 1.25f, 0.42f);
      memcpy(sceneB, sceneA, sizeof(sceneB));
      fxBakeRoom(sceneB, l, n, nullptr, 0, 0.72f, 0.66f, 0.74f, true);
    } else {
      for (int s = 0; s < 2; s++) l[n++] = sLamp(s ? 501.0f : 221.0f, 50, 70, 560, 0.62f, 0.60f, 0.52f, true);
      l[n++] = sLamp(360, 560, 120, 420, 0.16f, 0.17f, 0.20f);
      fxBakeRoom(sceneA, l, n, nullptr, 0, 0.50f, 0.52f, 0.60f);
      n = 0;
      l[n++] = sLamp(360, 640, 110, 860, 2.3f, 1.05f, 0.30f);
      l[n++] = sLamp(360, 600, 60, 330, 0.9f, 0.6f, 0.3f);
      memcpy(sceneB, sceneA, sizeof(sceneB));
      fxBakeRoom(sceneB, l, n, nullptr, 0, 0.52f, 0.40f, 0.36f, true);
    }
  }
  sceneRestore();
}

// ---- the missile: round, lit from its own flame. (x, y): its nozzle; ang: degrees
static uint16_t mTone(int r, int g, int b, float u, float fire, float along) {   // u: -1..1 across it; along: 0 at its tail
  float n = sqrtf(fmaxf(0.0f, 1 - u * u)), k = 0.30f + 0.60f * fmaxf(0.0f, n * 0.75f - u * 0.45f), f = fire * (1 - along) * (1 - along) * (0.30f + 0.30f * n);
  float sp = u > -0.52f && u < -0.34f ? 34.0f : 0;
  return rgb565((int)(r * k + sp + r * f), (int)(g * k + sp + g * f * 0.52f), (int)(b * k + sp * 1.1f + b * f * 0.16f));
}
static void missileHD(float x, float y, float ang, float sc, float fire) {
  float a = ang * 0.017453293f, c = cosf(a), sn = sinf(a);
  auto quad = [&](float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint16_t col) {
    float px[4] = { x0, x1, x2, x3 }, py[4] = { y0, y1, y2, y3 }, qx[4], qy[4];
    for (int i = 0; i < 4; i++) { qx[i] = sX(x + (px[i] * c - py[i] * sn) * sc); qy[i] = sY(y + (px[i] * sn + py[i] * c) * sc); }
    pxPoly(qx, qy, 4, c32(col));
  };
  if (sc < 0.2f) { lsCircle(x, y, 2, rgb565(255, 244, 220)); return; }
  const int N = 14;
  for (int s = -1; s <= 1; s += 2) {                          // the fins, at the sides, then the one facing us
    quad(s * 9.0f, -30, s * 22.0f, -7, s * 22.0f, 5, s * 9.0f, -1, s < 0 ? rgb565(112 + (int)(110 * fire), 118 + (int)(40 * fire), 130) : rgb565(62 + (int)(130 * fire), 66 + (int)(50 * fire), 76));
  }
  auto ring = [&](float y0, float w0, float y1, float w1, int r, int g, int b) {   // a length of it, tail end first
    const int M = (int)clampv((y0 - y1) / 14.0f + 1, 1.0f, 8.0f);
    for (int m = 0; m < M; m++) {
      float ya = y0 + (y1 - y0) * m / M, yb = y0 + (y1 - y0) * (m + 1) / M, wa = w0 + (w1 - w0) * m / M, wb = w0 + (w1 - w0) * (m + 1) / M, al = clampv(-(ya + yb) / 2 / 110, 0.0f, 1.0f);
      for (int i = 0; i < N; i++) {
        float u0 = i * 2.0f / N - 1, u1 = (i + 1) * 2.0f / N - 1 + 0.02f;
        quad(u0 * wa, ya, u1 * wa, ya, u1 * wb, yb, u0 * wb, yb, mTone(r, g, b, (u0 + u1) / 2, fire, al));
      }
    }
  };
  ring(5, 7.5f, -3, 5.0f, 90, 84, 80);                         // the nozzle
  ring(-2, 10, -30, 10, 236, 238, 242);
  ring(-30, 10, -38, 10, 40, 42, 48);
  ring(-38, 10, -72, 10, 236, 238, 242);
  ring(-72, 10, -80, 10, 40, 42, 48);
  ring(-80, 10, -98, 10, 236, 238, 242);
  ring(-98, 10, -101, 10, 180, 184, 190);
  ring(-101, 10, -112, 7.4f, 214, 44, 34);
  ring(-112, 7.4f, -121, 3.6f, 214, 44, 34);
  ring(-121, 3.6f, -127, 0.4f, 224, 60, 46);
  quad(-1.4f, -34, 1.4f, -34, 1.4f, 6, -1.4f, 4, rgb565(140 + (int)(100 * fire), 146 + (int)(40 * fire), 156));
  quad(-3, -60, 3, -60, 3, -48, -3, -48, rgb565(190, 40, 34));   // a mark on its side
}

// ---- a launch
struct TrailP { float x, y, t; };
static TrailP lsTrail[96];
static int lsTrailN = 0;
static void drawSiloSceneHD(float t, int x0, int y0, int x1, int y1) {
  const bool burning = t >= 1.0f;
  float fire = !burning ? 0 : (t < 1.25f ? 1.0f : 0.80f + 0.14f * sinf(t * 31) + 0.08f * sinf(t * 53));
  fxMix(sceneA, sceneB, fire, x0, y0, x1, y1);
  int ox = 0, oy = 0;
  if (burning) { int amt = (t < 1.6f) ? 7 : 4; ox = lsRand(-amt, amt + 1); oy = lsRand(-amt, amt + 1); }
  const float rise = (t > 1.5f) ? 34.0f * (t - 1.5f) * (t - 1.5f) : 0, by = 430 - rise + oy, K = lsK;
  // the beacons, turning
  for (int s = 0; s < 2; s++) {
    float bx = s ? 552 : 168, c = cosf(t * 7 + s * 3.1f), g = c > 0 ? c : 0;
    lsCircle(bx, 224, 10, rgb565((int)(110 + 145 * g), (int)(20 + 60 * g), 16));
    fxPuffsClear();
    glowDisc(sX(bx) / UNIT_K, sY(224) / UNIT_K, 90 * K / UNIT_K, 255, 40, 24, 0.55f * g);
    glowDisc(sX(bx + sinf(t * 7 + s * 3.1f) * 130) / UNIT_K, sY(250) / UNIT_K, 120 * K / UNIT_K, 255, 40, 24, 0.22f * g);
  }
  // what's behind the missile: smoke boiling up the walls, venting
  fxPuffsClear();
  if (!burning)
    for (int k = 0; k < 14; k++) {
      float u = fmodf(t * 0.8f + k * 0.071f, 1.0f), sd = k & 1 ? 1.0f : -1.0f;
      fxPuffSmoke(sX(360 + sd * (112 + u * 120)), sY(300 + (k % 3) * 60 + u * u * 70), (10 + 40 * u) * K, 210, 216, 226, 0.42f * (1 - u) * fminf(1.0f, u * 8));
    }
  else {
    float grow = fminf(1.0f, (t - 1.0f) / 2.2f);
    for (int k = 0; k < 34; k++) {                            // out along the trench, up the walls, rolling back
      uint32_t h = lookH(k, 12);
      float u = fmodf((t - 1.0f) * (0.42f + (h & 7) * 0.03f) + (h >> 8 & 255) / 255.0f, 1.0f), sd = k & 1 ? 1.0f : -1.0f;
      if ((t - 1.0f) * 0.5f < (h >> 8 & 255) / 255.0f * 0.4f) continue;
      float x = 360 + sd * (70 + u * 330) + sinf(t * 2 + k) * 14, y = 650 - u * u * (200 + (h >> 16 & 127)) * grow, r = (26 + 74 * u) * K, hot = (1 - u) * (1 - u);
      fxPuffSmoke(sX(x), sY(y), r, 70 + 170 * hot + 40 * (1 - u), 56 + 84 * hot, 52 + 14 * hot, 0.62f * (1 - u * 0.7f));
      fxPuffGlow(sX(x), sY(y + 8), r * 0.9f, 255, 120, 26, 0.50f * hot);
    }
  }
  fxPuffsDraw(x0, y0, x1, y1, t);
  // the umbilicals
  for (int c2 = 0; c2 < 2; c2++) {
    float wx = c2 ? 610 : 110, wy = c2 ? 190 : 300, mx = c2 ? 470 : 250, my = by - (c2 ? 360 : 240), k = burning ? fminf((t - 1.0f) / 0.6f, 1.0f) : 0;
    float ex = burning ? wx + (mx - wx) * (1 - k) * 0.6f : mx + ox, ey = burning ? wy + 40 + 160 * k : my, px = wx, py = wy;
    for (int i = 1; i <= 16; i++) {
      float u = i / 16.0f, qx = wx + (ex - wx) * u, qy = wy + (ey - wy) * u + 46 * 4 * u * (1 - u) * (1 - k * 0.8f);
      pxLine(sX(px), sY(py), sX(qx), sY(qy), 7 * K, c32(rgb565(24, 24, 28)));
      pxLine(sX(px) - K, sY(py) - 2 * K, sX(qx) - K, sY(qy) - 2 * K, 1.6f * K, c32(rgb565(86, 88, 98)));
      px = qx; py = qy;
    }
  }
  // the missile's base, close up: round, panelled, lit from below
  const float bx0 = 250.0f + ox, bw = 220;
  auto col = [&](float xa, float xb, float ya, float yb, int r, int g, int b, float u) {   // a strip of it, shaded down its length
    const int M = 9;
    for (int m = 0; m < M; m++) {
      float a = ya + (yb - ya) * m / M, e = ya + (yb - ya) * (m + 1) / M, al = clampv((by - (a + e) / 2) / 420, 0.0f, 1.0f);
      pxRect((int)lroundf(sX(xa)), (int)lroundf(sY(a)), (int)lroundf(sX(xb)) - 1, (int)lroundf(sY(e)) - 1, c32(mTone(r, g, b, u, fire, al)));
    }
  };
  for (int s = 0; s < 2; s++) {                                // the side fins, in slices
    for (int i = 0; i < 6; i++) {
      float u0 = i / 6.0f, u1 = (i + 1) / 6.0f, X0 = s ? bx0 + bw + 80 * u0 : bx0 - 80 * u0, X1 = s ? bx0 + bw + 80 * u1 : bx0 - 80 * u1;
      float px[4] = { sX(X0), sX(X1), sX(X1), sX(X0) }, py[4] = { sY(by - 190 + 130 * u0), sY(by - 190 + 130 * u1), sY(by + 10 + 30 * u1), sY(by + 10 + 30 * u0) };
      int v = (s ? 62 : 104) - i * 5;
      pxPoly(px, py, 4, c32(rgb565((int)(v + v * 1.5f * fire), (int)(v + 4 + v * 0.7f * fire), (int)(v + 12 + v * 0.2f * fire))));
    }
  }
  const int N = 44;
  for (int i = 0; i < N; i++) {
    float u = (i + 0.5f) * 2 / N - 1, xa = bx0 + bw * i / N, xb = bx0 + bw * (i + 1) / N;
    col(xa, xb, 0, by, 230, 232, 238, u);
    for (int b = 0; b < 3; b++) {                              // the roll pattern
      float ya = by - 120 - b * 170;
      if (i < N / 2) col(xa, xb, fmaxf(0, ya - 60), fmaxf(0, ya), 36, 38, 44, u);
      else col(xa, xb, fmaxf(0, ya - 230), fmaxf(0, ya - 170), 36, 38, 44, u);
    }
  }
  for (float y = by - 40; y > 0; y -= 85) {                     // its seams, bent round it, with rivets
    float py = 0, pxx = 0;
    for (int i = 0; i <= 16; i++) {
      float u = i / 8.0f - 1, x = bx0 + bw * (u + 1) / 2, yy = y + 9 * sqrtf(fmaxf(0.0f, 1 - u * u));
      if (i) pxLine(sX(pxx), sY(py), sX(x), sY(yy), 1.8f * K, c32(rgb565(74, 78, 88)));
      if (i % 2 && i > 1 && i < 15) pxCircle(sX(x), sY(yy + 7), 1.6f * K, c32(rgb565(120, 124, 134)));
      pxx = x; py = yy;
    }
  }
  {                                                            // the near fin, edge on
    float px[4] = { sX(356 + ox), sX(366 + ox), sX(368 + ox), sX(352 + ox) }, py[4] = { sY(by - 200), sY(by - 200), sY(by + 40), sY(by + 30) };
    pxPoly(px, py, 4, c32(rgb565((int)(130 + 120 * fire), (int)(136 + 50 * fire), 146)));
  }
  for (int i = 0; i < 22; i++) {                               // the skirt, the nozzle: a bell, ribbed, glowing inside
    float u0 = i / 11.0f - 1, u1 = (i + 1) / 11.0f - 1 + 0.01f, um = (u0 + u1) / 2;
    float ax[4] = { sX(360 + ox + 110 * u0), sX(360 + ox + 110 * u1), sX(360 + ox + 88 * u1), sX(360 + ox + 88 * u0) }, ay[4] = { sY(by), sY(by), sY(by + 34), sY(by + 34) };
    pxPoly(ax, ay, 4, c32(mTone(126, 130, 140, um, fire, 0.05f)));
    float qx = 48, qy = by + 34;
    for (int m = 0; m < 6; m++) {
      float v = (m + 1) / 6.0f, wx = 48 + 34 * sqrtf(v), wy = by + 34 + 86 * v;
      float bx[4] = { sX(360 + ox + qx * u0), sX(360 + ox + qx * u1), sX(360 + ox + wx * u1), sX(360 + ox + wx * u0) }, bby[4] = { sY(qy), sY(qy), sY(wy), sY(wy) };
      pxPoly(bx, bby, 4, c32(mTone(m & 1 ? 128 : 104, m & 1 ? 118 : 96, m & 1 ? 110 : 90, um, fire * 1.2f, 0)));
      qx = wx; qy = wy;
    }
  }
  // the flame
  fxPuffsClear();
  if (burning) {
    float grow = fminf((t - 1.0f) / 0.4f, 1.0f), ny = by + 112;
    fxPuffGlow(sX(360 + ox), sY(ny + 90), 300 * K, 255, 120, 34, 0.32f * grow);
    fxPuffJet(sX(360 + ox), sY(ny), 0, 1, (720 - ny + 330) * K * grow, 80 * K, 200 * K, t, 0.98f);
    for (int k = 0; k < 18; k++) {                              // where it hits the trench: fire thrown out sideways
      float u = fmodf(t * 1.7f + k * 0.0557f, 1.0f), sd = k & 1 ? 1.0f : -1.0f;
      fxPuffGlow(sX(360 + sd * (60 + 330 * u)), sY(670 - 60 * u * (1 + (k % 3) * 0.4f)), (46 + 50 * u) * K, 255, 120, 24, 0.55f * (1 - u) * grow);
    }
  } else if (t > 0.55f)
    for (int k = 0; k < 9; k++) {                               // the igniters' sparks
      float a = lsRand(20, 160) * 0.0174533f, l = (float)lsRand(20, 70), x = 360 + lsRand(-60, 61), y = by + 126;
      pxLine(sX(x), sY(y), sX(x + cosf(a) * l), sY(y + sinf(a) * l), 1.6f * K, c32(rgb565(255, 230, 140)));
      fxPuffGlow(sX(x), sY(y + 14), 40 * K, 255, 190, 80, 0.25f);
    }
  for (int i = 0; i < 26 && burning; i++) {                     // sparks flying
    uint32_t h = lookH(i, (int)(t * 1.3f + i * 0.31f));
    float u = fmodf(t * 1.3f + i * 0.31f, 1.0f), sd = h & 1 ? 1.0f : -1.0f;
    fxPuffGlow(sX(360 + sd * (40 + (h >> 4 & 255) * 1.3f * u)), sY(640 - (h >> 12 & 255) * 1.6f * u + 260 * u * u), 5 * K, 255, 200, 110, 1.2f * (1 - u));
  }
  fxPuffsDraw(x0, y0, x1, y1, t);
}
static void drawTopSceneHD(float t, int x0, int y0, int x1, int y1) {
  const float K = lsK, G = LS_GROUND;
  float alt = G - lsY, near = alt < 0 ? 1.0f : fmaxf(0.0f, 1 - alt / 520), fire = fminf(1.0f, t / 0.5f) * near * (0.86f + 0.10f * sinf(t * 37) + 0.05f * sinf(t * 71));
  fxMix(sceneA, sceneB, fire, x0, y0, x1, y1);
  if (t < 0.05f || lsTrailN > 0 && lsTrail[lsTrailN - 1].t > t) lsTrailN = 0;
  float a = lsAng * 0.017453293f, hx = sinf(a), hy = -cosf(a);
  if (lsScale > 0.05f && lsY < G + 10 && (lsTrailN == 0 || t - lsTrail[lsTrailN - 1].t > 0.055f)) {
    if (lsTrailN >= 96) { memmove(lsTrail, lsTrail + 1, sizeof(TrailP) * 95); lsTrailN = 95; }
    lsTrail[lsTrailN++] = { lsX - hx * 6 * lsScale, lsY - hy * 6 * lsScale, t };
  }
  fxPuffsClear();
  // the sky catching its light
  fxPuffGlow(sX(lsX), sY(fminf(lsY, G)), 420 * K, 90, 50, 26, 0.55f * fminf(1.0f, t / 0.5f) * fmaxf(0.25f, near));
  for (int i = 0; i < lsTrailN; i++) {                          // its trail: spreading, the glow going out of it, lit by the moon
    const TrailP &p = lsTrail[i];
    float age = t - p.t, r = (9 + 17 * sqrtf(age)) * K, hot = fmaxf(0.0f, 1 - age * 1.5f), th = 0.55f * fmaxf(0.0f, 1 - age / 7.5f);
    float dx = sinf(i * 1.7f) * 5 * age, dy = age * 3;
    fxPuffSmoke(sX(p.x + dx), sY(p.y + dy), r, 126 + 120 * hot, 128 + 40 * hot, 142 - 40 * hot, th);
    if (hot > 0) fxPuffGlow(sX(p.x), sY(p.y), r * 1.2f, 255, 130, 40, 0.42f * hot);
  }
  // the smoke rolling out of the silo and along the ground
  for (int k = 0; k < 46; k++) {
    uint32_t h = lookH(k, 31);
    float born = 0.1f + k * 0.075f, age = t - born;
    if (age < 0) continue;
    float sd = (h & 1) ? 1.0f : -1.0f, sp = 60 + (h >> 4 & 127), dist = sp * 1.5f * (1 - expf(-age * 0.8f)), r = (24 + 26 * sqrtf(age) + (h >> 12 & 15)) * K;
    float x = 360 + sd * (30 + dist), y = G - 10 - (h >> 16 & 63) * 0.8f * fminf(1.0f, age) - age * 5, g = fire * fmaxf(0.0f, 1 - dist / 260);
    fxPuffSmoke(sX(x), sY(y), r, 96 + 150 * g, 98 + 62 * g, 110 + 6 * g, 0.55f * fmaxf(0.0f, 1 - age / 8.5f));
    fxPuffGlow(sX(x - sd * 12), sY(y + 10), r * 0.8f, 255, 120, 30, 0.22f * g);
  }
  if (t < 2.9f) {                                               // the fire standing out of the silo's mouth
    float up = fminf(1.0f, t / 0.35f) * fminf(1.0f, (2.9f - t) / 1.0f);
    for (int s = -1; s <= 1; s++) fxPuffJet(sX(360 + s * 58), sY(G + 10), s * 0.32f, -0.947f, (90 + 40 * sinf(t * 17 + s)) * K * up, 34 * K, 46 * K, t + s, 0.95f * up);
    fxPuffGlow(sX(360), sY(G - 20), 240 * K, 255, 130, 44, 0.55f * up);
  }
  fxPuffsDraw(x0, y0, x1, y1, t);
  if (lsScale > 0.05f) {
    fxPuffsClear();
    float sc = lsScale, len = (110 + 14 * sinf(t * 60)) * sc;
    int cy = lsY > G - 8 ? (int)sY(G - 7) : y1;                 // (still down the shaft: hidden below the ground)
    if (lsY < G + 150) {
      fxPuffJet(sX(lsX - hx * -4 * sc), sY(lsY + 4 * sc), -hx, -hy, len * K, 7.5f * sc * K, 17 * sc * K, t, 1.3f);
      fxPuffGlow(sX(lsX - hx * 16 * sc), sY(lsY - hy * 16 * sc), fmaxf(26.0f, 95 * sc) * K, 255, 150, 60, 0.75f);
    }
    gfxClip((int)(y0 / UNIT_K), (int)((cy - 1) / UNIT_K));
    missileHD(lsX, lsY, lsAng, sc, 0.9f);
    gfxClip((int)(y0 / UNIT_K), (int)((y1 - 1) / UNIT_K));
    fxPuffsDraw(x0, y0, x1, cy, t);
  }
}

// ---- a landing
static void drawCitySceneHD(float t, int x0, int y0, int x1, int y1) {
  const float K = lsK, G = LS_GROUND, b = t - LD_FALL;
  float shock = b < 0 ? 0 : 60 + 420 * b, flash = b < 0 ? 0 : fmaxf(0.0f, 1 - b * 0.75f);
  if (b < 0) {
    float w = fmaxf(0.0f, t / LD_FALL);
    fxMixRound(sceneA, sceneB, sX(LD_GZ), sY(G), 0, 1, 0.10f * w * w, x0, y0, x1, y1);
  } else fxMixRound(sceneA, sceneB, sX(LD_GZ), sY(G), shock * K, 60 * K, flash * 0.9f, x0, y0, x1, y1);
  fxPuffsClear();
  if (b < 0) {                                                  // the warhead, burning in
    float k = t / LD_FALL, wx = LD_GZ + 300 * (1 - k), wy = -40 + (G - 60) * k, l = 0.42f, ux = 0.447f, uy = -0.894f;
    for (int j = 14; j >= 1; j--) fxPuffSmoke(sX(wx + ux * j * 17), sY(wy + uy * j * 17), (7 + j * 1.6f) * K, 150, 132, 130, 0.30f * (1 - j / 15.0f));
    fxPuffJet(sX(wx), sY(wy), ux, uy, 150 * K, 9 * K, 4 * K, t, 1.4f);
    fxPuffGlow(sX(wx), sY(wy), 90 * K, 255, 210, 150, 0.8f);
    fxPuffGlow(sX(wx), sY(wy), 16 * K, 255, 255, 240, 2.0f);
    (void)l;
    fxPuffsDraw(x0, y0, x1, y1, t);
    return;
  }
  const float rise = fminf(1.0f, b / 6.0f), ease = 1 - (1 - rise) * (1 - rise), heat = fmaxf(0.0f, 1 - b / 8.0f), capY = G - 60 - 300 * ease, capR = 74 + 84 * ease;
  fxPuffGlow(sX(LD_GZ), sY(capY + 40), 520 * K, 220, 90, 26, 0.34f * (0.35f + heat));
  auto body = [&](float x, float y, float r, float lit, float th) {   // a billow of the cloud: brown and grey, orange where the fire shows
    fxPuffSmoke(sX(x), sY(y), r * K, 74 + 150 * lit, 56 + 74 * lit, 52 + 16 * lit, th);
  };
  for (int k = 0; k < 8; k++) {                                 // the cap's far side
    float a = -2.95f + k * 0.40f;
    body(LD_GZ + cosf(a) * capR, capY + sinf(a) * capR * 0.40f, capR * 0.50f, 0.10f + 0.25f * heat, 0.9f);
  }
  for (int k = 0; k < 24; k++) {                                // the stem, boiling upward
    float u = fmodf(k / 24.0f + t * 0.16f, 1.0f), y = G - u * (G - capY), w = (30 + 20 * ease) * (0.72f + 0.7f * (u - 0.45f) * (u - 0.45f) * 3), s = sinf(k * 2.4f + t * 1.4f);
    body(LD_GZ + s * w * 0.62f, y, w * 0.95f, (0.16f + 0.62f * heat) * (0.65f + 0.35f * cosf(k * 2.4f + t)), 0.85f);
    fxPuffGlow(sX(LD_GZ - s * w * 0.2f), sY(y), w * 0.75f * K, 255, 116, 30, 0.34f * heat);
  }
  fxPuffGlow(sX(LD_GZ), sY(capY + 6), capR * 1.0f * K, 255, 170, 80, 0.95f * heat);
  for (int ring = 0; ring < 2; ring++)                           // the cap: rolling up over itself
    for (int k = 0; k < 11; k++) {
      float a = 0.10f + k * 0.294f, roll = t * 1.1f + k * 1.9f + ring * 1.3f, rr = capR * (ring ? 0.62f : 1.0f);
      float x = LD_GZ + cosf(a) * rr, y = capY + sinf(a) * rr * (ring ? 0.10f : 0.36f) - (ring ? capR * 0.34f : 0) + sinf(roll) * 6;
      float lit = heat * (0.30f + 0.40f * fmaxf(0.0f, sinf(roll))) + (ring ? 0.10f : 0.16f);
      body(x, y, capR * (ring ? 0.44f : 0.42f) * (1 + 0.08f * cosf(roll)), lit, 0.85f);
      if (!ring) fxPuffGlow(sX(x), sY(y + capR * 0.24f), capR * 0.32f * K, 255, 110, 24, 0.40f * heat);
    }
  for (int k = 0; k < 5; k++) body(LD_GZ + (k - 2) * capR * 0.30f, capY - capR * (0.52f - 0.06f * abs(k - 2)), capR * 0.42f, 0.22f + 0.30f * heat, 0.8f);
  if (b > 1.6f) {                                               // the ring of cloud round it, spreading
    float a = fminf(1.0f, (b - 1.6f) / 1.5f) * fmaxf(0.0f, 1.0f - (b - 5.5f) / 3.5f), rx = capR * 1.25f + 28 * (b - 1.6f);
    for (int k = 0; k < 72 && a > 0; k++) { float th = k * 0.0873f; fxPuffSmoke(sX(LD_GZ + cosf(th) * rx), sY(capY + 118 + sinf(th) * rx * 0.16f), (18 + 5 * sinf(k * 2.7f)) * K, 226, 190, 168, 0.075f * a); }
  }
  if (b < 1.8f) {                                               // the fireball
    float fr = 50 + 190 * fminf(1.0f, b / 0.8f), k = 1 - b / 1.8f;
    fxPuffGlow(sX(LD_GZ), sY(G - 20), fr * 1.9f * K, 255, 150, 60, 1.0f * k);
    fxPuffGlow(sX(LD_GZ), sY(G - 20), fr * K, 255, 240, 200, 2.2f * k);
  }
  for (int s = -1; s <= 1; s += 2)                              // the wall of dust, racing out
    for (int k = 0; k < 9; k++) {
      float d = shock * (1 - k * 0.055f) - 30, r = (30 + 18 * sinf(k * 2.1f + t * 3) + b * 6), th = 0.6f * fmaxf(0.0f, 1 - shock / 900);
      if (d < 0) continue;
      fxPuffSmoke(sX(LD_GZ + s * d), sY(G - 12 - (k % 3) * 14), r * K, 176 - k * 8, 118 - k * 5, 84 - k * 3, th);
    }
  for (int i = 0; i < ldBuildings; i++) {                       // the ruins burning, their smoke leaning away
    float cx = ldBX[i] + ldBW[i] / 2.0f, top = G - ldBH[i] * 2 / 5.0f + 14;
    if (fabsf(cx - LD_GZ) > shock - 40) continue;
    float up = fminf(1.0f, (shock - 40 - fabsf(cx - LD_GZ)) / 200);
    if (i % 2 == 0)
      for (int k = 0; k < 4; k++) { float u = fmodf(t * 0.22f + k * 0.25f + i * 0.13f, 1.0f); fxPuffSmoke(sX(cx + u * 46), sY(top - 10 - u * 130), (9 + 30 * u) * K, 44, 32, 30, 0.42f * (1 - u) * up); }
    for (int k = 0; k < 2; k++) {
      float fx = ldBX[i] + ldBW[i] * (0.28f + 0.44f * k), h = (26 + 13 * sinf(t * 7 + i * 3 + k * 2)) * up;
      if (h < 6) continue;
      fxPuffGlow(sX(fx), sY(top), 38 * K, 255, 100, 26, 0.34f * up);
      for (int j = 0; j < 6; j++) {                             // tongues of it, climbing, swaying, going out
        float u = fmodf(t * 1.25f + j / 6.0f + i * 0.37f + k * 0.21f, 1.0f), sw = sinf(t * 4.1f + j * 2.3f + i) * 5 * u;
        fxPuffGlow(sX(fx + sw + 8 * u), sY(top + 8 - u * h * 1.35f), (11 * (1 - u * 0.75f) + 1.5f) * K, 255, 150 - 60 * u, 40, 1.15f * (1 - u * u));
      }
    }
  }
  for (int i = 0; i < LS_FIRE; i++) {                           // the debris, trailing fire
    const LsFire &f = lsFire[i];
    if (!f.on) continue;
    float k = 1 - f.age / f.life;
    for (int j = 0; j < 4; j++) fxPuffGlow(sX(f.x - f.vx * j * 0.022f), sY(f.y - f.vy * j * 0.022f), (f.r * 1.9f - j) * K, 255, 170, 70, 0.9f * k * (1 - j * 0.22f));
  }
  for (int k = 0; k < 40; k++) {                                // embers drifting down
    uint32_t h = lookH(k, 57);
    float u = fmodf(b * 0.10f + (h & 255) / 255.0f, 1.0f);
    fxPuffGlow(sX((h >> 8) % 720 + sinf(t + k) * 14), sY(u * G), 3.4f * K, 255, 140, 50, 0.8f * fminf(1.0f, b * 0.5f) * (0.5f + 0.5f * sinf(t * 5 + k)));
  }
  fxPuffsDraw(x0, y0, x1, y1, t);
  if (b < 0.9f) pxBlend(x0, y0, x1 - 1, y1 - 1, 255, 252, 240, (1 - b / 0.9f) * (1 - b / 0.9f) * 0.96f);   // the flash
}
static void drawSceneHD() {
  int x0, y0, x1, y1;
  sceneBox(x0, y0, x1, y1);
  bool white = lsKind == 0 && lsScene == 2;
  if (!white) bakeScene();
  gfxTarget = g_frame;
  gfxClip((int)(y0 / UNIT_K), (int)((y1 - 1) / UNIT_K));
  if (white) pxRect(x0, y0, x1 - 1, y1 - 1, rgba(255, 255, 255));
  else if (lsKind == 1) drawCitySceneHD(lsT, x0, y0, x1, y1);
  else if (lsScene == 1) drawSiloSceneHD(lsT, x0, y0, x1, y1);
  else {
    drawTopSceneHD(lsT, x0, y0, x1, y1);
    if (lsT < 0.5f) pxBlend(x0, y0, x1 - 1, y1 - 1, 255, 250, 240, 1 - lsT / 0.5f);   // (the flash, fading)
  }
  if (!white) fxPost(y0, y1, x0, x1);
  if (lsKind == 1) ldWords(lsT - LD_FALL);
  else if (lsScene == 3) lsWords();
  gfxClipAll();
}
// Filling the screen (behind the title, the end of the game): drawn at that size, then darkened under the words
static void drawSceneFull(int cropY, uint32_t bright) {
  lsK = FB_W / (float)LS_SIZE;
  lsOX = 0;
  lsOY = -cropY * lsK;
  lsNoNames = true;
  drawSceneHD();
  lsNoNames = false;
  lsK = 1;
  lsOX = LS_X;
  lsOY = LS_Y;
  gfxClipAll();
  fxDarken(bright / 256.0f, lsKind == 1 && lsT < LD_FALL ? 0.0f : clampv((1 - bright / 256.0f) * 2.5f, 0.0f, 1.0f));
}
static void finishPeace(float t) {                              // the world, safe: sunbeams, a bloom over it
  fxPuffsClear();
  for (int k = 0; k < 7; k++) {
    float a = 1.72f + k * 0.20f + 0.03f * sinf(t * 0.4f + k), l = 1500;
    float w = 0.030f + 0.018f * sinf(t * 0.5f + k * 2);
    float xs[3] = { 1040, 1040 + cosf(a - w) * l, 1040 + cosf(a + w) * l }, ys[3] = { 120, 120 + sinf(a - w) * l, 120 + sinf(a + w) * l };
    blendPolygonF(xs, ys, 3, 255, 246, 200, 0.07f);
  }
  fxPuffGlow(1040 * UNIT_K, 120 * UNIT_K, 420, 255, 220, 140, 0.22f);
  for (int k = 0; k < 40; k++) {                                // seeds on the breeze
    uint32_t h = lookH(k, 8);
    fxPuffGlow(fmodf(h % 1920 + t * (16 + (h >> 12 & 15)), 1920.0f), 560 + (h >> 16) % 480 + sinf(t * 0.8f + k) * 20, 7, 255, 250, 220, 0.5f);
  }
  fxPuffsDraw(0, 0, FB_W, FB_H, t, 0);
  fxPost(0, FB_H);
}

// The game's name in neon: the light round the letters, worked out once
#define NEON_X 460
#define NEON_W 1000
#define NEON_H 370
static uint8_t neonLight[NEON_W * NEON_H];

static void bakeNeon(const char *w1, float y1, const char *w2, float y2, float size) {
  neonReady = true;
  static float a[NEON_W * NEON_H], b[NEON_W * NEON_H];
  memset(a, 0, sizeof(a));
  static const int R[3] = { 4, 14, 38 };
  static const float how[3] = { 0.85f, 1.05f, 1.3f };
  for (int k = 0; k < 3; k++) {                                // three softnesses, added
    gfxTarget = g_frame;
    gfxClipAll();
    pxRect(0, 0, FB_W - 1, FB_H - 1, 0);
    drawVectorTextW(w1, SCREEN_W / 2, y1, size, 0xFFFF, k == 0 ? 6.0f : 4.0f);
    drawVectorTextW(w2, SCREEN_W / 2, y2, size, 0xFFFF, k == 0 ? 6.0f : 4.0f);
    for (int y = 0; y < NEON_H; y++) for (int x = 0; x < NEON_W; x++) b[y * NEON_W + x] = (float)(int)(g_frame[y * FB_W + x + NEON_X] & 255);
    static float line[NEON_W];
    for (int pass = 0; pass < 3; pass++) {
      for (int y = 0; y < NEON_H; y++) {
        float *p = b + y * NEON_W, s = 0;
        memcpy(line, p, sizeof(line));
        for (int x = -R[k]; x < NEON_W; x++) { if (x + R[k] < NEON_W) s += line[x + R[k]]; if (x - R[k] - 1 >= 0) s -= line[x - R[k] - 1]; if (x >= 0) p[x] = s / (2 * R[k] + 1); }
      }
      for (int x = 0; x < NEON_W; x++) {
        float s = 0;
        for (int y = 0; y < NEON_H; y++) line[y] = b[y * NEON_W + x];
        for (int y = -R[k]; y < NEON_H; y++) { if (y + R[k] < NEON_H) s += line[y + R[k]]; if (y - R[k] - 1 >= 0) s -= line[y - R[k] - 1]; if (y >= 0) b[y * NEON_W + x] = s / (2 * R[k] + 1); }
      }
    }
    for (int i = 0; i < NEON_W * NEON_H; i++) a[i] += b[i] * how[k];
  }
  for (int i = 0; i < NEON_W * NEON_H; i++) neonLight[i] = (uint8_t)clampv((int)a[i], 0, 255);
}
static void drawNeon(float k) { fxStain(neonLight, NEON_X, 0, NEON_W, NEON_H, 255 * k, 118 * k, 26 * k); }

// ============================================================ the title: Dr. Voss's quantum computer
static void bakeVossTitle() {                                    // (roomBg: just painted, every pixel labelled) dark, and with the machine running
  gfxTag = nullptr;
  sceneKey = -2;
  fxBands(45, [](void *, int b) {
    static const uint8_t g[10] = { 0, 120, 120, 200, 0, 150, 0, 220, 0, 0 };
    for (int i = b * 24 * FB_W; i < (b + 1) * 24 * FB_W; i++) if (fxTag[i]) fxGloss[i] = g[fxTag[i]];
  }, nullptr);
  FxLamp l[16];
  int n = 0;
  l[n++] = { 180, ROOM_FLOOR_Y - 130, 44, 230, 0.16f, 0.30f, 0.44f, false };   // (the dark: his console's little lamps, a light far above)
  l[n++] = { 640, 20, 120, 620, 0.10f, 0.13f, 0.20f, true };
  memcpy(sceneA, roomBg, sizeof(sceneA));
  fxBakeRoom(sceneA, l, n, nullptr, 0, 0.17f, 0.20f, 0.27f);
  n = 0;
  l[n++] = { 640, 470, 70, 420, 0.22f, 0.56f, 1.15f, false };                  // (running)
  l[n++] = { 640, 590, 50, 330, 0.20f, 0.52f, 1.10f, false };
  l[n++] = { 230, 250, 60, 330, 0.08f, 0.26f, 0.48f, false };
  l[n++] = { 1040, 250, 60, 330, 0.08f, 0.26f, 0.48f, false };
  l[n++] = { 330, 570, 34, 170, 0.06f, 0.24f, 0.46f, false };
  l[n++] = { 1010, 570, 34, 180, 0.06f, 0.24f, 0.46f, false };
  l[n++] = { 180, ROOM_FLOOR_Y - 130, 40, 200, 0.12f, 0.28f, 0.40f, false };
  for (int x = 160; x < 1280; x += 320) l[n++] = { (float)x, -30, 110, 520, 0.24f, 0.28f, 0.36f, true };
  memcpy(sceneB, sceneA, sizeof(sceneB));
  fxBakeRoom(sceneB, l, n, nullptr, 0, 0.60f, 0.64f, 0.76f, true);
}
static void lightVossTitle(float t, float pw) {
  if (sceneKey != -2) { paintVossRoom(); gfxTarget = g_frame; gfxClipAll(); }   // (GRAPHICS just turned to ENHANCED)
  float k = pw;
  if (pw > 0 && pw < 1) k *= 0.72f + 0.28f * sinf(t * 23) * sinf(t * 7.7f);     // (the lights struggling on)
  fxMix(sceneA, sceneB, k, 0, 0, FB_W, FB_H);
  fxlN = 0;
  fxl1(0, 0, 10, 1, 0, 0, 0);                                                    // (slot 0 is his lamp, elsewhere)
  float p = 0.5f + 0.5f * sinf(t * 3.0f);
  if (pw > 0) fxl1(640, 560, 60, 420, 0.10f * pw * p, 0.34f * pw * p, 0.85f * pw * p);
  int hacked = 0;
  for (int i = 0; i < NUKE_SITES; i++) hacked += vsSiteState(i) == 2;
  float r = hacked * 0.11f * (0.75f + 0.25f * sinf(t * 5));                      // the screens turning red as the sites fall
  if (hacked) { fxl1(230, 260, 60, 380, r * 1.6f, r * 0.2f, r * 0.14f); fxl1(1045, 250, 60, 380, r * 1.6f, r * 0.2f, r * 0.14f); }
  if (hacked == NUKE_SITES) { float a = fmaxf(0.0f, sinf(t * 5)); fxl1(640, 80, 90, 760, 0.8f * a, 0.08f * a, 0.05f * a); }   // all of them: the alarm
  fxLightRoom(fxl, fxlN);
}
static void finishVossTitle(float t) {
  fxMirrorStrip((int)(ROOM_FLOOR_Y * UNIT_K) + 2, FB_H, 0, FB_W, 2.2f, 1.15f, TAG_FLOOR, t, false);
  fxPost(0, FB_H);
  gfxClipAll();
}

// ============================================================ the QUANTUMLOOP ride
#define RW0 236                                                    // the window: top, bottom
#define RW1 444
static void paintRideCabin() {
  const int roofY = 196;
  gfxTagVal = TAG_WALL;
  fillRect(0, HUD_H, SCREEN_W - 1, PLAY_Y1, rgb565(196, 202, 212));
  for (int x = 0; x < SCREEN_W; x += 160) { fillRect(x, roofY, x + 2, 640, rgb565(120, 126, 138)); fillRect(x + 3, roofY, x + 3, 640, rgb565(232, 236, 244)); }
  fillRect(0, 560, SCREEN_W - 1, 639, rgb565(132, 142, 160));                   // the darker panel along the bottom
  fillRect(0, 556, SCREEN_W - 1, 560, rgb565(90, 98, 114));
  gfxTagVal = TAG_THING;
  fillRect(0, roofY - 16, SCREEN_W - 1, roofY + 2, rgb565(92, 98, 112));         // the ceiling's edge, a strip of light in it
  gfxTagVal = TAG_LAMP;
  fillRect(0, roofY - 6, SCREEN_W - 1, roofY - 2, rgb565(236, 246, 255));
  fillRect(0, 552, SCREEN_W - 1, 553, rgb565(90, 200, 255));
  gfxTagVal = TAG_THING;
  for (int w = 0; w < 4; w++) {                                                  // four windows in heavy round frames
    int x0 = 34 + w * 306, x1 = x0 + 294;
    fillRect(x0 + 14, RW0 - 14, x1 - 14, RW1 + 14, rgb565(70, 76, 90));
    fillRect(x0, RW0, x1, RW1, rgb565(70, 76, 90));
    for (int c = 0; c < 4; c++) fillCircle(c & 1 ? x1 - 14 : x0 + 14, c & 2 ? RW1 : RW0, 14, rgb565(70, 76, 90));
    gfxTagVal = TAG_PIT;
    fillRect(x0 + 12, RW0, x1 - 12, RW1, rgb565(4, 6, 10));
    gfxTagVal = TAG_THING;
  }
  fillRect(426, roofY + 4, 854, roofY + 36, rgb565(40, 44, 54));                 // the display's housing
  for (int x = 90; x < SCREEN_W; x += 366) {                                     // hand rails: poles, a bar along
    pipeV(x, 7, roofY + 2, 640, 190, 196, 206);
  }
  pipeH(0, SCREEN_W, 214, 5, 190, 196, 206);
  const int seatTop = 640 - 41 - 2;
  for (int k = 0; k < 4; k++) {                                                  // the seats: padded, stitched
    int c = 230 + k * 260;
    fillRect(c - 7, seatTop + 12, c + 7, 640, rgb565(86, 92, 104));
    fillRect(c - 30, 632, c + 30, 640, rgb565(104, 110, 124));
    for (int r = 0; r < 2; r++) fillRect(c - 58 + r * 60, seatTop - 72, c - 2 + r * 60, seatTop - 2, rgb565(48, 78, 132));
    fillRect(c - 60, seatTop - 78, c + 60, seatTop - 70, rgb565(150, 160, 178));
    fillRect(c - 64, seatTop, c + 64, seatTop + 13, rgb565(58, 92, 150));
    for (int s = 0; s < 5; s++) fillRect(c - 50 + s * 25, seatTop - 62, c - 49 + s * 25, seatTop - 12, rgb565(36, 60, 106));
  }
  gfxTagVal = TAG_FLOOR;
  fillRect(0, 640, SCREEN_W - 1, PLAY_Y1, rgb565(78, 84, 96));
  fillRect(0, 640, SCREEN_W - 1, 643, rgb565(150, 158, 172));
  for (int x = 0; x < SCREEN_W; x += 80) fillRect(x, 650, x + 1, PLAY_Y1, rgb565(66, 72, 84));
}
static void drawRideHD(float t) {
  if (sceneKey != -77) {
    sceneKey = -77;
    sceneBegin(sceneA);
    paintRideCabin();
    sceneDone(150);
    fxBands(45, [](void *, int b) { for (int i = b * 24 * FB_W; i < (b + 1) * 24 * FB_W; i++) if (fxTag[i] == TAG_WALL) fxHeight[i] = (int16_t)(fxHeight[i] * 0.3f); }, nullptr);
    FxLamp l[16];
    int n = 0;
    for (int x = 100; x < 1280; x += 180) l[n++] = { (float)x, 194, 60, 520, 0.27f, 0.29f, 0.32f, true };
    for (int x = 80; x < 1280; x += 280) l[n++] = { (float)x, 552, 20, 170, 0.02f, 0.13f, 0.22f, false };
    fxBakeRoom(sceneA, l, n, nullptr, 0, 0.36f, 0.38f, 0.45f);
  }
  memcpy(g_frame, sceneA, sizeof(sceneA));
  float sp = fminf(1.0f, t / 3.0f) * fminf(1.0f, (RIDE_SECONDS - t) / 3.0f);       // (gathering speed, slowing in)
  sp = clampv(sp, 0.12f, 1.0f);
  static float run = 0, lastT = 0;
  if (t < lastT) run = 0;
  run += clampv(t - lastT, 0.0f, 0.05f) * sp;
  lastT = t;
  // the tunnel's lamps going by: their light sweeping down the cabin
  fxlN = 0;
  fxl1(0, 0, 10, 1, 0, 0, 0);
  for (int k = 0; k < 3; k++) { float x = 1700 - fmodf(run * 1150 + k * 700, 2100.0f); fxl1(x, 420, 70, 340, 0.24f, 0.40f, 0.60f); fxl1(x + 90, 600, 60, 240, 0.12f, 0.20f, 0.30f); }
  fxLightRoom(fxl, fxlN);
  // outside
  gfxClip(RW0, RW1);
  auto win = [](float &x0, float &x1, int w) { float a = 46.0f + w * 306, b = a + 270; if (x0 < a) x0 = a; if (x1 > b) x1 = b; return x1 > x0; };
  for (int w = 0; w < 4; w++) {
    float a = 46.0f + w * 306, b = a + 270;
    for (int y = RW0; y < RW1; y += 4) {                                            // the tube's far wall: round, a cold sheen along it
      float u = (y - RW0) / (float)(RW1 - RW0), s = 0.5f + 0.5f * cosf((u - 0.36f) * 4.6f);
      fillRectF(a, (float)y, b, (float)y + 4, rgb565((int)(6 + 18 * s), (int)(10 + 30 * s), (int)(20 + 50 * s)));
    }
  }
  for (int k = 0; k < 9; k++) {                                                      // its ribs, smeared by the speed
    float x = 1480 - fmodf(run * 2100 + k * 190, 1710.0f), len = 20 + 70 * sp;
    for (int w = 0; w < 4; w++)
      for (int s = 0; s < 6; s++) {
        float x0 = x + len * s / 6, x1 = x + len * (s + 1) / 6;
        if (!win(x0, x1, w)) continue;
        float xs[4] = { x0, x1, x1, x0 }, ys[4] = { RW0, RW0, RW1, RW1 };
        blendPolygonF(xs, ys, 4, 60, 84, 118, 0.42f * (1 - fabsf(s - 2.5f) / 3.2f));
      }
  }
  gfxClip(HUD_H, PLAY_Y1);
  fxPuffsClear();
  for (int i = 0; i < 46; i++) {                                                     // streaks of light, tapering
    uint32_t h = lookH(i, 7);
    float v = 1500 + (h >> 22) % 1500, len = (60 + (h >> 12) % 260) * (0.25f + 0.75f * sp), y = RW0 + 10 + (h >> 4) % (RW1 - RW0 - 20), x = SCREEN_W + len - fmodf(run * v + h % 2000, SCREEN_W + 2 * len);
    int pick = (h >> 9) % 4;
    int cr = pick == 0 ? 110 : pick == 1 ? 235 : pick == 2 ? 255 : 90, cg = pick == 0 ? 200 : pick == 1 ? 242 : pick == 2 ? 168 : 170, cb = pick == 2 ? 80 : 255;
    gfxClip(RW0, RW1);
    for (int w = 0; w < 4; w++)
      for (int s = 0; s < 6; s++) {
        float x0 = x + len * s / 6, x1 = x + len * (s + 1) / 6;
        if (!win(x0, x1, w)) continue;
        float hh = pick == 1 ? 1.6f : 1.1f, xs[4] = { x0, x1, x1, x0 }, ys[4] = { y - hh, y - hh, y + hh, y + hh };
        blendPolygonF(xs, ys, 4, cr, cg, cb, 0.95f * (1 - s / 6.0f));
      }
    float hx = x, hx1 = x + 2;
    for (int w = 0; w < 4; w++) { float p = hx, q = hx1; if (win(p, q, w)) fxPuffGlow(p * UNIT_K, y * UNIT_K, 20, cr, cg, cb, 0.55f); }
  }
  for (int k = 0; k < 14; k++) {                                                     // the rail's lamps
    float x = SCREEN_W + 60 - fmodf(run * 2600 + k * 110, 1540.0f);
    for (int w = 0; w < 4; w++) { float x0 = x, x1 = x + 30 + 50 * sp; if (win(x0, x1, w)) { fillRectF(x0, RW1 - 20, x1, RW1 - 17, rgb565(255, 224, 140)); fxPuffGlow((x0 + x1) / 2 * UNIT_K, (RW1 - 18) * UNIT_K, 46, 255, 180, 80, 0.35f); } }
  }
  gfxClip(HUD_H, PLAY_Y1);
  fxPuffsDraw(0, (int)(RW0 * UNIT_K), FB_W, (int)(RW1 * UNIT_K), t, 0);
  for (int w = 0; w < 4; w++) {                                                      // the glass: a sheen across it, the cabin's strip light in it
    float a = 46.0f + w * 306;
    float xs[4] = { a + 60, a + 118, a + 40, a - 0.0f }, ys[4] = { RW0, RW0, RW1, RW1 };
    blendPolygonF(xs, ys, 4, 200, 226, 255, 0.07f);
    float xt[4] = { a + 140, a + 160, a + 82, a + 62 };
    blendPolygonF(xt, ys, 4, 200, 226, 255, 0.05f);
    blendRect((int)a, RW0 + 14, (int)a + 269, RW0 + 17, 220, 236, 255, 0.16f);
  }
  // the route map, on its screen
  drawRideRoute(t, 180);
  gfxClip(HUD_H, PLAY_Y1);
  blendRect(0, 160, SCREEN_W - 1, 180, 0, 0, 0, 0.18f);
  // the display
  fillRect(434, 206, 846, 230, rgb565(8, 10, 18));
  char b[48];
  int left = (int)ceilf(fmaxf(0.0f, RIDE_SECONDS - t));
  snprintf(b, sizeof(b), "QUANTUMLOOP   STAGE 2   ARRIVING %d:%02d", left / 60, left % 60);
  drawVectorText(b, SCREEN_W / 2, 218, 1.6f, rgb565(255, 196, 80), true);
  // him, on his seat, lit by the cabin and what goes by
  AgentPose p;
  memset(&p, 0, sizeof(p));
  p.legN = 88; p.kneeN = -86; p.legF = 82; p.kneeF = -84;
  p.armN = 26; p.elbowN = 64; p.armF = 20; p.elbowF = 58;
  p.torso = -4; p.head = 4 + 3 * sinf(t * 0.9f);
  p.plant = 1;
  p.lift = 1.5f * sinf(t * 7.0f);
  float e[3], d[2];
  fxLightAt(740, 540, e, d);
  fxAgentBox(740, 640, 140, 250, 30);
  gfxTag = fxMask();
  gfxTagVal = 255;
  gfxMaskOnly = true;
  drawAgentU(p, 740, 640, 1, 1.9f);
  gfxTag = nullptr;
  gfxMaskOnly = false;
  fxAgentShadow(-14, 12, 0.40f);
  drawAgentU(p, 740, 640, 1, 1.9f);
  fxAgentShade(e, d, fxl + 1, fxlN - 1, false);
  fxMirrorStrip((int)(640 * UNIT_K) + 3, FB_H, 0, FB_W, 1.5f, 1.05f, TAG_FLOOR, t, false);
  fxBloomFrom = 920;
  fxPost((int)(HUD_H * UNIT_K), FB_H);
  fxBloomFrom = 850;
  gfxClip(HUD_H, PLAY_Y1);
}
