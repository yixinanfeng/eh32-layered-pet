#pragma once
#include "director.h"

// Receive !NN followed by LF. Repeated frames are heartbeats, not restarts.
enum { EH_REMOTE_IDLE = EH_ASLEEP + 1 };
typedef struct {
    unsigned stage, value, command, clip, from;
    uint32_t seen, changed, cut;
} EHRemote;

static inline EHRemote eh_remote_init(void){
    return (EHRemote){.command=EH_NEUTRAL,.clip=EH_NEUTRAL,.from=EH_NEUTRAL};
}

static inline void eh_remote_byte(EHRemote *r,int c,uint32_t now){
    if(c=='!'){r->stage=1;r->value=0;return;}
    if((r->stage==1||r->stage==2)&&c>='0'&&c<='9'){
        r->value=r->value*10+(c-'0'); r->stage++; return;
    }
    if(r->stage==3 && (c=='\n'||c=='\r') && r->value<=EH_REMOTE_IDLE){
        r->seen=now;
        if(r->command!=r->value){r->changed=now;r->command=r->value;}
    }
    r->stage=0;
}

static inline uint32_t eh_remote_step(EHRemote *r,uint32_t now){
    if(now-r->seen>=10000 && r->command!=EH_REMOTE_IDLE){
        r->command=EH_REMOTE_IDLE;r->changed=now;
    }
    unsigned next=r->command==EH_REMOTE_IDLE?eh_idle_clip(now-r->changed):r->command;
    if(next!=r->clip){r->from=r->clip;r->clip=next;r->cut=now;}
    return now-r->cut;
}
