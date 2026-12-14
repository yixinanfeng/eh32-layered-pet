#pragma once
#include "eh.h"
// Pass time since entering idle, after the application's inactivity timeout.
// The first three clips run once. Only the breathing cycle repeats.
static inline unsigned eh_idle_clip(uint32_t elapsed_ms){
    unsigned step=elapsed_ms/EH_MS;
    return step<3 ? EH_LOOK+step : EH_ASLEEP;
}
static inline int eh_idle(uint32_t elapsed_ms,unsigned mask){
    return eh_compose(eh_idle_clip(elapsed_ms),elapsed_ms%EH_MS,mask,EH_SILENT);
}
// Shared by the web player and host export. Never rewind the jaw clock at a cut.
static inline int eh_show(uint32_t ms,unsigned mask,int speech){
    unsigned t=ms%EH_MS;
    if(t<800)return eh_compose(EH_NEUTRAL,t,mask,speech);
    if(t<1840)return eh_transition(EH_NEUTRAL,EH_THINK,t,mask,speech,t-800);
    if(t<3640)return eh_transition(EH_THINK,EH_LAUGH,t,mask,speech,t-1840);
    return eh_transition(EH_LAUGH,EH_NEUTRAL,t,mask,speech,t-3640);
}
