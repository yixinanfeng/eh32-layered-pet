#pragma once
#include "eh.h"
// Shared by the web player and host export. Never rewind the jaw clock at a cut.
static inline int eh_show(uint32_t ms,unsigned mask,int speech){
    unsigned t=ms%EH_MS;
    if(t<800)return eh_compose(EH_NEUTRAL,t,mask,speech);
    if(t<1840)return eh_transition(EH_NEUTRAL,EH_THINK,t,mask,speech,t-800);
    if(t<3640)return eh_transition(EH_THINK,EH_LAUGH,t,mask,speech,t-1840);
    return eh_transition(EH_LAUGH,EH_NEUTRAL,t,mask,speech,t-3640);
}
