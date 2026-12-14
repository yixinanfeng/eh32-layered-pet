#include "director.h"
#include <stdlib.h>
#include <string.h>
#define API(name) __attribute__((export_name(name)))
static void *cache;
static uint16_t screen[EH_W*EH_H],history[EH_W*EH_H],strip[EH_W*EH_STRIP];
static EHRect rects[EH_BANDS];

API("idleClip") unsigned idle_clip(unsigned ms){return eh_idle_clip(ms);}
API("init") int start(void){
    if(!cache)cache=malloc(eh_cache());
    return eh_init(cache,eh_cache());
}
API("pixels") uint16_t *pixels(void){return screen;}
API("rects") EHRect *rectangles(void){return rects;}
API("invalidate") void invalidate(void){eh_refresh_reset();}
API("hold") void hold(int phase){eh_hold_pose(phase);}
API("jaw") int jaw(void){return eh_aperture();}
API("render") int render(unsigned from,unsigned to,unsigned ms,unsigned elapsed,
                        unsigned mask,int speech,int follow,int demo){
    eh_follow(follow);
    if(demo?eh_show(ms,mask,speech):eh_transition(from,to,ms,mask,speech,elapsed))return -1;
    eh_refresh_begin(history);
    int count=0;
    for(int i=0;i<EH_BANDS;i++){
        EHRect *r=rects+i;
        int rc=eh_patch(strip,i,r);
        if(rc<0)return -1;
        if(!rc)continue;
        for(int y=0;y<r->h;y++)
            memcpy(screen+(y+r->y)*EH_W+r->x,strip+y*r->w,2*r->w);
        count+=r->w*r->h;
    }
    return count;
}

#include "speech.h"
static EHVoice voice;
static int16_t audio[8192];
API("pcm") int16_t *pcm(void){return audio;}
API("measure") int measure(unsigned n){
    if(n>sizeof(audio)/sizeof(*audio))return -1;
    return eh_pcm16(&voice,audio,n);
}
