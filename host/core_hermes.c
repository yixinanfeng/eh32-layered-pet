#include "hermes.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The offline oracle is the unmodified main/hermes.h at
// dd970d41a2d96daf05808c770ff91648ef6cf566, not the compatibility wrappers.
#define EHRemote RefRemote
#define eh_remote_init ref_init
#define eh_remote_byte ref_byte
#define eh_remote_step ref_step
#define EH_REMOTE_IDLE REF_IDLE
#define EH_REMOTE_READ REF_READ
#define EH_REMOTE_QUESTION REF_QUESTION
#define EH_REMOTE_FOUND REF_FOUND
#include "fixtures/hermes_dd970d4.h"
#undef EHRemote
#undef eh_remote_init
#undef eh_remote_byte
#undef eh_remote_step
#undef EH_REMOTE_IDLE
#undef EH_REMOTE_READ
#undef EH_REMOTE_QUESTION
#undef EH_REMOTE_FOUND

static EHRemoteTarget poll_at(EHRemoteLogic *logic,const char *bytes,uint32_t ms){
    while(*bytes)eh_remote_logic_byte(logic,*bytes++,ms);
    return eh_remote_logic_step(logic,ms);
}

static void between_frames(void){
    EHRemoteLogic l=eh_remote_logic_init();
    EHRemoteVisual v=eh_remote_visual_init();
    EHRemoteTarget t=poll_at(&l,"!05\n",0);
    assert(!eh_remote_visual_step(&v,&t,0) && v.clip==EH_THINK);
    // Several Core polls, only one Display call at each presentation point.
    poll_at(&l,"!26\n",20);
    t=poll_at(&l,"!27\n",40);
    assert(!eh_remote_visual_step(&v,&t,66));
    assert(v.from==EH_THINK && v.clip==EH_FOUND && v.cut==66);
    assert(v.applied_version==t.version);
    uint32_t version=t.version;
    t=poll_at(&l,"!27\r\n",80);
    assert(l.seen==80 && t.version==version && t.changed==40);
    poll_at(&l,"!24\n",100);
    t=poll_at(&l,"!27\n",120);  // A -> B -> A: invisible B, no replay of A
    assert(t.version!=version && eh_remote_visual_step(&v,&t,133)==67);
    assert(v.clip==EH_FOUND && v.from==EH_THINK && v.applied_version==t.version);
    t=poll_at(&l,"!20\n",160);
    assert(!eh_remote_visual_step(&v,&t,200) && v.clip==EH_LOOK);
    t=poll_at(&l,"!24\n",220); // same visible clip, new idle sequence
    assert(eh_remote_visual_step(&v,&t,266)==66 && v.clip==EH_LOOK);
    assert(eh_remote_visual_step(&v,&t,5000)==4800 && v.clip==EH_LOOK);
    assert(!eh_remote_visual_step(&v,&t,5066) && v.clip==EH_YAWN);
    t=poll_at(&l,"",10220);
    assert(!t.online && t.changed==220);
    t=poll_at(&l,"!24\n",10240);
    assert(t.online && t.changed==220);
    assert(!eh_remote_visual_step(&v,&t,10266) && v.clip==EH_DOZE && v.from==EH_YAWN);
}

static void deadlines(void){
    EHRemoteLogic l=eh_remote_logic_init();
    assert(poll_at(&l,"",9999).command==EH_NEUTRAL);
    EHRemoteTarget t=poll_at(&l,"!99\n!01x!0",10000);
    assert(!t.online && t.command==EH_REMOTE_IDLE && !l.seen);
    t=poll_at(&l,"5\r\n",10020);
    assert(t.online && t.command==EH_THINK && t.changed==10020);
    uint32_t v=t.version;
    assert(poll_at(&l,"!05",20019).online && l.seen==10020);
    t=poll_at(&l,"\n",20020); // complete heartbeat exactly at the deadline
    assert(t.online && l.seen==20020 && t.version==v && t.changed==10020);
    const uint32_t start=UINT32_MAX-4000u;
    t=poll_at(&l,"!27\n",start);
    assert(t.online && t.changed==start);
    assert(poll_at(&l,"!28\n",start+9999u).online && l.seen==start);
    t=poll_at(&l,"",start+10000u);
    assert(!t.online && t.command==EH_REMOTE_IDLE && t.changed==start+10000u);
    assert(poll_at(&l,"",start+10001u).version==t.version);
}

