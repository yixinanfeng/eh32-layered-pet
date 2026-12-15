// Cold-boot test of the actual app_main loop, renderer and Core initialization.
// No scheduler or panel emulation. A synthetic 1 kHz clock advances in vTaskDelay.
#include "step02_mock.h"
#include "core.h"
#include <errno.h>
#include <fcntl.h>
#include <setjmp.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>

enum {PER_CLIP=72, FRAMES=6*PER_CLIP};
static int64_t now=12345000, first_frame;
static unsigned frames, painted, probes, snapshots, errors, dma_count, allocations;
static unsigned flags_get, flags_set, queues, deletes, attempts, tasks;
static int flags, initial_flags;
static void *blocks[4], *dma[2];
static QueueHandle_t live_queue;
static bool normal;
static const char *scenario;
static char error[256];
static jmp_buf finished;
static bool is(const char *s){return strcmp(scenario,s)==0;}

static void log_failure(const char *fmt,...){
    assert(++errors==1);
    va_list ap;va_start(ap,fmt);
    int n=vsnprintf(error,sizeof error,fmt,ap);
    va_end(ap);
    assert(n>0 && (size_t)n<sizeof error);
}
static void *tracked_alloc(size_t bytes,int caps){
    assert(allocations<4);
    void *p=heap_caps_malloc(bytes,caps);
    assert(p);
    blocks[allocations++]=p;
    if(caps&MALLOC_CAP_DMA){
        assert(bytes==9600 && (caps&MALLOC_CAP_INTERNAL) && dma_count<2);
        dma[dma_count++]=p;
    }
    return p;
}
static uint32_t observe(EHRemoteVisual *v,const EHRemoteTarget *t,uint32_t ms){
    assert(frames==painted && frames<FRAMES);
    if(!frames)first_frame=now;
    assert(now-first_frame==(int64_t)((frames*1000+14)/15)*1000);
    uint32_t elapsed=eh_remote_visual_step(v,t,ms);
    if(normal){
        // Successful startup control: the worker is created but not scheduled.
        assert(t->command==EH_NEUTRAL && v->clip==EH_NEUTRAL);
    }else{
        unsigned step=frames/PER_CLIP;
        if(step>3)step=3;
        assert(t->command==EH_REMOTE_IDLE && !t->online);
        assert(ms-t->changed==(uint32_t)((now-first_frame)/1000));
        assert(v->clip==EH_LOOK+step && v->from==(step?EH_LOOK+step-1:EH_NEUTRAL));
        assert(elapsed==ms-t->changed-step*EH_MS);
    }
    frames++;
    return elapsed;
}

// Instrument only the Display caller. The real Core lives in its own object.
#undef ESP_LOGE
#undef ESP_LOGW
#define ESP_LOGE(tag,...) log_failure(__VA_ARGS__)
#define ESP_LOGW(tag,...) log_failure(__VA_ARGS__)
#define heap_caps_malloc tracked_alloc
#define eh_remote_visual_step observe
#define eh_core_post_probe(token) (++probes,eh_core_post_probe(token))
#define eh_core_snapshot() (++snapshots,eh_core_snapshot())
#include "demo.c"
#undef eh_core_snapshot
#undef eh_core_post_probe

int64_t esp_timer_get_time(void){return now;}
void vTaskDelay(TickType_t ticks){
    static uint32_t cycle[PER_CLIP];
    static unsigned changes;
    assert(ticks && painted<=frames && frames>0);
    if(painted<frames){
        assert(transferred && windows && history && dma_count==2 && allocations==4);
        assert(buf[0]==dma[0] && buf[1]==dma[1]);
        // Compare two complete breathing cycles after the initial transition.
        if(!normal && painted>=4*PER_CLIP){
            unsigned phase=painted%PER_CLIP;
            uint32_t hash=2166136261u;
            for(unsigned i=0;i<EH_W*EH_H;i++)hash=(hash^history[i])*16777619u;
            if(painted<5*PER_CLIP){
                cycle[phase]=hash;
                if(phase && hash!=cycle[phase-1])changes++;
            }else assert(hash==cycle[phase]);
        }
        if(++painted==FRAMES){
            assert(normal || changes>0);
            longjmp(finished,1);
        }
    }
    now+=(int64_t)ticks*1000;
}

