// lab_look.h - stage 2's rooms with GRAPHICS: ENHANCED (part of game.cpp, after stage1_look.h)
//
// The lab is new and clean where stage 1 is a ruin: glossy panelled walls with a strip of light along them in each
// room's own colour, flat light panels in the ceilings, a floor polished like glass. Only the picture.

struct LabTone { uint8_t r, g, b; float ar, ag, ab, amb, lamp; };   // the wall's tint; its strip's colour; how bright it is all round, and under the lamps
static LabTone labTone(int k) {
  switch (k) {
    case LK_KITCHEN:  return { 255, 246, 232, 1.0f, 0.62f, 0.24f, 0.50f, 0.34f };
    case LK_MEDICAL:  return { 226, 246, 250, 0.10f, 0.85f, 0.90f, 0.52f, 0.34f };
    case LK_SECURITY: return { 206, 218, 244, 0.20f, 0.45f, 1.0f, 0.42f, 0.28f };
    case LK_ADMIN:    return { 252, 246, 236, 1.0f, 0.72f, 0.36f, 0.50f, 0.34f };
    case LK_CLEANING: return { 230, 248, 244, 0.16f, 0.90f, 0.74f, 0.50f, 0.32f };
    case LK_STORE:    return { 236, 236, 232, 1.0f, 0.66f, 0.20f, 0.42f, 0.32f };
    case LK_CLONE:    return { 206, 228, 206, 0.35f, 1.0f, 0.22f, 0.34f, 0.22f };
    case LK_SOLDIER:  return { 208, 226, 204, 0.40f, 1.0f, 0.18f, 0.32f, 0.22f };
    case LK_SERVER:   return { 214, 226, 250, 0.16f, 0.62f, 1.0f, 0.36f, 0.24f };
    case LK_QLAB1:    return { 230, 226, 252, 0.62f, 0.36f, 1.0f, 0.46f, 0.30f };
    case LK_QLAB2:    return { 214, 210, 220, 0.62f, 0.36f, 1.0f, 0.30f, 0.22f };
    case LK_ARMORY:   return { 255, 255, 255, 0.24f, 0.58f, 1.0f, 0.86f, 0.40f };
    case LK_ARMORY2:  return { 255, 250, 246, 1.0f, 0.44f, 0.12f, 0.86f, 0.40f };
    case LK_TEST:     return { 255, 255, 255, 0.20f, 0.60f, 1.0f, 0.80f, 0.36f };
    case LK_HAZARD:   return { 230, 240, 212, 0.62f, 1.0f, 0.16f, 0.36f, 0.26f };
    case LK_SIMON:    return { 214, 220, 244, 0.30f, 0.55f, 1.0f, 0.38f, 0.28f };
    case LK_DESTRUCT: return { 246, 226, 224, 1.0f, 0.16f, 0.10f, 0.38f, 0.28f };
    case LK_BOSS:     return { 246, 232, 208, 1.0f, 0.66f, 0.26f, 0.36f, 0.24f };
    default:          return { 236, 242, 250, 0.20f, 0.62f, 1.0f, 0.50f, 0.32f };
  }
}
static bool labDarkWall(int k) { return k == LK_ARMORY || k == LK_ARMORY2 || k == LK_TEST; }
static bool labThreeLevels(int k) { return k == LK_CLEANING || k == LK_STORE; }

#define LAB_LAMPS 5
static int labLampX(int i) { return 152 + i * 244; }
static int labLampY(int k) { return labThreeLevels(k) ? CEIL_Y + 15 : CEIL_Y + 62; }
static bool labLampHidden(int k, int i) { return (k == LK_KITCHEN && i >= 3) || (k == LK_MEDICAL && (i == 2 || i == 3)); }   // (the room's name is there: light, but no panel)
static bool labLampDead(int k, int i) { return k == LK_QLAB2 && (i == 1 || i == 4); }   // (the wrecked lab)

