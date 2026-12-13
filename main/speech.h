#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>

// One state per playback stream. Feed one 40 ms mono block per animation tick.
// Keep the state across mood changes. At EOF or after seeking, reset with NULL,0.
typedef struct { float envelope; } EHVoice;

static inline uint8_t eh_pcm16(EHVoice *voice,const int16_t *mono,size_t samples){
    if(!voice)return 0;
    if(!mono || !samples){voice->envelope=0;return 0;}
    int64_t total=0;
    uint64_t energy=0;
    for(size_t i=0;i<samples;i++){
        int32_t v=mono[i];
        total+=v;
        energy+=(uint32_t)(v*v);
    }
    float mean=(float)total/samples;
    float ac=(float)energy/samples-mean*mean;
    float rms=ac>0?sqrtf(ac)/32768.f:0;
    // Remove low-level noise, compress the dynamic range, smooth the jaw.
    float target=rms<=.007f?0:rms>=.247f?1:powf((rms-.007f)/.24f,.65f);
    float weight=target>voice->envelope?.86f:.50f;
    voice->envelope+=weight*(target-voice->envelope);
    if(voice->envelope<.001f)voice->envelope=0;
    return (uint8_t)(voice->envelope*255.f+.5f);
}