int step02_fcntl(int fd,int op,...){
    assert(fd==STDIN_FILENO);
    if(op==F_GETFL){
        assert(++flags_get==1);
        // Spend longer than one clip in startup to expose a stale idle epoch.
        now+=5200000;
        if(is("F_GETFL")){errno=EIO;return -1;}
        return flags;
    }
    assert(op==F_SETFL && ++flags_set<=2);
    va_list ap;va_start(ap,op);int value=va_arg(ap,int);va_end(ap);
    assert(value==(flags_set==1?(initial_flags|O_NONBLOCK):initial_flags));
    if(is("F_SETFL")){errno=EINVAL;return -1;}
    if(is("restore") && flags_set==2){errno=EIO;return -1;}
    flags=value;return 0;
}
QueueHandle_t xQueueCreateStatic(UBaseType_t size,UBaseType_t width,uint8_t *storage,StaticQueue_t *q){
    assert(++queues==1 && size==32 && width==24 && q && storage);
    if(is("queue"))return NULL;
    return live_queue=q;
}
void vQueueDelete(QueueHandle_t q){
    assert(++deletes==1 && q && q==live_queue && !tasks);
    live_queue=NULL;
}
TaskHandle_t xTaskCreateStaticPinnedToCore(TaskFunction_t f,const char *name,
    uint32_t bytes,void *arg,UBaseType_t prio,StackType_t *stack,StaticTask_t *task,BaseType_t cpu){
    assert(f && !strcmp(name,"eh_core") && !arg && bytes==4096 && prio>0 && stack && task && cpu==0);
    assert(++attempts==1 && live_queue);
    if(!normal)return NULL;
    tasks++;return task;
}
BaseType_t xQueueSend(QueueHandle_t q,const void *p,TickType_t ticks){
    assert(normal && q==live_queue && p && !ticks);return pdTRUE;
}
BaseType_t xTaskNotify(TaskHandle_t t,uint32_t value,eNotifyAction how){
    assert(normal && t && value && how==eSetBits);return pdPASS;
}
// No worker runs here. Reading stdin or waiting on Core is a test failure.
ssize_t step02_read(int fd,void *p,size_t n){(void)fd;(void)p;(void)n;abort();}
BaseType_t xQueueReceive(QueueHandle_t q,void *p,TickType_t t){(void)q;(void)p;(void)t;abort();}
UBaseType_t uxQueueMessagesWaiting(QueueHandle_t q){(void)q;abort();}
BaseType_t xTaskNotifyWait(uint32_t a,uint32_t b,uint32_t *v,TickType_t t){
    (void)a;(void)b;(void)v;(void)t;abort();
}

int main(int argc,char **argv){
    assert(argc==2);
    scenario=argv[1];normal=is("normal");
    flags=initial_flags=O_RDWR|(is("preexisting")?O_NONBLOCK:0);
    if(!setjmp(finished)){app_main();abort();} // Display must never return.
    assert(painted==FRAMES && flags_get==1 && tasks==(unsigned)normal);
    assert(probes==(unsigned)normal && snapshots==(normal?FRAMES:0));
    assert(queues==(unsigned)(!is("F_GETFL") && !is("F_SETFL")));
    assert(attempts==(unsigned)(queues && !is("queue")));
    assert(deletes==(unsigned)(attempts && !normal) && !!live_queue==normal);
    assert(flags_set==(is("F_GETFL") || is("preexisting")?0u:normal || is("F_SETFL")?1u:2u));
    assert(flags==(initial_flags|(normal || is("restore")?O_NONBLOCK:0)));
    if(normal)assert(!errors);
    else{
        assert(eh_core_post_probe(99)==ESP_ERR_INVALID_STATE);
        const char *stage=attempts?"task":scenario;
        int code=queues?ESP_ERR_NO_MEM:ESP_FAIL;
        int why=is("F_GETFL")?EIO:is("F_SETFL")?EINVAL:0;
        char expected[128];
        snprintf(expected,sizeof expected,"stage=%s err=%d ",stage,code);
        assert(errors==1 && strstr(error,"LOCAL_IDLE") && strstr(error,expected));
        snprintf(expected,sizeof expected," errno=%d restore_errno=%d",why,is("restore")?EIO:0);
        assert(strstr(error,expected));
    }
    printf("app_main %-11s %u frames, tasks=%u, queue deletes=%u, probes=%u snapshots=%u; %s\n",
        scenario,painted,tasks,deletes,probes,snapshots,normal?"NORMAL":error);
    for(unsigned i=0;i<allocations;i++)free(blocks[i]);
    return 0;
}
