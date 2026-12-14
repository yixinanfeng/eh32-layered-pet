#pragma once
#include <stdint.h>
#include <stddef.h>
enum { EH_W=240, EH_H=240, EH_FRAMES=120, EH_MS=4800, EH_FPS=25 };
enum { EH_BASE=1, EH_FRONT=2, EH_EYES=4, EH_MOUTH=8, EH_FX=16,
       EH_BACK=32, EH_HAIR=EH_FRONT|EH_BACK, EH_ALL=63 };
enum { EH_SMILE,EH_LAUGH,EH_LOVE,EH_SLEEP,EH_SURPRISE,EH_THINK,EH_CRY,EH_ANGRY,EH_WINK,EH_TALK,
       EH_SHY,EH_STARRY,EH_POUT,EH_GIGGLE,EH_MOVED,
       EH_SPEECHLESS,EH_DISDAIN,EH_AFRAID,EH_HUNGRY,EH_LISTEN,
       EH_LOOK,EH_YAWN,EH_DOZE,EH_ASLEEP,EH_READ,EH_QUESTION,EH_FOUND };
// Public composition API. EH_NEUTRAL keeps the original everyday pose.
enum { EH_NEUTRAL=EH_TALK, EH_SILENT=-2, EH_SCRIPTED=-1 };
// speech = EH_SILENT, EH_SCRIPTED, or normalized live amplitude 0..255.
int eh_compose(unsigned mood,uint32_t ms,unsigned mask,int speech);
size_t eh_bytes(void);
size_t eh_cache(void);
int eh_count(void);
// Single owner. Pass a 4-byte aligned, persistent region of eh_cache() bytes.
int eh_init(void *ram,size_t bytes);
int eh_prepare(unsigned clip,uint32_t ms,unsigned mask);
// Replace the scripted mouth with a normalized playback level (0 = rest, 255 = open).
int eh_prepare_talk(uint32_t ms,unsigned mask,uint8_t level);
// Contiguous rows, host-order RGB565. A fresh prepare precedes each frame.
int eh_rows(uint16_t *dst,unsigned top,unsigned count);

// v1.6: ms follows the animation/audio clock; elapsed is the time since switching.
enum { EH_BLEND_MS=400 };
int eh_transition(unsigned from,unsigned to,uint32_t ms,unsigned mask,int speech,unsigned elapsed);
void eh_follow(int enabled);
// Nonnegative locks the pose at a phase in ms. Negative restores motion.
void eh_hold_pose(int ms);
int eh_aperture(void);

// Optional differential output. Caller owns a separate 240x240 native RGB565 history.
// Pass NULL to fall back to full strips. One active display, single render task.
enum { EH_STRIP=20, EH_BANDS=EH_H/EH_STRIP };
typedef struct {int x,y,w,h;} EHRect;
void eh_refresh_reset(void);
void eh_refresh_begin(uint16_t *history);
// Write one tightly packed rectangle into a 240*20 pixel buffer (1=send, 0=skip, -1=error).
int eh_patch(uint16_t *pixels,unsigned band,EHRect *r);
