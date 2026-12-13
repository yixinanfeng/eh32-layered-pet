#pragma once
#include <stdint.h>
#include <stddef.h>
enum { EH_W=240, EH_H=240, EH_FRAMES=120, EH_MS=4800, EH_FPS=25 };
enum { EH_BASE=1, EH_FRONT=2, EH_EYES=4, EH_MOUTH=8, EH_FX=16,
       EH_BACK=32, EH_HAIR=EH_FRONT|EH_BACK, EH_ALL=63 };
enum { EH_SMILE,EH_LAUGH,EH_LOVE,EH_SLEEP,EH_SURPRISE,EH_THINK,EH_CRY,EH_ANGRY,EH_WINK,EH_TALK };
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