static void prepare(unsigned from,unsigned clip,uint32_t elapsed){
    if(elapsed>=EH_BLEND_MS)from=clip;
    uint32_t ms=elapsed%EH_MS;
    if(clip>=EH_LOOK && clip<=EH_ASLEEP && from==clip){
        assert(!eh_idle((clip-EH_LOOK)*EH_MS+ms,EH_ALL));
    }else assert(!eh_transition(from,clip,ms,EH_ALL,EH_SILENT,ms));
}

// Reference: old Hermes + full raster. Candidate: split Hermes + original
// 20-row partial refresh, reconstructed from the actual packed rectangles.
static void check_pixels(const RefRemote *r,const EHRemoteVisual *v,uint32_t now){
    static uint16_t ref[EH_W*EH_H],panel[EH_W*EH_H],history[EH_W*EH_H],strip[EH_W*EH_STRIP];
    prepare(r->from,r->clip,now-r->cut);
    assert(!eh_rows(ref,0,EH_H));
    prepare(v->from,v->clip,now-v->cut);
    eh_refresh_begin(history);
    for(unsigned band=0;band<EH_BANDS;band++){
        EHRect rect;
        int rc=eh_patch(strip,band,&rect);
        assert(rc>=0);
        if(!rc)continue;
        assert(rect.x>=0 && rect.w>0 && rect.x+rect.w<=EH_W);
        assert(rect.y>=0 && rect.h>0 && rect.h<=EH_STRIP && rect.y+rect.h<=EH_H);
        for(int y=0;y<rect.h;y++)
            memcpy(panel+(rect.y+y)*EH_W+rect.x,strip+y*rect.w,rect.w*sizeof *strip);
    }
    assert(!memcmp(ref,panel,sizeof ref) && !memcmp(ref,history,sizeof ref));
}

int main(void){
    between_frames();
    deadlines();
    void *cache=malloc(eh_cache());
    assert(cache && !eh_init(cache,eh_cache()));
    EHRemoteLogic l=eh_remote_logic_init();
    EHRemoteVisual v=eh_remote_visual_init();
    RefRemote r=ref_init();
    // Same byte batches and sampling instants on both paths. Separate
    // between_frames() checks asynchronous publications without claiming
    // old 15 Hz UART polling and real Core polling have identical latency.
    enum { FRAMES=20000 };
    for(unsigned slot=0;slot<FRAMES;slot++){
        uint32_t now=(slot*1000u)/15u;
        unsigned i=slot%1000,round=slot/1000;
        char bytes[32]="";
        if(i<84 && i%3==0)snprintf(bytes,sizeof bytes,"!%02u\n",(round+i/3)%28);
        else if(i==90)strcpy(bytes,"!25\n!26\r\n!27\n");
        else if(i==99)strcpy(bytes,"!27\n");
        else if(i==248)strcpy(bytes,"!28\n!1\n!03x");
        else if(i==500)strcpy(bytes,"junk!0");
        else if(i==501)strcpy(bytes,"5\r\n");
        else if(i>501 && i<800 && i%11==0)
            snprintf(bytes,sizeof bytes,"!%02u\n!%02u\n",(i+round)%28,(i*13+round)%28);
        else if(i>=800 && i%50==0)strcpy(bytes,"!24\n");
        for(char *p=bytes;*p;p++)ref_byte(&r,*p,now);
        uint32_t elapsed=ref_step(&r,now);
        EHRemoteTarget t=poll_at(&l,bytes,now);
        assert(r.stage==l.stage && r.value==l.value && r.seen==l.seen);
        assert(r.command==t.command && r.changed==t.changed);
        assert(elapsed==eh_remote_visual_step(&v,&t,now));
        assert(r.clip==v.clip && r.from==v.from && r.cut==v.cut);
        check_pixels(&r,&v,now);
    }
    free(cache);
    printf("Hermes: async bursts, heartbeat, timeout and wrap OK; %d matched 15 Hz RGB565 frames vs dd970d4\n",FRAMES);
    return 0;
}
