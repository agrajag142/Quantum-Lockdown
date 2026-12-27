// The PS5 side of the full-screen game: the TV picture, the DualSense, the loop.
//
// The game draws the whole 1920x1080 picture (g_frame, gfx.h); this copies it
// into the tiled scanout buffer each frame and flips. Video and controller
// code from NUCLEAR MISSION's ps5_platform.cpp (which follows the starter's
// screen.cpp: ps5-native-app-boilerplate's demo renderer, Copyright (C) 2026
// BlackBearReloaded; changes for Breeze, MiladRTX). The sound: the game's
// mixer (gameAudio) in a thread, out through AudioOut, as NUCLEAR MISSION's.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "game.h"
#include "gfx.h"
#include "tv_copy.h"          // copyFrame: the picture into the scanout buffer

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern "C" {
size_t sceKernelGetDirectMemorySize();
int sceKernelAllocateDirectMemory(int64_t search_start, int64_t search_end, size_t length,
                                  size_t alignment, int memory_type, int64_t *physical_address);
int sceKernelMapDirectMemory(void **address, size_t length, int protection, int flags,
                             int64_t physical_address, size_t alignment);
int sceKernelSendNotificationRequest(uint32_t device, void *request, size_t size, int blocking);
int sceKernelUsleep(uint32_t microseconds);
int sceSystemServiceHideSplashScreen();
int sceSystemServiceLoadExec(const char *path, char *const argv[]);
int sceVideoOutOpen(int32_t user_id, int32_t bus_type, int32_t index, const void *param);
int sceVideoOutSetFlipRate(int32_t handle, int32_t rate);
int sceVideoOutSubmitFlip(int32_t handle, int32_t buffer_index, uint32_t flip_mode, int64_t flip_argument);
int sceVideoOutWaitVblank(int32_t handle);
void sceVideoOutSetBufferAttribute2(void *attribute, uint64_t pixel_format, uint32_t tiling_mode,
                                    uint32_t width, uint32_t height, uint64_t option,
                                    uint32_t dcc_control, uint64_t dcc_clear_color);
int sceVideoOutRegisterBuffers2(int32_t handle, int32_t set_index, int32_t buffer_index_start,
                                void *buffers, int32_t buffer_count, void *attribute,
                                int32_t category, void *option);
int sceUserServiceInitialize(const void *params);
int sceUserServiceGetInitialUser(int32_t *user_id);
int scePadInit();
int scePadOpen(int32_t user_id, int32_t type, int32_t index, const void *param);
int scePadGetHandle(int32_t user_id, int32_t type, int32_t index);
int scePadRead(int32_t handle, void *data, int32_t count);
int sceAudioOutInit();
int sceAudioOutOpen(int user, int type, int index, unsigned grain, unsigned rate, unsigned format);
int sceAudioOutOutput(int handle, const void *samples);
}

static uint64_t nowUs() {
  timespec ts{};
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}

