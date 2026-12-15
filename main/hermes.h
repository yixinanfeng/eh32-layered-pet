#pragma once
#include <stdbool.h>
#include "director.h"

// Receive !NN followed by CR or LF. Wire command 24 is idle, not clip 24.
enum { EH_REMOTE_IDLE = 24, EH_REMOTE_READ = 25, EH_REMOTE_QUESTION = 26,
       EH_REMOTE_FOUND = 27, EH_REMOTE_TIMEOUT_MS = 10000 };

// The only cross-task value. All times are uint32_t ms from the same origin.
typedef struct {
    unsigned command;
    uint32_t changed, version;
    bool online;
} EHRemoteTarget;

// Core owns framing, last valid heartbeat and logical command.
typedef struct {
    unsigned stage, value;
    uint32_t seen;
    EHRemoteTarget target;
} EHRemoteLogic;

static inline EHRemoteLogic eh_remote_logic_init(void){
    return (EHRemoteLogic){.target={.command=EH_NEUTRAL}};
}

static inline void eh_remote_logic_byte(EHRemoteLogic *r,int c,uint32_t now){
    if(c=='!'){r->stage=1;r->value=0;return;}
    if((r->stage==1||r->stage==2)&&c>='0'&&c<='9'){
        r->value=r->value*10+(c-'0'); r->stage++; return;
    }
    if(r->stage==3 && (c=='\n'||c=='\r') && r->value<=EH_REMOTE_FOUND){
        EHRemoteTarget *t=&r->target;
        r->seen=now;
        if(!t->online || t->command!=r->value)t->version++;
        t->online=true;
        if(t->command!=r->value){t->changed=now;t->command=r->value;}
    }
    r->stage=0;
}

// Drain input first. A complete heartbeat at the deadline wins. Cold start
// ages into idle too; dropping offline during !24 must not rewind its clock.
static inline EHRemoteTarget eh_remote_logic_step(EHRemoteLogic *r,uint32_t now){
    EHRemoteTarget *t=&r->target;
    if(now-r->seen>=EH_REMOTE_TIMEOUT_MS && (t->online || t->command!=EH_REMOTE_IDLE)){
        t->online=false;
        t->version++;
        if(t->command!=EH_REMOTE_IDLE){t->command=EH_REMOTE_IDLE;t->changed=now;}
    }
    return *t;
}

// Display owns the last rendered clip, transition and playback clock.
typedef struct {
    unsigned clip, from;
    uint32_t cut, applied_version;
} EHRemoteVisual;

static inline EHRemoteVisual eh_remote_visual_init(void){
    return (EHRemoteVisual){.clip=EH_NEUTRAL,.from=EH_NEUTRAL};
}

// Call only at a render point, sampling now after copying the target. Idle
// progresses even at a fixed version; skipped commands never become 'from'.
static inline uint32_t eh_remote_visual_step(EHRemoteVisual *v,const EHRemoteTarget *t,uint32_t now){
    unsigned next=t->command;
    if(next==EH_REMOTE_IDLE)next=eh_idle_clip(now-t->changed);
    else if(next==EH_REMOTE_READ)next=EH_READ;
    else if(next==EH_REMOTE_QUESTION)next=EH_QUESTION;
    else if(next==EH_REMOTE_FOUND)next=EH_FOUND;
    if(next!=v->clip){v->from=v->clip;v->clip=next;v->cut=now;}
    v->applied_version=t->version;
    return now-v->cut;
}

// Compatibility for single-threaded callers. Preserve the original fields
// and timing, projecting only what the old API exposed (no online/version).
typedef struct {
    unsigned stage, value, command, clip, from;
    uint32_t seen, changed, cut;
} EHRemote;

static inline EHRemote eh_remote_init(void){
    return (EHRemote){.command=EH_NEUTRAL,.clip=EH_NEUTRAL,.from=EH_NEUTRAL};
}

static inline EHRemoteLogic eh_remote_compat_logic(const EHRemote *r){
    return (EHRemoteLogic){.stage=r->stage,.value=r->value,.seen=r->seen,
                           .target={.command=r->command,.changed=r->changed}};
}

static inline void eh_remote_byte(EHRemote *r,int c,uint32_t now){
    EHRemoteLogic logic=eh_remote_compat_logic(r);
    eh_remote_logic_byte(&logic,c,now);
    r->stage=logic.stage;r->value=logic.value;r->seen=logic.seen;
    r->command=logic.target.command;r->changed=logic.target.changed;
}

static inline uint32_t eh_remote_step(EHRemote *r,uint32_t now){
    EHRemoteLogic logic=eh_remote_compat_logic(r);
    EHRemoteTarget target=eh_remote_logic_step(&logic,now);
    EHRemoteVisual visual={.clip=r->clip,.from=r->from,.cut=r->cut};
    uint32_t elapsed=eh_remote_visual_step(&visual,&target,now);
    r->command=target.command;r->changed=target.changed;
    r->clip=visual.clip;r->from=visual.from;r->cut=visual.cut;
    return elapsed;
}