// The wall's just been painted flat (white panels, gunmetal, silver tiles): give it its surface, its strip of light, the
// ceiling's panels. Everything after this stands in front of it.
struct LabWallJob { int kind, y0, y1; LabTone t; };
static void labWallRows(void *c, int band) {
  const LabWallJob &j = *(const LabWallJob *)c;
  const bool own = labDarkWall(j.kind) || j.kind == LK_SERVER;                // (keeps the colours it was painted in)
  const int guard = (int)((ROOM_FLOOR_Y - 63) * UNIT_K);
  for (int y = j.y0 + band * 24; y < j.y0 + band * 24 + 24 && y < j.y1; y++) {
    uint32_t *o = roomBg + (size_t)y * FB_W;
    int16_t *h = fxHeight + (size_t)y * FB_W;
    uint8_t *g = fxGloss + (size_t)y * FB_W;
    for (int x = 0; x < FB_W; x++) {
      int n = fxN(x / 3 + j.kind * 40, y / 3), n2 = fxN(x * 2, y * 2);
      if (own) {
        h[x] = (int16_t)(n * 0.20f + n2 * (j.kind == LK_SERVER ? 0.04f : 0.12f));
        g[x] = j.kind == LK_SERVER ? 220 : 130;
        continue;
      }
      int u = x % 150, e = u - 3 < 149 - u ? u - 3 : 149 - u, v = (y - j.y0) % 210, ev = v < 209 - v ? v : 209 - v;
      if (ev < e) e = ev;
      float k = 0.80f + n * (0.07f / 255), hh = (e < 5 ? e : 5) * 13.0f + n * 0.10f;
      if (e < 0) { k *= 0.62f; hh = 0; }
      if (y > guard) k *= 0.74f;                                              // the darker guard along the bottom
      if (j.kind == LK_QLAB2) { k *= 0.80f + n * (0.24f / 255); hh += n2 * 0.16f; }   // (smoke stained)
      o[x] = rgba((int)(j.t.r * k), (int)(j.t.g * k), (int)(j.t.b * k));
      h[x] = (int16_t)hh;
      g[x] = 185;
    }
  }
}
static void labWallHD(int kind) {
  if (gfxTag != fxTag) return;                                                 // (CLASSIC, or not a picture that gets lit)
  LabWallJob j = { kind, (int)((labThreeLevels(kind) ? CEIL_Y + 13 : CEIL_Y + 61) * UNIT_K), (int)(ROOM_FLOOR_Y * UNIT_K), labTone(kind) };
  fxBands((j.y1 - j.y0) / 24 + 1, labWallRows, &j);
  const LabTone &t = j.t;
  for (int y = j.y0; y < j.y1; y++) memset(fxTag + (size_t)y * FB_W, TAG_WALL, FB_W);
  fillRect(0, ROOM_FLOOR_Y - 67, SCREEN_W - 1, ROOM_FLOOR_Y - 59, rgb565(70, 76, 88));          // the strip's channel, the strip
  gfxTagVal = TAG_LAMP;
  if (kind == LK_QLAB2) {                                                      // (in pieces)
    for (int x = 0; x < SCREEN_W; x += 90) if (lookH(x, 5) % 3) fillRect(x + 4, ROOM_FLOOR_Y - 64, x + 74, ROOM_FLOOR_Y - 62, rgb565((int)(90 + 120 * t.ar), (int)(90 + 120 * t.ag), (int)(90 + 120 * t.ab)));
  } else fillRect(0, ROOM_FLOOR_Y - 64, SCREEN_W - 1, ROOM_FLOOR_Y - 62, rgb565((int)(90 + 165 * t.ar), (int)(90 + 165 * t.ag), (int)(90 + 165 * t.ab)));
  for (int i = 0; i < LAB_LAMPS; i++) {                                        // the ceiling's light panels
    if (labLampHidden(kind, i) || fxLabNoPanels) continue;
    int x = labLampX(i), y = labLampY(kind);
    gfxTagVal = TAG_THING;
    fillRect(x - 50, y - 1, x + 50, y + 6, rgb565(150, 156, 168));
    gfxTagVal = TAG_LAMP;
    fillRect(x - 46, y + 2, x + 46, y + 6, labLampDead(kind, i) ? rgb565(70, 72, 78) : rgb565(250, 252, 255));
  }
  gfxTagVal = TAG_THING;
}
// The painters draw decks and strip lights as plain boxes: say which is which, from their colours
static void labRetag(int kind, bool decks) {
  const uint32_t strip = c32(rgb565(250, 252, 255)), tile = c32(rgb565(238, 240, 242)), grout = c32(rgb565(206, 212, 218));
  for (int y = (int)(HUD_H * UNIT_K); y < (int)(CEIL_Y * UNIT_K); y++)
    for (int x = 0; x < FB_W; x++) if (roomBg[(size_t)y * FB_W + x] == strip) fxTag[(size_t)y * FB_W + x] = TAG_LAMP;
  for (int i = 0; i < platCount && decks; i++) {
    const Plat &p = plats[i];
    if (p.y >= ROOM_FLOOR_Y) continue;
    int x0 = (int)(p.x0 * UNIT_K), x1 = clampv((int)(p.x1 * UNIT_K), 0, FB_W), y0 = (int)(p.y * UNIT_K), y1 = (int)((p.y + PLAT_T) * UNIT_K);
    for (int y = y0; y < y1; y++) memset(fxTag + (size_t)y * FB_W + x0, TAG_PLAT, x1 - x0);
    for (int y = y1; y < y1 + 12; y++)
      for (int x = x0; x < x1; x++) if (roomBg[(size_t)y * FB_W + x] == strip) fxTag[(size_t)y * FB_W + x] = TAG_LAMP;
  }
  if (kind == LK_KITCHEN)                                                      // the tiles behind the cooking: a wall, shiny
    for (int y = (int)((KITCHEN_DECK_Y + PLAT_T) * UNIT_K); y < (int)(ROOM_FLOOR_Y * UNIT_K); y++)
      for (int x = 336; x < FB_W; x++) {
        size_t i = (size_t)y * FB_W + x;
        if (roomBg[i] == tile || roomBg[i] == grout) { fxTag[i] = TAG_WALL; fxHeight[i] = roomBg[i] == tile ? 40 : 0; fxGloss[i] = 230; }
      }
}
static bool bayIntactLook = false;                                              // (the launch bay lit as it was before the launch)
// Light a stage 2 room just painted into roomBg. kind: LK_..., or -1 the launch bay
static void bakeLab(int kind, bool decks) {
  static FxLamp l[90];
  FxRect r[MAX_PLATS + 2];
  int n = 0, m = 0;
  auto add = [&](float x, float y, float z, float rad, float cr, float cg, float cb, bool down = false) { if (n < 90) l[n++] = { x, y, z, rad, cr, cg, cb, down }; };
  const int F = ROOM_FLOOR_Y;
  float ar, ag, ab;
  if (kind < 0) {
    ar = ag = ab = bayIntactLook ? 0.95f : 0.80f;
    if (bayIntactLook) {
      for (int k = 0; k < 5; k++) add(130 + k * 200, 100, 80, 560, 0.52f, 0.56f, 0.62f, true);
      add(330, CEIL_Y + 200, 50, 320, 0.20f, 0.17f, 0.11f);
      add(1030, 90, 60, 620, 0.42f, 0.50f, 0.64f, true);
      add(1030, 600, 70, 260, 0.22f, 0.26f, 0.34f);
    } else {
      add(1030, F - 50, 40, 420, 1.10f, 0.42f, 0.12f);                         // the pad, still hot
      add(1030, F - 180, 50, 300, 0.40f, 0.16f, 0.06f);
      add(730, 370, 40, 200, 0.40f, 0.10f, 0.08f);
      add(150, 150, 70, 460, 0.34f, 0.32f, 0.30f, true);
      add(BAY_CONSOLE_LOOK_X, F - 130, 34, 170, 0.50f, 0.40f, 0.16f);
      for (int k = 0; k < 2; k++) add(k ? 775 : 375, PLAY_Y1, 40, 240, 0.70f, 0.24f, 0.06f);
    }
    add(21, F - 166, 26, 130, 0.05f, 0.62f, 0.24f);
  } else {
    const LabTone t = labTone(kind);
    ar = t.amb; ag = t.amb * 1.02f; ab = t.amb * 1.10f;
    for (int i = 0; i < platCount && decks; i++)
      if (plats[i].y < F) r[m++] = { (float)plats[i].x0, (float)plats[i].y, (float)plats[i].x1, (float)plats[i].y + PLAT_T };
    for (int i = 0; i < LAB_LAMPS; i++)
      if (!labLampDead(kind, i)) add(labLampX(i), labLampY(kind) + 6, 70, labThreeLevels(kind) ? 330 : 560, t.lamp, t.lamp * 1.02f, t.lamp * 1.06f, true);
    for (int i = 0; i < m; i++)                                                // the strips under the decks
      for (float x = r[i].x0 + 124; x < r[i].x1 - 40; x += 230) add(x, r[i].y1 + 5, 56, 310, t.lamp * 0.92f, t.lamp * 0.94f, t.lamp, true);
    for (int x = 80; x < SCREEN_W; x += 160) add(x, F - 63, 16, 130, t.ar * 0.24f, t.ag * 0.24f, t.ab * 0.24f);      // the room's strip
    for (int s = 0; s < 2; s++) 
      if (!(s && kind == LK_BOSS)) add(s ? SCREEN_W - 21 : 21, (s ? doorYR : doorYL) - DOOR_H - 26, 22, 84, 0.02f, 0.26f, 0.10f);   // the EXIT lamps
    switch (kind) {
      case LK_CLONE:  for (int k = 0; k < CLONE_TANKS; k++) add(cloneTankX[k], CLONE_DECK_Y - 90, 44, 200, 0.10f, 0.26f, 0.04f);
                      add(600, 590, 40, 170, 0.06f, 0.44f, 0.12f); break;
      case LK_SOLDIER: add(640, 420, 60, 380, 0.16f, 0.36f, 0.05f); add(405, 480, 44, 230, 0.05f, 0.28f, 0.07f); add(875, 480, 44, 230, 0.05f, 0.28f, 0.07f);
                      add(170, 580, 34, 140, 0.10f, 0.38f, 0.44f); break;
      case LK_SERVER: add(630, 350, 60, 460, 0.06f, 0.24f, 0.46f); for (int k = 0; k < 4; k++) add(420 + k * 147, F - 124, 34, 150, 0.04f, 0.40f, 0.18f); break;
      case LK_QLAB1:  add(1010, 175, 40, 260, 0.26f, 0.16f, 0.50f); add(536, F - 100, 34, 140, 0.05f, 0.40f, 0.16f); add(857, F - 105, 34, 180, 0.10f, 0.28f, 0.40f); break;
      case LK_QLAB2:  add(630, 150, 40, 260, 0.18f, 0.10f, 0.34f); for (int k = 0; k < 2; k++) add(holeGasX[k], PLAY_Y1, 40, 220, 0.50f, 0.18f, 0.04f); break;
      case LK_ARMORY: add(640, 170, 40, 400, 0.10f, 0.26f, 0.60f); add(470, F - 90, 34, 150, 0.06f, 0.44f, 0.60f); break;
      case LK_ARMORY2: add(640, 170, 40, 400, 0.60f, 0.24f, 0.06f); add(470, F - 90, 34, 150, 0.06f, 0.44f, 0.60f); break;
      case LK_TEST:   add(180, 260, 50, 300, 0.05f, 0.20f, 0.44f); add(1040, 260, 50, 320, 0.40f, 0.08f, 0.10f); add(640, 480, 60, 320, 0.10f, 0.30f, 0.66f);
                      add(330, 570, 34, 160, 0.05f, 0.22f, 0.44f); add(1010, 570, 34, 170, 0.05f, 0.22f, 0.44f); break;
      case LK_SECURITY: add(400, 230, 60, 420, 0.10f, 0.20f, 0.34f); add(880, 230, 60, 420, 0.10f, 0.20f, 0.34f); break;
      case LK_KITCHEN: add(507, F - 36, 26, 130, 0.62f, 0.28f, 0.06f); add(634, F - 36, 26, 130, 0.62f, 0.28f, 0.06f); add(570, 440, 40, 230, 0.36f, 0.32f, 0.22f, true); break;
      case LK_HAZARD: add(HZ_PUDDLE_X, F - 10, 34, 260, 0.20f, 0.60f, 0.08f); add(1100, F - 110, 34, 170, 0.12f, 0.36f, 0.34f); break;
      case LK_SIMON:  add(1090, 200, 50, 320, 0.06f, 0.36f, 0.50f); break;
      case LK_DESTRUCT: add(640, 120, 40, 420, 0.46f, 0.08f, 0.05f); add(640, 330, 50, 260, 0.04f, 0.22f, 0.22f); break;
      case LK_BOSS:   for (int x = 60; x < 1200; x += 300) add(x, F - 178, 26, 260, 0.62f, 0.42f, 0.18f);
                      add(523, F - 112, 30, 170, 0.50f, 0.36f, 0.16f); add(1021, F - 106, 30, 150, 0.44f, 0.38f, 0.20f);
                      add(640, 340, 50, 380, 0.05f, 0.20f, 0.22f); add(870, F - 128, 34, 170, 0.06f, 0.24f, 0.34f); break;
      default: break;
    }
    labRetag(kind, decks);
  }
  fxBands(45, [](void *, int b) {
    static const uint8_t g[10] = { 0, 120, 120, 200, 0, 150, 0, 220, 0, 0 };
    for (int i = b * 24 * FB_W; i < (b + 1) * 24 * FB_W; i++) if (fxTag[i]) fxGloss[i] = g[fxTag[i]];
  }, nullptr);
  fxBakeRoom(roomBg, l, n, r, m, ar, ag, ab);
}
// Paint something into roomBg with every pixel labelled, ready for bakeLab
static void labTagsOn() {
  memset(fxTag, TAG_WALL, sizeof(fxTag));
  memset(fxHeight, 0, sizeof(fxHeight));
  memset(fxGloss, 60, sizeof(fxGloss));
  gfxTag = fxTag;
  gfxTagVal = TAG_THING;
}

