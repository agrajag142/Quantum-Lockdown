// game.h - what the platform (PS5, or the PC test build) and the game say to each other

#ifndef GAME_H
#define GAME_H

#include <stdint.h>

// The controls, as the game sees them (the platform maps the DualSense onto these)
enum : uint32_t {
  BTN_LEFT = 0x01, BTN_RIGHT = 0x02, BTN_UP = 0x04, BTN_DOWN = 0x08,
  BTN_JUMP = 0x10,    // Cross: the somersault
  BTN_USE = 0x20,     // Square / Circle: hold to search
  BTN_MAP = 0x40,     // Options / touchpad: the map
  BTN_NEW = 0x80,     // Triangle: the settings
  BTN_FIRE = 0x100,   // R1 / R2: fire (stage 2, with the pistol)
};

void gameInit(uint32_t seed);
// One frame: dt in seconds, held = buttons down now, pressed = went down this frame.
// Draws the whole picture into g_frame (gfx.h).
void gameFrame(float dt, uint32_t held, uint32_t pressed);
// The music: the platform hands over each tune's bytes once (they must stay put):
// 0 elevator.mod (in the lift car), 1 stage1.mod. Then it calls gameAudio from
// its sound thread for stereo 16-bit samples at 48 kHz.
void gameSetTune(int which, signed char *data, long len);
void gameAudio(short *out, int frames);
void gameWorked(float ms);  // how long the last frame took to draw and copy, of the 16.7 ms there are (shown by the FPS)
bool gameQuitRequested();  // settings' QUIT GAME, confirmed: the platform ends the program
const char *gameDebug();   // (the PC test build: where he is)
void gameDebugPos(float *x, float *y, int *state);
void gameDebugRoom(int tpl, bool topL, bool topR, int hazard = 0);   // (the PC test build: straight into a layout; hazard 1 electric, 2 dark)
void gameDebugControl(int drives, int gens);   // (the PC test build: QUANTUM CONTROL, with drives in hand and generators on)
void gameDebugShaft(int s, int f);             // (the PC test build: a lift shaft at a floor; -1s: the sub basement's)
void gameDebugStage2(int s, int f, int wk);   // (the PC test build: the stage 2 lab, lift s at floor f (0 the top level, 6 the QUANTUMLOOP's))
void gameDebugGenerator(int n);                // (the PC test build: the room with generator n)

#endif // GAME_H
