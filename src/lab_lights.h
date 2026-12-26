// lab_lights.h - stage 2 with GRAPHICS: ENHANCED: what moves (part of game.cpp, just before gameFrame)

// ---- the lights that move in a stage 2 room
static void gatherLabLights() {
  fxlN = 0;
  const int F = ROOM_FLOOR_Y;
  fxl1(agX + agFacing * 46, feetY() - 96 * myScale, 46, 150, 0.12f, 0.15f, 0.14f);
  if (curRoom == BAY_ROOM) {
    for (int b = 0; b < 3; b++) {                                              // the beacons, turning
      float x = b == 2 ? 1190.0f : 220.0f + b * 520, a = clockT * 5 + b * 2.1f, c = cosf(a);
      if (c > 0) fxl1(x + sinf(a) * 210, CEIL_Y + 170, 60, 300, 1.5f * c, 0.16f * c, 0.10f * c);
    }
    for (int i = 0; i < BAY_FIRE_N; i++)
      if (bayFireBurning(i)) { float k = 0.85f + 0.15f * sinf(clockT * 37 + i) + 0.1f * sinf(clockT * 61); fxl1(bayFireX[i], F - 90, 50, 360, 1.7f * k, 0.80f * k, 0.22f * k); }
    if (fmodf(clockT * 7.3f, 5.0f) > 0.8f && fmodf(clockT * 3.1f, 2.0f) > 0.3f) fxl1(330 + sinf(sinf(clockT * 1.3f) * 0.35f) * 150, CEIL_Y + 205, 44, 260, 0.80f, 0.62f, 0.36f);
    if (fmodf(clockT, 2.6f) < 0.35f) fxl1(750, CEIL_Y + 120, 30, 240, 0.9f, 1.0f, 1.4f);
    float h = 0.8f + 0.2f * sinf(clockT * 2.3f);
    fxl1(1030, F - 46, 40, 240, 0.7f * h, 0.24f * h, 0.05f * h);
    return;
  }
  const float pulse = 0.5f + 0.5f * sinf(clockT * 2.2f);
  switch (s2Kind[curRoom]) {
    case LK_ARMORY:  fxl1(640, 520, 60, 420, 0.30f + 0.1f * pulse, 0.70f + 0.2f * pulse, 1.5f + 0.3f * pulse); break;
    case LK_ARMORY2: fxl1(640, 520, 60, 420, 1.4f + 0.3f * pulse, 0.55f + 0.1f * pulse, 0.16f); break;
    case LK_SOLDIER: { float g = 0.20f + 0.18f * sinf(clockT * 1.7f); fxl1(640, 420, 60, 400, 0.34f * g, 0.9f * g, 0.12f * g); break; }
    case LK_CLONE:   for (int t = 0; t < CLONE_TANKS; t++) { float g = 0.10f + 0.09f * sinf(clockT * 1.3f + t * 1.1f); fxl1(cloneTankX[t], CLONE_DECK_Y - 80, 40, 150, 0.4f * g, g, 0.2f * g); } break;
    case LK_TEST:    fxl1(640, 600, 60, 380, 0.22f + 0.08f * pulse, 0.55f + 0.2f * pulse, 1.2f + 0.4f * pulse); break;
    case LK_QLAB2:
      for (int s = 0; s < 4; s++) {                                            // (the same clock as its sparks)
        float rate = 0.45f + s * 0.13f, u = clockT * rate + s * 0.37f, in = (u - (int)u) / rate;
        if (in < 0.45f) { float k = 1.7f * (1 - in / 0.45f); fxl1(qlab2Spark[s][0], qlab2Spark[s][1], 34, 300, k, 0.86f * k, 0.5f * k); }
      }
      break;
    case LK_KITCHEN: { float k = 0.30f + 0.08f * sinf(clockT * 9) + 0.06f * sinf(clockT * 23); fxl1(570, F - 92, 30, 170, k, 0.45f * k, 0.12f * k); break; }
    case LK_HAZARD: {
      float k = 0.34f + 0.12f * sinf(clockT * 3), c = fmodf(clockT, HZ_DRIP_CYCLE);
      fxl1(HZ_PUDDLE_X, F - 14, 34, 260, 0.45f * k, 1.2f * k, 0.2f * k);
      for (int j = 0; j < 3; j++) {
        float u = c - j * HZ_DRIP_EVERY - HZ_DRIP_GROW, y = HZ_SHELF_Y + 16 + 750 * u * u;
        if (u > 0 && y < F) fxl1(hzLeakX[j] + 13, y, 30, 130, 0.35f, 0.95f, 0.18f);
      }
      break;
    }
    case LK_DESTRUCT: { float k = fmaxf(0.0f, sinf(clockT * 2.6f)); fxl1(640, 150, 60, 520, 0.75f * k, 0.07f * k, 0.04f * k); break; }
    default: break;
  }
  for (int i = 0; i < robCount; i++) {
    const Robot &r = robots[i];
    if (r.type == ROBT_ZAP) fxl1(r.x, r.y - 50, 34, 160, 0.95f, 0.14f, 0.08f);
    else if (r.type == ROBT_CHARGE) fxl1(r.x, r.y - 50, 34, r.charging ? 230 : 150, 1.0f, r.charging ? 0.12f : 0.45f, 0.06f);
    else fxl1(r.x, r.y - 60, 34, 170, 0.14f, 0.95f, 0.26f);
  }
  if (curHazard == HZ_DRONE || curHazard == HZ_CAMDRONE) {
    float r = 0.1f, g = 0.9f, b = 0.3f;
    if (drLight == 1) { r = 1.0f; g = 0.75f; b = 0.1f; }
    if (drLight == 2) { r = 1.4f; g = 0.12f; b = 0.08f; }
    fxl1(drX, drY, 40, 200, r, g, b);
    if (drFlashT > 0) fxl1(drX, drY + 14, 30, 280, 1.8f, 1.3f, 0.5f);
  }
  if (gunFlashT > 0) fxl1(agX + agFacing * 70, feetY() - 100, 40, 330, 1.9f, 1.5f, 0.7f);
  for (int k = 0; k < MY_SHOTS; k++) if (myShots[k].on && myShots[k].ray) fxl1(myShots[k].x, myShots[k].y, 30, 220, 0.3f, 0.8f, 1.6f);
  float fx = 0, fy = 0;
  int fn = 0;
  for (int i = 0; i < FLAMES; i++) if (flames[i].on) { fx += flames[i].x; fy += flames[i].y; fn++; }
  if (fn > 3) { float k = 1.1f + 0.2f * sinf(clockT * 41); fxl1(fx / fn, fy / fn, 46, 340, 1.5f * k, 0.72f * k, 0.18f * k); }   // the FX-5
}
static void drawLabAir(int kind) {                                              // clean: a little dust in the light, the panels' glow
  for (int k = 0; k < 34; k++) {
    uint32_t h = lookH(k, curRoom + 700);
    float x = fmodf((h >> 3) % 1280 + clockT * (3 + (h & 3)) + sinf(clockT * 0.4f + k) * 16 + 25600, 1280.0f), y = 120 + fmodf((h >> 14) % 540 + clockT * 3, 540.0f);
    glowDisc(x, y, 1.7f, 235, 245, 255, 0.30f * fabsf(sinf(clockT * 0.8f + k * 1.3f)));
  }
  if (kind < 0) return;
  const LabTone t = labTone(kind);
  for (int i = 0; i < LAB_LAMPS; i++)
    if (!labLampDead(kind, i)) glowDisc(labLampX(i), labLampY(kind) + 5, 62, 235, 244, 255, labDarkWall(kind) ? 0.22f : 0.12f);
  if (kind != LK_QLAB2)                                                         // a pulse of light running along the room's strip
    for (int s = 0; s < 2; s++) glowDisc(fmodf(clockT * 210 + s * 700, 1500.0f) - 110, ROOM_FLOOR_Y - 63, 46, (int)(255 * t.ar), (int)(255 * t.ag), (int)(255 * t.ab), 0.17f);
}