// ---- people, lit like him: shaded by the room's lamps, their shadow on the wall behind them
static bool fxPeople = false;                                                   // (while the people are drawn)
static void drawPersonLit(const AgentPose &p, float x, float floorY, int facing, float scale, int kind) {
  if (!fxPeople || !fxOn) { drawPersonU(p, x, floorY, facing, scale, kind); return; }
  float e[3], d[2];
  bool lie = fabsf(p.spin) > 25, shaft = mode == MODE_SHAFT && !fxSceneLit;
  if (shaft) fxShaftLightAt(x, floorY - 60 * scale, e, d);
  else fxLightAt(x, floorY - 60 * scale, e, d);
  for (int i = 0; i < 3; i++) e[i] = fminf(e[i], 1.1f);
  fxAgentBox(x, floorY, (lie ? 118 : 62) * scale, 128 * scale, lie ? 40 * scale : 14);
  gfxTag = fxMask();
  gfxTagVal = 255;
  gfxMaskOnly = true;
  drawPersonU(p, x, floorY, facing, scale, kind);
  gfxTag = nullptr;
  gfxMaskOnly = false;
  if (!lie && !(shaft && inCar(x))) fxAgentShadow(-clampv(d[0], -1.2f, 1.2f) * 17, 12, 0.34f);
  drawPersonU(p, x, floorY, facing, scale, kind);
  fxAgentShade(e, d, fxl + 1, !shaft && fxlN > 1 ? fxlN - 1 : 0, shaft && !inCar(x) && !lie, false);
}

