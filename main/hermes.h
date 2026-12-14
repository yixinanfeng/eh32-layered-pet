#pragma once
#include "director.h"

// Receive !NN followed by LF. Repeated frames are heartbeats, not restarts.
// Keep the original idle command even though clip 24 is now reading.
enum { EH_REMOTE_IDLE = 24, EH_REMOTE_READ = 25, EH_REMOTE_QUESTION = 26, EH_REMOTE_FOUND = 27 };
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
    if(r->stage==3 && (c=='\n'||c=='\r') && r->value<=EH_REMOTE_FOUND){
        r->seen=now;
        if(r->command!=r->value){r->changed=now;r->command=r->value;}
    }
    r->stage=0;
}

static inline uint32_t eh_remote_step(EHRemote *r,uint32_t now){
    if(now-r->seen>=10000 && r->command!=EH_REMOTE_IDLE){
        r->command=EH_REMOTE_IDLE;r->changed=now;
    }
    unsigned next=r->command;
    if(next==EH_REMOTE_IDLE)next=eh_idle_clip(now-r->changed);
    else if(next==EH_REMOTE_READ)next=EH_READ;
    else if(next==EH_REMOTE_QUESTION)next=EH_QUESTION;
    else if(next==EH_REMOTE_FOUND)next=EH_FOUND;
    if(next!=r->clip){r->from=r->clip;r->clip=next;r->cut=now;}
    return now-r->cut;
}