// ---- lift D's security zones, from above: the room is lit once, then what moves
static void paintArenaLook() {
  labTagsOn();
  gfxTarget = roomBg;
  gfxClip(HUD_H, PLAY_Y1);
  gfxTagVal = TAG_WALL;
  arenaFlat = true;                                                              // (no painted pools of light: real ones)
  drawArenaRoom();
  arenaFlat = false;
  for (int y = (int)(HUD_H * UNIT_K); y < FB_H; y++)                             // the walls stand up from the floor
    for (int x = 0; x < FB_W; x++) {
      size_t i = (size_t)y * FB_W + x;
      float ux = x / UNIT_K, uy = y / UNIT_K;
      bool wall = ux < AR_X0 - 2 || ux > AR_X1 + 2 || uy < AR_Y0 - 13 || uy > AR_Y1 + 2;
      fxTag[i] = wall ? TAG_SIDE : TAG_WALL;
      fxHeight[i] = (int16_t)(fxN(x, y) * 0.24f + fxN(x / 3, y / 3) * 0.25f);
      fxGloss[i] = 170;
    }
  gfxTagVal = TAG_THING;
  static FxLamp l[24];
  int n = 0;
  for (int i = 0; i < AR_OBS; i++) {
    drawObstacle(arObs[i]);
    const Obstacle &o = arObs[i];
    float cx = (o.x0 + o.x1) / 2.0f, cy = (o.y0 + o.y1) / 2.0f;
    if (o.kind == OB_PILLAR && n < 24) l[n++] = { cx, cy, 60, 250, 0.17f, 0.15f, 0.10f, false };
    if (o.kind == OB_DESK && n < 24) l[n++] = { cx, o.y0 + 20.0f, 34, 130, 0.08f, 0.26f, 0.48f, false };
  }
  gfxTag = nullptr;
  gfxTarget = g_frame;
  for (int k = 0; k < 6; k++) l[n++] = { 240.0f + (k % 3) * 400, k < 3 ? 220.0f : 550.0f, 110, 330, 0.44f, 0.42f, 0.37f, false };
  l[n++] = { AR_X0 + 10.0f, (AR_DOOR_L0 + AR_DOOR_L1) / 2.0f, 40, 170, 0.06f, 0.42f, 0.14f, false };
  fxBakeRoom(roomBg, l, n, nullptr, 0, 0.50f, 0.52f, 0.60f);
  arenaBaked = curRoom * 2 + (rooms[curRoom].noRightDoor ? 1 : 0);
}
static void drawArenaLook() {
  if (arenaBaked != curRoom * 2 + (rooms[curRoom].noRightDoor ? 1 : 0)) paintArenaLook();
  memcpy(g_frame, roomBg, sizeof(roomBg));
  fxlN = 0;
  float ca = cosf(apFace), sa = sinf(apFace);
  fxl1(apX + ca * 84, apY + sa * 84, 54, 120, 0.55f, 0.56f, 0.50f);              // his lamp, ahead of him
  fxl1(apX + ca * 190, apY + sa * 190, 60, 170, 0.42f, 0.43f, 0.38f);
  if (arFlashT > 0) fxl1(apX + ca * 40, apY + sa * 40, 40, 320, hasXGun ? 0.5f : 1.7f, 1.3f, hasXGun ? 1.8f : 0.6f);
  bool sealed = rooms[curRoom].noRightDoor;
  float p = 0.5f + 0.5f * sinf(clockT * 4), doorY = (AR_DOOR_R0 + AR_DOOR_R1) / 2.0f;
  if (sealed) fxl1(AR_X1 - 10, doorY, 40, 190, 0.7f, 0.10f, 0.06f);
  else fxl1(AR_X1 - 10, doorY, 40, 240, 0.15f, 0.5f + 0.5f * p, 0.25f);
  for (int d = 0; d < 2; d++) {                                                  // the soldiers' doors' beacons: sweeping
    float a = clockT * 5 + d * 3, bx = d ? AR_SPAWN2_X1 + 26.0f : AR_SPAWN_X1 + 26.0f, by = d ? SCREEN_H - 10.0f : HUD_H + 14.0f;
    fxl1(bx + cosf(a) * 80, by + (d ? -1 : 1) * (40 + 40 * fabsf(sinf(a))), 40, 190, 1.0f, 0.10f, 0.06f);
  }
  uint8_t hz = arHaz[curRoom];
  if (hz == AH_DRONE) fxl1(tdX + cosf(tdAng) * 60, tdY + sinf(tdAng) * 60, 44, 210, tdChase ? 1.3f : 0.7f, tdChase ? 0.12f : 0.75f, tdChase ? 0.08f : 0.25f);
  if (msOn) fxl1(msX, msY, 36, 260, 1.5f, 0.8f, 0.25f);
  if (exT >= 0 && exT < 0.8f) { float k = 2.4f * (1 - exT / 0.8f); fxl1(exX, exY, 60, 460, k, 0.72f * k, 0.3f * k); }
  for (int k = 0; k < AR_SHOTS; k++) if (ash[k].on && fxlN < 18) fxl1(ash[k].x, ash[k].y, 24, 110, ash[k].ray ? 0.2f : 0.9f, 0.6f, ash[k].ray ? 1.4f : 0.2f);
  for (int i = 0; i < AR_GMAX; i++) if (ag[i].on && !ag[i].dead && ag[i].fstate == 2 && ag[i].t < 0.08f) fxl1(ag[i].x + cosf(ag[i].face) * 40, ag[i].y + sinf(ag[i].face) * 40, 36, 240, 1.4f, 1.1f, 0.5f);
  float fx = 0, fy = 0;
  int fn = 0;
  for (int i = 0; i < FLAMES; i++) if (flames[i].on) { fx += flames[i].x; fy += flames[i].y; fn++; }
  if (fn > 3) fxl1(fx / fn, fy / fn, 46, 330, 1.6f, 0.75f, 0.18f);
  if (fxLevel >= 2) fxLightRoom(fxl, fxlN);
  if (!sealed) {                                                                 // the exit's sign, pulsing; the beacons themselves
    drawVectorText("EXIT", AR_X1 - 50, doorY, 1.8f, rgb565((int)(140 + 100 * p), 255, (int)(140 + 100 * p)), true);
    int ax[3] = { AR_X1 - 6, AR_X1 + 16, AR_X1 - 6 }, ay[3] = { (int)doorY - 14, (int)doorY, (int)doorY + 14 };
    fillPolygon(ax, ay, 3, rgb565(120, 255, 140));
  } else drawVectorText("SEALED", AR_X1 - 56, doorY, 1.5f, rgb565(255, 120, 100), true);
  for (int i = 0; i < AR_OBS; i++)                                               // the lamps on the pillars
    if (arObs[i].kind == OB_PILLAR) {
      int cx = (arObs[i].x0 + arObs[i].x1) / 2, cy = (arObs[i].y0 + arObs[i].y1) / 2;
      fillCircle(cx, cy, 5, rgb565(255, 246, 220));
      glowDisc(cx, cy, 16, 255, 236, 190, 0.3f);
    }
  for (int d = 0; d < 2; d++) {
    float a = clockT * 5 + d * 3, bx = d ? AR_SPAWN2_X1 + 26.0f : AR_SPAWN_X1 + 26.0f, by = d ? SCREEN_H - 10.0f : HUD_H + 14.0f;
    glowDisc(bx, by, 26, 255, 40, 30, 0.2f + 0.3f * fabsf(sinf(a)));
    fillCircle((int)bx, (int)by, 6, sinf(a) > 0 ? rgb565(255, 60, 44) : rgb565(140, 24, 20));
  }
}
