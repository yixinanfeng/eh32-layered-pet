#include "step02_mock.h"
#include "core.h"
#include <errno.h>
#include <fcntl.h>
#include <setjmp.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>

static int64_t now;
static TaskFunction_t worker;
static void *worker_arg;
static TaskHandle_t worker_id;
static unsigned tasks, waits, delayed, wake_count;
static uint32_t notice;
static bool pending, checked_full_drain, checked_live, checked_duplicate, checked_deadline;
static bool checked_timeout, checked_reconnect, injected_wait_race;
static jmp_buf finished;

static const struct {
    int64_t at_us;
    const char *bytes;
} wire[] = {
    {0, "noise!99\n!0"}, {20000,"5\r\n"},
    {3020000,"!05\n"}, {11000000,"!99\n"},
    {13020000,"!05\n"}, {24020000,"!27\n"},
};
static unsigned wire_next;

int64_t esp_timer_get_time(void){return now;}

TaskHandle_t xTaskCreateStaticPinnedToCore(TaskFunction_t f,const char *name,
    uint32_t bytes,void *arg,UBaseType_t prio,StackType_t *stack,StaticTask_t *task,BaseType_t core){
    assert(f && name && bytes==4096 && stack && task && core==0 && prio>0);
    assert(++tasks==1);
    worker=f;worker_arg=arg;worker_id=task;
    return task;
}
QueueHandle_t xQueueCreateStatic(UBaseType_t size,UBaseType_t width,uint8_t *storage,StaticQueue_t *q){
    assert(size==32 && width==24 && storage && q);
    *q=(StaticQueue_t){.storage=storage,.cap=size,.width=width};return q;
}
void vQueueDelete(QueueHandle_t q){(void)q;abort();} // never tear down the live queue
BaseType_t xQueueSend(QueueHandle_t q,const void *msg,TickType_t ticks){
    assert(q && msg && ticks==0);
    if(q->count==q->cap)return pdFALSE;
    memcpy(q->storage+(q->head+q->count)%q->cap*q->width,msg,q->width);
    q->count++;
    return pdTRUE;
}
BaseType_t xQueueReceive(QueueHandle_t q,void *msg,TickType_t ticks){
    assert(q && msg && ticks==0);
    if(!q->count)return pdFALSE;
    memcpy(msg,q->storage+q->head*q->width,q->width);
    q->head=(q->head+1)%q->cap;
    q->count--;
    return pdTRUE;
}
UBaseType_t uxQueueMessagesWaiting(QueueHandle_t q){assert(q);return q->count;}
BaseType_t xTaskNotify(TaskHandle_t t,uint32_t val,eNotifyAction how){
    assert(worker_id && t==worker_id && how==eSetBits);
    notice|=val;pending=true;wake_count++;
    return pdPASS;
}
void vTaskDelay(TickType_t ticks){
    assert(ticks>0);delayed++;now+=(int64_t)ticks*1000;
}
static void observe(void){
    const EHRemoteTarget t=eh_core_snapshot();
    const EHCoreStats stats=eh_core_stats();
    if(stats.processed>=32 && !checked_full_drain){
        assert(stats.processed==32 && stats.last_token==131 && stats.busy==1);
        checked_full_drain=true;
    }
    if(now>=40000 && now<3020000){
        assert(t.online && t.command==5 && t.changed==20);
        checked_live=true;
    }
    if(now>=3040000 && now<13020000){
        assert(t.online && t.command==5 && t.changed==20 && stats.seen_ms==3020);
        checked_duplicate=true;
    }
    if(now>=13040000 && now<23020000){
        assert(t.online && t.command==5 && t.changed==20 && stats.seen_ms==13020);
        checked_deadline=true;
    }
    if(now>=23020000 && now<24020000){
        assert(!t.online && t.command==EH_REMOTE_IDLE && t.changed==23020);
        checked_timeout=true;
    }
    if(now>=24040000){
        assert(t.online && t.command==EH_REMOTE_FOUND && t.changed==24020);
        assert(stats.processed==33 && stats.last_token==200 && stats.busy==1);
        checked_reconnect=true;
        longjmp(finished,1);
    }
}
BaseType_t xTaskNotifyWait(uint32_t entry,uint32_t exit,uint32_t *val,TickType_t ticks){
    assert(val);
    waits++;
    assert(waits<3000);
    observe();
    if(checked_full_drain && now>=50000 && !pending && !injected_wait_race){
        // Producer arrives after the Core checked an empty queue, as it waits.
        assert(eh_core_post_probe(200)==ESP_OK);
        injected_wait_race=true;
    }
    if(pending){*val=notice;notice&=~exit;pending=false;return pdTRUE;}
    notice&=~entry;
    assert(ticks!=portMAX_DELAY);
    now+=(int64_t)ticks*1000;
    *val=notice;
    return pdFALSE;
}
int step02_fcntl(int fd,int op,...){
    assert(fd==STDIN_FILENO);
    if(op==F_GETFL)return 0;
    assert(op==F_SETFL);
    va_list ap;va_start(ap,op);
    int flags=va_arg(ap,int);
    va_end(ap);
    assert(flags&O_NONBLOCK);
    return 0;
}
ssize_t step02_read(int fd,void *dst,size_t n){
    assert(fd==STDIN_FILENO && n<=64);
    if(wire_next<sizeof wire/sizeof *wire && now>=wire[wire_next].at_us){
        const char *s=wire[wire_next++].bytes;
        assert(strlen(s)<=n);
        memcpy(dst,s,strlen(s));
        return (ssize_t)strlen(s);
    }
    errno=EAGAIN;return -1;
}
int main(void){
    assert(eh_core_post_probe(9)==ESP_ERR_INVALID_STATE);
    assert(eh_core_start(0)==ESP_OK && tasks==1);
    assert(eh_core_start(0)==ESP_ERR_INVALID_STATE && tasks==1);
    assert(eh_core_snapshot().command==EH_NEUTRAL);
    for(unsigned i=0;i<32;i++)assert(eh_core_post_probe(100+i)==ESP_OK);
    assert(eh_core_post_probe(999)==ESP_ERR_TIMEOUT);
    if(!setjmp(finished))worker(worker_arg);
    assert(checked_full_drain && checked_live && checked_duplicate && checked_deadline);
    assert(checked_timeout && checked_reconnect && injected_wait_race);
    assert(wake_count>=33);
    printf("Core host model: 32 slots, BUSY, wake race, duplicate and deadline heartbeat, 10s timeout, reconnect passed; %u waits, %u fairness delays (not ESP timing)\n",waits,delayed);
    return 0;
}