// ============================================================ the lab's lift areas
// Behind everything: the building's great well, the far side's lit windows sliding by slower than the lift
static void paintLabAtrium() {
  for (int y = HUD_H; y < PANEL_Y; y += 4) {
    float u = (y - HUD_H) / (float)(PANEL_Y - HUD_H);
    fillRect(0, y, SCREEN_W - 1, y + 3, rgb565((int)(16 + 16 * u), (int)(26 + 28 * u), (int)(50 + 44 * u)));
  }
  for (int layer = 0; layer < 2; layer++) {
    const int sx = layer ? 74 : 40, sy = layer ? 58 : 30, w = layer ? 44 : 20, h = layer ? 24 : 11;
    int off = (int)(carWorldY * (layer ? 0.55f : 0.28f));
    for (int r = off / sy - 1; r * sy - off < PANEL_Y - HUD_H; r++) {
      int y = HUD_H + r * sy - off;
      if (y + h < HUD_H) continue;
      for (int c = 0; c * sx < SCREEN_W; c++) {
        uint32_t q = lookH(r * 131 + c + layer * 7777, curShaft);
        if (q % 100 > (layer ? 36u : 46u)) continue;
        int b = 40 + (q >> 8) % 60 + layer * 34;
        bool warm = (q >> 16) & 1;
        fillRect(c * sx + 8, y, c * sx + 8 + w, y + h, warm ? rgb565(b * 6 / 5, b, b * 3 / 5) : rgb565(b * 3 / 5, b, b * 5 / 4));
        if (layer && ((q >> 18) & 3) == 0) { int px = c * sx + 14 + (q >> 20) % 26; fillRect(px, y + 9, px + 4, y + h, rgb565(20, 26, 36)); fillCircle(px + 2, y + 7, 2, rgb565(20, 26, 36)); }   // (someone at it)
      }
    }
  }
}
static void lightLabShaft() {
  FxLight w[40], b[60];
  int nw = 0, nb = 0;
  auto screenY = [](int f) { return (int)lroundf(CAR_FLOOR_Y + (f * LEVEL_GAP - carWorldY)); };
  for (int L = 0; L <= S2_ARRIVAL; L++) {
    if (!s2Stops(curShaft, L)) continue;
    int fy = screenY(L), cy = fy - CORR_H;
    if (fy + 60 < HUD_H || cy - 120 > PANEL_Y) continue;
    for (int side = 0; side < 2; side++) {
      if (!s2Foyer(curShaft, L, side)) continue;
      int x0 = side ? SHAFT_X1 : 0, x1 = side ? SCREEN_W - 1 : SHAFT_X0 - 1;
      for (int x = x0 + 65; x < x1 - 40; x += 110) {
        if (nb < 54) b[nb++] = { (float)x, cy + 6.0f, 40, 215, 0.27f, 0.28f, 0.29f };
        if (nw < 38 && ((x - x0) / 110) % 2 == 0) w[nw++] = { (float)x + 40, cy - 74.0f, 40, 110, 0.50f, 0.54f, 0.62f };   // (on the duct's steel)
      }
      if (nb < 58) b[nb++] = { (x0 + x1) / 2.0f, fy + 14.0f, 30, 330, 0.02f, 0.10f, 0.18f };                               // the strip along the deck
    }
  }
  float hum = carMoving ? 0.86f + 0.14f * sinf(clockT * 40) : 1.0f;
  b[nb++] = { (SHAFT_X0 + SHAFT_X1) / 2.0f, CAR_FLOOR_Y - 150.0f, 40, 220, 0.38f * hum, 0.46f * hum, 0.54f * hum };
  int w0 = (int)lroundf(carWorldY) - CAR_FLOOR_Y;
  fxLightShaft(w, nw, b, nb, (int)(PANEL_Y * UNIT_K), (int)(w0 * UNIT_K) & 0xffff);
  for (int L = 0; L <= S2_ARRIVAL; L++) {                                      // what shines by itself, again
    if (!s2Stops(curShaft, L)) continue;
    int fy = screenY(L), cy = fy - CORR_H;
    if (fy + 60 < HUD_H || cy - 120 > PANEL_Y) continue;
    for (int side = 0; side < 2; side++) {
      if (!s2Foyer(curShaft, L, side)) continue;
      int x0 = side ? SHAFT_X1 : 0, x1 = side ? SCREEN_W - 1 : SHAFT_X0 - 1;
      for (int x = x0 + 40; x < x1 - 40; x += 110) {
        fillRect(x, cy - 6, x + 50, cy - 3, rgb565(250, 252, 255));
        glowDisc(x + 25.0f, cy - 3.0f, 40, 225, 238, 255, 0.06f);
      }
      fillRect(x0, fy + 15, x1, fy + 16, rgb565(90, 200, 255));                 // the light along the deck's edge, a pulse running along it
      float px = x0 + fmodf(clockT * 190 + L * 90 + side * 170, (float)(x1 - x0));
      glowDisc(px, fy + 15.0f, 24, 90, 200, 255, 0.40f);
      int bx = side ? SHAFT_X1 + 28 : SHAFT_X0 - 28;
      fillCircle(bx, fy - 101, 2, rgb565(110, 215, 255));
      glowDisc(bx, fy - 101.0f, 10, 90, 200, 255, 0.5f);
      int room = roomOff(curShaft, L, side == 1);
      if (room >= 0 && room < S2_ROOMS) {                                       // the card reader's lamp
        int lx = side ? SCREEN_W - 52 : 35;
        bool lk = s2Locked(room);
        fillRect(lx + 3, fy - 90, lx + 11, fy - 86, lk ? rgb565(255, 60, 50) : rgb565(70, 240, 120));
        glowDisc(lx + 7, fy - 88, 22, lk ? 255 : 60, lk ? 50 : 235, lk ? 40 : 110, 0.45f);
      }
      if (curShaft == 5 && L == 0 && side == 1) drawEscBeams(fy);
    }
  }
  int cx = (SHAFT_X0 + SHAFT_X1) / 2, top = CAR_FLOOR_Y - 192;
  fillRect(cx - 8, top + 3, cx + 8, top + 6, carMoving ? rgb565(255, 170, 40) : rgb565(70, 170, 255));
  glowDisc(cx, top + 5, 26, carMoving ? 255 : 70, 170, carMoving ? 40 : 255, 0.4f);
  fillRect(SHAFT_X0 + 9, top + 9, SHAFT_X1 - 10, top + 11, rgb565(90, 190, 255));
}
static void finishLabShaft() {
  for (int L = 0; L <= S2_ARRIVAL && fxLevel >= 2; L++) {
    if (!s2Stops(curShaft, L)) continue;
    int fy = (int)lroundf(CAR_FLOOR_Y + (L * LEVEL_GAP - carWorldY));
    if (fy < HUD_H + 30 || fy > PANEL_Y - 24) continue;
    for (int side = 0; side < 2; side++)
      if (s2Foyer(curShaft, L, side))
        fxMirrorStrip((int)(fy * UNIT_K) + 2, (int)(fy * UNIT_K) + 21, side ? (int)(SHAFT_X1 * UNIT_K) : 0, side ? FB_W : (int)(SHAFT_X0 * UNIT_K), 5.0f, 1.2f, TAG_BAY, 0, false);
  }
  fxBloomFrom = 930;
  fxPost((int)(HUD_H * UNIT_K), (int)(PANEL_Y * UNIT_K));
  fxBloomFrom = 850;
}
// The counters in front of the people, drawn each frame: lit too
static void drawLabRoomFront();
static void drawLabFrontLit() {
  if (!fxPeople) { drawLabRoomFront(); return; }
  int k = s2Kind[curRoom], x0, x1, y0;
  if (k == LK_MEDICAL) { x0 = 495; x1 = 790; y0 = ROOM_FLOOR_Y - 145; }
  else if (k == LK_ADMIN) { x0 = ADMIN_DESK_X - 95; x1 = ADMIN_DESK_X + 95; y0 = ROOM_FLOOR_Y - 80; }
  else if (k == LK_SECURITY) { x0 = GUARD_DESK_X - 135; x1 = GUARD_DESK_X + 135; y0 = ROOM_FLOOR_Y - 105; }
  else { drawLabRoomFront(); return; }
  for (int y = (int)(y0 * UNIT_K); y < (int)(ROOM_FLOOR_Y * UNIT_K) + 2; y++) memset(fxMask() + (size_t)y * FB_W + (int)(x0 * UNIT_K) - 4, 0, (int)((x1 - x0) * UNIT_K) + 8);
  gfxTag = fxMask();
  gfxTagVal = 255;
  drawLabRoomFront();
  gfxTag = nullptr;
  const float a = labTone(k).amb;
  fxLitPatch(x0, y0, x1, ROOM_FLOOR_Y, a, a * 1.02f, a * 1.10f);
}