// A system notification (the pop-up in the corner)
static void notify(const char *msg) {
  static struct { uint8_t reserved[45]; char message[3075]; } req;
  memset(&req, 0, sizeof(req));
  snprintf(req.message, sizeof(req.message), "%s", msg);
  sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

[[noreturn]] static void halt(const char *msg) {
  notify(msg);
  for (;;) sceKernelUsleep(1000000);
}

// ============================================================ the TV picture
static const int kW = FB_W, kH = FB_H;
static const size_t kFrameBytes = 0x1000000, kMemBytes = kFrameBytes * 2, kMemAlign = 0x200000;
static void *scanout[2];
static int video = -1;

static void videoInit() {
  video = sceVideoOutOpen(0xff, 0, 0, nullptr);
  if (video < 0) halt("Quantum Lockdown: sceVideoOutOpen failed");
  size_t pool = sceKernelGetDirectMemorySize();
  if (pool < kMemBytes) halt("Quantum Lockdown: not enough direct memory");
  int64_t phys = 0;
  if (sceKernelAllocateDirectMemory(0, (int64_t)pool, kMemBytes, kMemAlign, 3 /* wc garlic */, &phys) < 0)
    halt("Quantum Lockdown: direct-memory allocation failed");
  void *mapped = nullptr;
  if (sceKernelMapDirectMemory(&mapped, kMemBytes, 0x33, 0, phys, kMemAlign) < 0)
    halt("Quantum Lockdown: direct-memory mapping failed");
  scanout[0] = mapped;
  scanout[1] = (uint8_t *)mapped + kFrameBytes;
  struct { void *data, *metadata, *r0, *r1; } bufs[2] = { { scanout[0], nullptr, nullptr, nullptr },
                                                         { scanout[1], nullptr, nullptr, nullptr } };
  alignas(16) uint8_t attribute[80] = {};
  sceVideoOutSetFlipRate(video, 0);
  sceVideoOutSetBufferAttribute2(attribute, UINT64_C(0x8000000022000000) /* rgba8 srgb */, 0, kW, kH, 0, 0, 0);
  if (sceVideoOutRegisterBuffers2(video, 0, 0, bufs, 2, attribute, 0, nullptr) < 0)
    halt("Quantum Lockdown: buffer registration failed");
  makeBlockOrder();
}

// ============================================================ the controller
static int padHandle = -1;
static const int kSample = 120, kSamples = 16;
// (a buffer far bigger than the samples should need, on its own: if this
// firmware's pad data is bigger than 120 bytes a sample it can't spill over)
static uint8_t (*padSamples)[kSample] = nullptr;
static uint32_t padHeld = 0;           // buttons down (any sample since the last read)
static uint8_t padLX = 128, padLY = 128;

enum : uint32_t {
  RAW_OPTIONS = 0x0008, RAW_UP = 0x0010, RAW_RIGHT = 0x0020, RAW_DOWN = 0x0040, RAW_LEFT = 0x0080,
  RAW_L2 = 0x0100, RAW_R2 = 0x0200, RAW_L1 = 0x0400, RAW_R1 = 0x0800, RAW_TRIANGLE = 0x1000,
  RAW_CIRCLE = 0x2000, RAW_CROSS = 0x4000, RAW_SQUARE = 0x8000, RAW_TOUCHPAD = 0x00100000,
  RAW_INTERCEPTED = 0x80000000u,
};

static void padInit() {
  sceUserServiceInitialize(nullptr);
  int32_t user = -1;
  if (sceUserServiceGetInitialUser(&user) < 0 || user < 0 || scePadInit() < 0) return;
  padSamples = (uint8_t (*)[kSample])malloc(64 * 1024);
  if (!padSamples) return;
  memset(padSamples, 0, 64 * 1024);
  padHandle = scePadOpen(user, 0, 0, nullptr);
  if (padHandle < 0) padHandle = scePadGetHandle(user, 0, 0);
}

static void padRead() {
  if (padHandle < 0 || !padSamples) return;
  int n = scePadRead(padHandle, padSamples, kSamples);
  if (n <= 0) return;                  // nothing new: as it was
  uint32_t any = 0;
  for (int i = 0; i < n; i++) {
    const uint8_t *s = padSamples[i];
    uint32_t raw = (uint32_t)s[0] | (uint32_t)s[1] << 8 | (uint32_t)s[2] << 16 | (uint32_t)s[3] << 24;
    if (raw & RAW_INTERCEPTED) {       // the system has the controller (the PS menu)
      any = 0;
      padLX = padLY = 128;
      continue;
    }
    any |= raw;
    padLX = s[4];
    padLY = s[5];
  }
  padHeld = any;
}

// The DualSense as the game's buttons
static uint32_t gameButtons() {
  uint32_t raw = padHeld, b = 0;
  float lx = (padLX - 128) / 127.0f, ly = (padLY - 128) / 127.0f;
  if ((raw & RAW_LEFT) || lx < -0.5f) b |= BTN_LEFT;
  if ((raw & RAW_RIGHT) || lx > 0.5f) b |= BTN_RIGHT;
  if ((raw & RAW_UP) || ly < -0.5f) b |= BTN_UP;
  if ((raw & RAW_DOWN) || ly > 0.5f) b |= BTN_DOWN;
  if (raw & RAW_CROSS) b |= BTN_JUMP;
  if (raw & (RAW_SQUARE | RAW_CIRCLE)) b |= BTN_USE;
  if (raw & (RAW_OPTIONS | RAW_TOUCHPAD)) b |= BTN_MAP;
  if (raw & RAW_TRIANGLE) b |= BTN_NEW;
  if (raw & (RAW_R1 | RAW_R2)) b |= BTN_FIRE;
  return b;
}

// ============================================================ the sound
// AudioOut's main port, 48 kHz 16-bit stereo in 256-frame grains: Output
// waits until the last grain is playing, which paces the thread.
static const int kGrain = 256;
static int audioPort = -1;

static void *audioThread(void *) {
  static short buf[kGrain * 2];
  for (;;) {
    gameAudio(buf, kGrain);
    if (audioPort < 0 || sceAudioOutOutput(audioPort, buf) < 0) {
      audioPort = -1;
      sceKernelUsleep(kGrain * 1000000 / 48000);   // no output: keep the pace
    }
  }
  return nullptr;
}

// The tunes from the app's assets (/app0/assets: the build copies mission2/assets
// in, or copy them over FTP to /data/homebrew/PPSA99903/assets). Straight from
// the system with mmap: the app's malloc heap is small (docs/PS5_NOTES.md).
static void loadTune(int which, const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) return;                      // (the title screen says it's missing)
  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (len > 0) {
    void *p = mmap(nullptr, (size_t)len, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    if (p != MAP_FAILED && fread(p, 1, (size_t)len, f) == (size_t)len) gameSetTune(which, (signed char *)p, len);
  }
  fclose(f);
}

static void soundInit() {
  int r = sceAudioOutInit();
  if (r != 0 && (unsigned)r != 0x8026000eu) printf("Sound: AudioOut init failed %x\n", (unsigned)r);   // (already initialised is fine)
  audioPort = sceAudioOutOpen(0xff, 0, 0, kGrain, 48000, 1);
  if (audioPort < 0) notify("Quantum Lockdown: no sound output");
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_attr_setstacksize(&attr, 256 * 1024);
  pthread_t th;
  // (no thread name: pthread_setname_np hangs on the PS5)
  if (pthread_create(&th, &attr, audioThread, nullptr) == 0) pthread_detach(th);
  pthread_attr_destroy(&attr);
}

// ============================================================ the program
int main() {
  padInit();
  videoInit();
  timespec wall{};
  clock_gettime(CLOCK_REALTIME, &wall);
  gameInit((uint32_t)(wall.tv_sec ^ (wall.tv_nsec >> 10)));
  loadTune(0, "/app0/assets/elevator.mod");
  loadTune(1, "/app0/assets/stage1.mod");
  loadTune(2, "/app0/assets/title.mod");
  loadTune(3, "/app0/assets/stage2.mod");
  loadTune(4, "/app0/assets/gameovergood.mod");
  loadTune(5, "/app0/assets/gameoverbad.mod");
  soundInit();
  // the first picture, then the splash screen can go
  gameFrame(1 / 60.0f, 0, 0);
  copyFrame(scanout[0]);
  sceVideoOutSubmitFlip(video, 0, 1, 1);
  sceVideoOutWaitVblank(video);
  sceSystemServiceHideSplashScreen();

  int shown = 0;
  uint32_t prev = 0;
  uint64_t last = nowUs();
  for (int64_t flip = 2;; ++flip) {
    sceVideoOutWaitVblank(video);
    padRead();
    uint64_t now = nowUs();
    float dt = (now - last) / 1e6f;
    last = now;
    uint32_t b = gameButtons();
    gameFrame(dt, b, b & ~prev);
    prev = b;
    if (gameQuitRequested()) {                  // QUIT GAME: back to the home screen
      sceSystemServiceLoadExec("exit", nullptr);
      return 0;
    }
    int back = shown ^ 1;
    copyFrame(scanout[back]);
    gameWorked((nowUs() - now) / 1000.0f);
    if (sceVideoOutSubmitFlip(video, back, 1, flip) >= 0) shown = back;
  }
}
