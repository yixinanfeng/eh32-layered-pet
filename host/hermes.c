#include "hermes.h"
#include <assert.h>
#include <stdio.h>

static void send(EHRemote *r,const char *s,uint32_t now){
    while(*s)eh_remote_byte(r,*s++,now);
    eh_remote_step(r,now);
}
int main(void){
    EHRemote r=eh_remote_init();
    send(&r,"noise!33\n!01x!0",1);
    assert(r.clip==EH_NEUTRAL);
    send(&r,"5\r\n",2);
    assert(r.clip==EH_THINK && r.from==EH_NEUTRAL);
    send(&r,"!05\n",3000);
    assert(eh_remote_step(&r,3001)==2999);
    send(&r,"!20\n",4000);
    eh_remote_step(&r,10000);
    assert(r.clip==EH_LOOK);
    eh_remote_step(&r,14000);
    assert(r.command==EH_REMOTE_IDLE);
    send(&r,"!24\n",19000);
    assert(r.clip==EH_YAWN);
    eh_remote_step(&r,24000);
    assert(r.clip==EH_DOZE);
    eh_remote_step(&r,29000);
    assert(r.clip==EH_ASLEEP);
    send(&r,"!19\n",30000);
    assert(r.from==EH_ASLEEP && r.clip==EH_LISTEN);
    send(&r,"!25\n",31000);
    assert(r.clip==EH_READ && r.from==EH_LISTEN);
    send(&r,"!25\n",34000);
    assert(eh_remote_step(&r,34001)==3001);
    send(&r,"!24\n",35000);
    assert(r.clip==EH_LOOK && r.from==EH_READ);
    send(&r,"!26\n",36000);
    assert(r.clip==EH_QUESTION);
    send(&r,"!27\n",37000);
    assert(r.clip==EH_FOUND && r.from==EH_QUESTION);
    puts("Hermes console framing, heartbeat, idle and wake passed");
}
