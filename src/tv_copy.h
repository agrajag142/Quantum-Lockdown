// tv_copy.h - the finished picture into the TV's scanout buffer
//
// The buffer is made of 128x128 blocks with their pixels shuffled (swizzled). In
// memory order every 4 pixels are neighbours on a row, so they go over 16 bytes at
// a time, a block to a thread, each block written front to back. The writes go
// round the caches straight to memory ("stream"), so nothing needs flushing after:
// each thread's sfence is enough.
// (It was one pixel at a time on one thread and then a clflush of every line: about
// 24 ms against 0.6 on the PC, and on the PS5 it pushed busy scenes under 60.)
#pragma once
#include "fx.h"
#include "gfx.h"
#include <emmintrin.h>

static const int kBlock = 128, kBlocksX = FB_W / kBlock, kBlocksY = (FB_H + kBlock - 1) / kBlock;
static uint16_t blockOrder[kBlock * kBlock / 4];   // a block's groups of 4 pixels (y << 7 | x), in the order they are stored

static inline uint32_t tiledInBlock(unsigned x, unsigned y) {
  return ((y << 4) & 0x70U) ^ ((y << 5) & 0xf00U) ^ ((y << 9) & 0x1000U) ^ ((y << 8) & 0x4000U) ^
         ((x << 2) & 0xcU) ^ ((x << 5) & 0x380U) ^ ((x << 4) & 0x400U) ^ ((x << 6) & 0x800U) ^ ((x << 9) & 0xa000U);
}
static void makeBlockOrder() {
  for (unsigned y = 0; y < (unsigned)kBlock; y++)
    for (unsigned x = 0; x < (unsigned)kBlock; x += 4) blockOrder[tiledInBlock(x, y) >> 4] = (uint16_t)(y << 7 | x);
}
static void copyFrame(void *dst) {                 // (dst: aligned to 16 at least)
  fxBands(kBlocksX * kBlocksY, [](void *to, int b) {
    const int by = b / kBlocksX, bx = b % kBlocksX, rows = FB_H - by * kBlock;   // (the bottom blocks: only part is picture)
    const uint32_t *src = g_frame + (size_t)by * kBlock * FB_W + bx * kBlock;
    __m128i *blk = (__m128i *)to + ((size_t)b << 12);
    for (int k = 0; k < kBlock * kBlock / 4; k++) {
      const int p = blockOrder[k];
      if ((p >> 7) < rows) _mm_stream_si128(blk + k, _mm_load_si128((const __m128i *)(src + (size_t)(p >> 7) * FB_W + (p & 127))));
    }
    _mm_sfence();
  }, dst);
}
